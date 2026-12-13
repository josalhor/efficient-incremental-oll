#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <atomic>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "oll/glucose_backend.hpp"
#include "oll/totalizer_cache.hpp"

struct TotTree;

namespace oll {

enum class SolveStatus : int {
    INTERRUPTED = 0,
    INTERRUPTED_SAT = 10,
    UNSAT = 20,
    OPTIMUM = 30,
    ERROR = 40,
    UNKNOWN = 60,
};

struct Consequence {
    // One transformation T from the paper: core is I, weight is w, and
    // wdelta plus the active literals record the inverse transformation.
    int counter{0};
    long weight{0};
    bool is_clique{false};
    std::vector<int> removed_lits{};
    std::vector<int> added_lits{};
    std::vector<int> core{};
    std::unordered_map<int, long> wdelta{};
    std::vector<int> created_sum_deltas{};
};

class ConsequenceMap {
public:
    // Reverse dependency index Trans(l) from Algorithm 2.
    void add(int lit, const std::shared_ptr<Consequence>& c);
    void remove(int consequence_counter);
    void bulk_remove(const std::vector<int>& counters);
    std::shared_ptr<Consequence> new_consequence(long weight, const std::vector<int>& core);
    const std::vector<std::shared_ptr<Consequence>>* get(int lit) const;
    std::vector<std::shared_ptr<Consequence>> all() const;

private:
    std::unordered_map<int, std::vector<std::shared_ptr<Consequence>>> map_{};
    std::unordered_map<int, std::vector<int>> inverse_{};
    int counter_{0};
};

struct SolverOptions {
    std::string solver{"g4"};
    bool adapt{true};
    std::string blo{"div"};
    bool exhaust{false};
    bool incr{false};
    bool minz{true};
    bool nohard{true};
    bool core_memory{false};
    int core_replay{10};
    bool full_stratified{true};
    int trim{0};
    int verbose{0};
};

struct CoreSplit {
    std::vector<int> sels_ass{};
    std::vector<int> reduced_core{};
    std::vector<int> impossible_soft{};
};

class IncrOLL {
public:
    explicit IncrOLL(SolverOptions opts = {});
    ~IncrOLL() = default;

    // Formula loading and incremental interface
    void initialize_external_vars(int nv);
    void add_hard_clause(const std::vector<int>& clause);
    void add_clause(const std::vector<int>& clause, std::optional<long> weight = std::nullopt);
    void set_soft(int lit, long weight);
    void add_soft_unit(int lit, long weight);

    // Solve API
    bool solve(const std::vector<int>& assumptions = {}, bool raise_on_abnormal = false);
    void request_stop() noexcept;
    void clear_stop_request() noexcept;
    bool stop_requested() const noexcept;
    bool interrupted_last_solve() const noexcept;
    SolveStatus get_status() const noexcept;
    long get_cost() const;
    int val(int lit) const;
    std::vector<int> get_model() const;
    std::string signature() const;
    void close() noexcept;

private:
    [[noreturn]] void not_impl(const char* fn) const;
    void ensure_open(const char* fn) const;
    // Include pending replacements, which may temporarily exceed the cost range.
    __int128 objective_sum_{0};
    void set_weight(int lit, long weight);
    void erase_weight(int lit);

    // Query-1 helpers and base loop skeleton
    int map_extlit(int lit);
    CoreSplit split_core_assumptions(const std::vector<int>& core) const;
    void filter_assumps();
    std::shared_ptr<Consequence> new_consequence(std::optional<long> weight = std::nullopt);
    bool compute_base(const std::vector<int>& assumptions);
    bool compute(const std::vector<int>& assumptions);
    bool compute_(bool run_pre = true);
    void init_wstr();
    void next_level();
    int activate_clauses(int beg);
    void finish_level();
    void disable_strat_forever();

    // Invocation points kept intact; some are placeholders for later queries.
    long disable_old_consequences();
    bool redo_conflicting_assumptions();
    void preprocess_unit_cores_from_base();
    void adapt_am1();
    int am1_get_or_create_selector(const std::vector<int>& clique);
    void process_am1(std::vector<int> am1);
    void get_core(bool skip_heuristics = false);
    void process_core();
    void handle_core(bool remember);
    void process_sels();
    void process_sums();
    void normalize_active_objective_assumptions();
    void remove_contradictory_objective_assumptions();
    bool is_active_objective_lit(int l) const;
    std::pair<TotTree*, std::string> create_sum();
    std::pair<TotTree*, int> update_sum(int assump);
    void set_bound(TotTree* tobj, int rhs, std::optional<long> weight = std::nullopt, const std::string& totalizer_id = "");
    std::optional<int> exhaust_core(TotTree* tobj, const std::string& totalizer_id);
    void trim_core();
    void minimize_core();

    void ensure_backend_synced();
    bool stop_or_interrupted(bool check_sat_unknown = false);

private:
    SolverOptions opts_{};

    // IncrOLL.__init__ persistent state (1:1 intent)
    long num_calls_{0};
    int verbose_{0};
    bool exhaust_{false};
    std::string solver_name_{"g4"};
    bool adapt_{false};
    bool minz_{false};
    int trim_{0};
    SolveStatus status_{SolveStatus::UNKNOWN};
    bool core_memory_{false};
    int core_replay_{0};
    std::vector<int> last_assumptions_{};
    std::deque<std::vector<std::vector<int>>> core_history_{};
    std::vector<int> model_{};
    std::unordered_set<int> model_set_{};
    std::unordered_map<std::string, int> am1_sel_cache_{};
    int levl_{0};
    std::vector<long> blop_{};
    bool full_stratified_{true};
    int bstr_{0};
    bool hard_{false};
    std::unordered_map<long, std::vector<int>> wstr_{};
    double sdiv_{0.0};
    int done_{0};

    // selectors and mappings
    std::vector<int> sels_{};
    std::unordered_map<int, int> smap_{};
    std::vector<int> sall_{};
    std::unordered_map<int, std::vector<int>> s2cl_{};
    std::unordered_set<int> sneg_{};
    // MaxSAT working state
    int pool_top_{0};
    std::unordered_map<int, long> wght_{};
    std::vector<int> wght_order_{};
    std::unordered_map<int, long> original_wght_{};
    std::unordered_set<int> all_sels_{};
    // Pending IPAMIR weight changes seed the next invalidation step.
    std::unordered_map<int, long> transition_weights_{};
    std::vector<int> sums_{};
    std::unordered_map<int, int> bnds_{};
    std::unordered_map<int, int> bnds_history_{};
    std::unordered_map<int, TotTree*> tobj_{};
    std::unordered_map<int, long> swgt_{};
    std::unordered_map<std::string, std::unordered_set<int>> sum_to_rels_{};
    std::shared_ptr<Consequence> consequence_{nullptr};
    std::vector<int> impossible_lits_{};
    std::unordered_map<int, std::string> lit_to_totalizerid_{};
    ConsequenceMap lit_to_consequence_{};
    TotalizerCache totalizers_{};
    // Lower bound restored by Algorithm 3 after each update.
    long cost_{0};

    // assumptions-related state
    std::vector<int> assumptions_{};
    std::vector<int> neg_ass_{};
    std::vector<int> sels_ass_{};
    std::vector<int> sels_impossible_{};

    // variable mapping
    std::unordered_map<int, int> e2i_{};
    std::unordered_map<int, int> i2e_{};

    // init tail field
    std::optional<int> fix_nv_{};

    // core working fields
    long minw_{0};
    std::vector<int> original_core_{};
    std::vector<int> core_{};
    std::vector<int> core_sels_{};
    std::vector<int> core_sums_{};
    std::vector<int> rels_{};
    std::unordered_set<int> garbage_{};
    std::unordered_set<int> sels_set_{};

    // SAT backend state
    std::vector<std::vector<int>> hard_clauses_{};
    bool backend_built_{false};
    GlucoseBackend sat_{};
    bool closed_{false};
    std::atomic<bool> stop_requested_{false};
    bool interrupted_last_solve_{false};
};

}  // namespace oll
