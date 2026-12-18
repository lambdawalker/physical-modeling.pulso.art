# No plug-in, SDK, windowing or graphics dependencies for the default suite.
CXX ?= c++
WORKSPACE ?= ..
CXXFLAGS ?= -O2
FLAGS = -std=c++20 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -Iinclude
HEADERS = $(wildcard include/pulso/*.hpp include/pulso/art/*.hpp)

.PHONY: test check gallery
test: build/models
	./build/models

build/models: tests/models.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< -o $@

# Require each public header to compile without a precompiled prefix.
check:
	@set -e; for header in $(HEADERS); do \
	  printf '#include "%s"\n' "$$header" | $(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS) -x c++ -fsyntax-only -; \
	done

# Optional. Use Common and existing bgfx objects to render the catalog.
COMMON ?= $(WORKSPACE)/Common
CAIRO_LIBS ?= -lcairo
gallery:
	mkdir -p build docs
	$(CXX) $(CPPFLAGS) $(FLAGS) $(CXXFLAGS) -I"$(COMMON)/include" examples/gallery.cpp $(BGFX_LIBS) $(CAIRO_LIBS) -o build/gallery
	$(RUNNER) ./build/gallery
