# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 orilaxnet. See LICENSE.
# make            - the engine and all examples
# make bin/NAME   - one scene, examples/NAME.cpp or scenes/NAME.cpp
ifeq ($(origin CXX),default)
CXX = $(shell command -v clang++ clang++-18 g++ | head -1)
endif
CXXFLAGS = -std=c++17 -O3 -march=native -ffast-math -pthread -Iengine
ENGINE = shape material clay break stock human pose hair wear people scene fresh denoise
# optional libraries, fetched by ./libs.sh; without them everything builds and draws as ever
ifneq ($(wildcard lib/oidn/ok-*),)
OIDN = -DHAVE_OIDN -isystem lib/oidn/include
LIBS += -Llib/oidn/lib -lOpenImageDenoise -Wl,-rpath,'$$ORIGIN/../lib/oidn/lib'
endif
all: $(patsubst examples/%.cpp,bin/%,$(wildcard examples/*.cpp))
bin/engine.a: $(ENGINE:%=bin/%.o)
	ar rcs $@ $^
bin/stock.o: engine/stock.cpp people/people.dat $(wildcard engine/*.h)
	@mkdir -p bin; $(CXX) $(CXXFLAGS) -DPEOPLE_DAT='"$(CURDIR)/people/people.dat"' -c $< -o $@
bin/denoise.o: engine/denoise.cpp $(wildcard engine/*.h lib/oidn/ok-*)
	@mkdir -p bin; $(CXX) $(CXXFLAGS) $(OIDN) -c $< -o $@
bin/%.o: engine/%.cpp $(wildcard engine/*.h)
	@mkdir -p bin; $(CXX) $(CXXFLAGS) -c $< -o $@
bin/%: examples/%.cpp bin/engine.a
	$(CXX) $(CXXFLAGS) $< bin/engine.a $(LIBS) -o $@
bin/%: scenes/%.cpp bin/engine.a
	$(CXX) $(CXXFLAGS) $< bin/engine.a $(LIBS) -o $@
bin/%: tests/%.cpp bin/engine.a
	$(CXX) $(CXXFLAGS) $< bin/engine.a $(LIBS) -o $@
.PRECIOUS: bin/%.o bin/engine.a
