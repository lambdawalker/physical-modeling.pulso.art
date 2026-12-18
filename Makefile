# No plug-in, SDK, windowing or graphics dependencies for the default suite.
CXX ?= c++
PYTHON ?= python3
WORKSPACE ?= ..
CXXFLAGS ?= -O2
FLAGS = -std=c++20 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -Iinclude
HEADERS = $(wildcard include/pulso/*.hpp include/pulso/art/*.hpp)

.PHONY: test check sync gallery
test: build/models
	./build/models
	$(PYTHON) -B -m unittest discover -s tests -p 'test_*.py'

build/models: tests/models.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< -o $@

check:
	$(PYTHON) -B tools/sync.py --workspace "$(WORKSPACE)"

sync:
	$(PYTHON) -B tools/sync.py --workspace "$(WORKSPACE)" --write

# Optional. Use Common and existing bgfx objects to render the catalog.
COMMON ?= $(WORKSPACE)/Common
CAIRO_LIBS ?= -lcairo
gallery:
	mkdir -p build docs
	$(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS) -I"$(COMMON)/include" examples/gallery.cpp $(BGFX_LIBS) $(CAIRO_LIBS) -o build/gallery
	$(RUNNER) ./build/gallery
