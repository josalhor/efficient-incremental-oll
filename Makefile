CXX ?= g++
PYTHON ?= python3
GLUCOSE := third_party/glucose-syrup-4.1
JEM := build/allocator
ALLOC := $(JEM)/lib/libjemalloc.a
CPPFLAGS += -Iinclude -Ithird_party/cardenc -I$(GLUCOSE) -Ithird_party/ipamir -I$(JEM)/include -DGlucose=OLLGlucose
CXXFLAGS ?= -O3 -DNDEBUG -std=c++17 -fvisibility=hidden -ffunction-sections -fdata-sections -fno-semantic-interposition -fomit-frame-pointer -ffp-contract=fast
ENABLE_LTO ?= 1
ENABLE_MARCH_NATIVE ?= 1
ifeq ($(ENABLE_LTO),1)
CXXFLAGS += -flto=auto
endif
ifeq ($(ENABLE_MARCH_NATIVE),1)
CXXFLAGS += -march=native
endif

CORE := src/core/incr_oll.cc src/core/glucose_backend.cc $(GLUCOSE)/core/Solver.cc $(GLUCOSE)/utils/Options.cc $(GLUCOSE)/utils/System.cc
OBJECTS := $(patsubst %.cc,build/%.o,$(CORE))
GLUE := build/src/ipamir/ipamir.o
LIB := build/libipamirincr-oll-cpp.a

.PHONY: all python clean
all: $(LIB) build/LIBS

build/%.o: %.cc
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d) $(GLUE:.o=.d)

$(JEM)/Makefile:
	mkdir -p $(JEM)
	cp -R third_party/jemalloc/. $(JEM)/
	cd $(JEM) && chmod +x build-aux/* include/jemalloc/*.sh include/jemalloc/internal/*.sh && sh autogen.sh --disable-shared --enable-static

$(ALLOC): $(JEM)/Makefile
	$(MAKE) -C $(JEM) lib/libjemalloc.a

$(GLUE): $(JEM)/Makefile
$(LIB): $(GLUE) $(OBJECTS)
	$(AR) rcs $@ $^

build/LIBS: $(ALLOC)
	echo "$(abspath $(ALLOC)) -lpthread -ldl" > $@

python:
	$(PYTHON) setup.py build_ext --inplace

clean:
	rm -rf build incr_oll*.so
