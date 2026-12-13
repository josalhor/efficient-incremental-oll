#include <cstdint>
#include <climits>
#include <string>
#include <vector>
#include <jemalloc/jemalloc.h>

#include "ipamir.h"
#include "oll/incr_oll.hpp"

namespace {

struct SolverHandle {
    oll::IncrOLL solver;
    std::vector<int> hard_clause;
    std::vector<int> assumptions;

    bool error{false};
    void* term_state{nullptr};
    int (*term_cb)(void*){nullptr};

    explicit SolverHandle()
        : solver(oll::SolverOptions{}) {
    }
};

static inline SolverHandle* as_handle(void* p) {
    return reinterpret_cast<SolverHandle*>(p);
}

}  // namespace

extern "C" {

const char* ipamir_signature() {
    return "incr-oll-cpp";
}

void* ipamir_init() {
    try {
        uint64_t epoch = 1;
        size_t sz = sizeof(epoch);
        if (mallctl("epoch", &epoch, &sz, &epoch, sz) != 0) {
            return nullptr;
        }
        return new SolverHandle();
    } catch (...) {
        return nullptr;
    }
}

void ipamir_release(void* solver) {
    delete as_handle(solver);
}

void ipamir_add_hard(void* solver, int32_t lit_or_zero) {
    auto* h = as_handle(solver);
    if (!h || h->error) return;
    try {
        if (lit_or_zero == 0) {
            // A terminator with no preceding literals asserts the empty clause.
            h->solver.add_hard_clause(h->hard_clause);
            h->hard_clause.clear();
        } else {
            h->hard_clause.push_back(lit_or_zero);
        }
    } catch (...) {
        h->error = true;
    }
}

void ipamir_add_soft_lit(void* solver, int32_t lit, uint64_t weight) {
    auto* h = as_handle(solver);
    if (!h || h->error) return;
    if (lit == 0 || lit == INT32_MIN || weight > LONG_MAX) {
        h->error = true;
        return;
    }
    try {
        // IPAMIR charges a true literal, OLL charges a falsified unit.
        h->solver.set_soft(-lit, static_cast<long>(weight));
    } catch (...) {
        h->error = true;
    }
}

void ipamir_assume(void* solver, int32_t lit) {
    auto* h = as_handle(solver);
    if (!h || h->error) return;
    try {
        h->assumptions.push_back(lit);
    } catch (...) {
        h->error = true;
    }
}

int ipamir_solve(void* solver) {
    auto* h = as_handle(solver);
    if (!h || h->error) return 40;

    try {
        if (h->term_cb && h->term_cb(h->term_state)) {
            h->assumptions.clear();
            return 0;
        }

        (void)h->solver.solve(h->assumptions, false);
        h->assumptions.clear();

        switch (h->solver.get_status()) {
            case oll::SolveStatus::INTERRUPTED:
                return 0;
            case oll::SolveStatus::INTERRUPTED_SAT:
                return 10;
            case oll::SolveStatus::UNSAT:
                return 20;
            case oll::SolveStatus::OPTIMUM:
                return 30;
            case oll::SolveStatus::ERROR:
                return 40;
            case oll::SolveStatus::UNKNOWN:
            default:
                return 0;
        }
    } catch (...) {
        h->assumptions.clear();
        h->error = true;
        return 40;
    }
}

uint64_t ipamir_val_obj(void* solver) {
    auto* h = as_handle(solver);
    if (!h) return 0;

    try {
        long c = h->solver.get_cost();
        return c < 0 ? 0 : (uint64_t)c;
    } catch (...) {
        return 0;
    }
}

int32_t ipamir_val_lit(void* solver, int32_t lit) {
    auto* h = as_handle(solver);
    if (!h || lit == 0 || lit == INT32_MIN) return 0;

    try {
        int v = h->solver.val((int)lit);
        if (v > 0) return lit;
        if (v < 0) return -lit;
        return 0;
    } catch (...) {
        return 0;
    }
}

void ipamir_set_terminate(void* solver, void* state, int (*terminate)(void*)) {
    auto* h = as_handle(solver);
    if (!h) return;
    h->term_state = state;
    h->term_cb = terminate;
}

}  // extern "C"
