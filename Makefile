# The index of what builds and checks this repository.
#
# Nothing is decided here: the CMake builds are presets in CMakePresets.json, the Python tools
# are pinned in uv.lock, and each check is a script in tools/. This file only names them, so
# that a developer and CI type the same: every step of the workflows that builds or checks
# something is one of these targets. `make` alone lists them.
#
# Warnings are errors in CI and under `make check`, and not otherwise: the ci- presets, chosen
# by STRICT. GitHub Actions sets CI=true in every job, which is where the default comes from.
# The other checks fail on a finding always: clang-tidy, cppcheck and the compiled examples.
#
# This file comes from the template and is brought up to date with `copier update`. A target of
# the project's own goes into tools/project.mk, included at the top; added to PROJECT_CHECKS, it
# is part of `make check` as well.

SHELL := bash
.SHELLFLAGS := -e -o pipefail -c
.DEFAULT_GOAL := help
# One tool at a time: several of them configure the same build directory, and each runs its
# compiler or analyser on every core already.
.NOTPARALLEL:
# ctest runs one test at a time unless told otherwise, and a project's tests wait on the clock
# and on ports as much as on a core; side by side they take the time of the longest. A test that
# needs something to itself, as a port, says so with RESOURCE_LOCK. A value from the
# environment wins.
export CTEST_PARALLEL_LEVEL ?= $(shell nproc)

STRICT ?= $(CI)
PRESET = $(if $(STRICT),ci-)
# How long each fuzzer runs; tools/fuzz.sh reads it.
export FUZZ_SECONDS ?= 60
PROJECT_CHECKS :=
# The project's headers that name its version, as a firmware's does for what it reports of itself;
# `make changelog` writes the version into them as well. tools/project.mk adds them.
VERSION_HEADERS :=
# The project's files whose pins `make pins` checks, as a platformio.ini that names a platform or
# a library by its URL; tools/project.mk adds them. The template's own, as the Dockerfile's tools,
# the template's workflow moves, and `copier update` brings them.
PIN_FILES :=

# Before the rules, as `check` reads PROJECT_CHECKS when it is read; its targets are listed after
# these all the same, as `make help` reads the files in turn.
-include tools/project.mk

.PHONY: help check lint fmt setup tests unit clang cxx20 cxx20-gcc cxx20-clang sanitize coverage \
        examples sizes self-check stack fuzz tidy cppcheck headers docs arduino-lint changelog pins \
        clean

help: ## This list
	@awk 'BEGIN { FS = ":.*## " } /^## / { printf "\n%s\n", substr($$0, 4) } \
	      /^[a-z0-9-]+:.*## / { printf "  make %-12s %s\n", $$1, $$2 }' $(MAKEFILE_LIST)
	@echo
	@echo '  STRICT=1 for warnings as errors, as in CI; FUZZ_SECONDS=n for a shorter fuzzing run.'

## Everything at once

# Cheap first, so that a typo fails in seconds rather than after the analysers.
check: STRICT := 1
check: ## What CI runs, all of it
check: lint arduino-lint tests clang cxx20 tidy cppcheck headers docs sanitize coverage examples \
       sizes self-check stack fuzz $(PROJECT_CHECKS)

lint: ## The checks of seconds: clang-format, cpplint, shellcheck, actionlint, ruff, changelog.d/
	tools/lint.sh

fmt: ## Format the C++ sources and their comments in place
	tools/lint.sh --fix

setup: ## The pinned Arduino core of each target, and what tools/project.sh prepares
	tools/setup.sh

## Builds, each with its tests

tests: ## The tests on the host, by GCC
	cmake --workflow --preset $(PRESET)default

# The programs of the unit tests of the preset default alone, and their tests, as the loop of a
# change runs them: seconds where the other levels take longer. No unit test is an error, as in a
# project whose tests lie in no level yet (docs/testing.md TS-33).
unit: ## The unit tests on the host alone, by GCC: the quick loop while writing code
	cmake --preset $(PRESET)default
	cmake --build --preset $(PRESET)default --target unit_tests
	ctest --preset $(PRESET)default --label-regex '^unit$$' --label-exclude '^shuffled$$' \
	    --no-tests=error

clang: ## The same tests by clang, which warns about other things
	cmake --workflow --preset $(PRESET)clang

cxx20: ## The same tests as C++20, by GCC and by clang, as a newer toolchain builds the code
cxx20: cxx20-gcc cxx20-clang

# Each half of cxx20 alone, as CI runs them in jobs side by side.
cxx20-gcc: ## The tests as C++20 by GCC alone
	cmake --workflow --preset $(PRESET)cxx20

cxx20-clang: ## The tests as C++20 by clang alone
	cmake --workflow --preset $(PRESET)clang-cxx20

sanitize: ## The tests under AddressSanitizer and UBSan
	cmake --workflow --preset $(PRESET)sanitize

# Into the job's summary as well when there is one, which is CI's.
coverage: ## The tests with --coverage, and what they reach of src/
	tools/coverage.sh $(PRESET)coverage
	if [[ -n "$${GITHUB_STEP_SUMMARY:-}" ]]; then \
	    { echo '```text'; cat build/coverage/coverage.txt; echo '```'; } >> "$$GITHUB_STEP_SUMMARY"; \
	fi

examples: ## Every example for each target and variant, failing on a warning; flash and RAM
	tools/compile_examples.sh | tee -a "$${GITHUB_STEP_SUMMARY:-/dev/null}"

# The table of the last `make examples`, not a build of its own, so that `make check` compiles
# the examples once; FIX=1 writes it into the README.
sizes: ## The table of flash and RAM in README.md against the last make examples
	python3 tools/documented_sizes.py $(if $(FIX),--fix)

self-check: ## examples/SelfCheck in simavr, for each target and variant
	tools/self_check.sh

# Where an AVR target is built by CMake: arduino:avr's avr-gcc 7.3 writes no call graph. What each
# rule of tools/stack.toml cuts is checked against tools/stack_cuts.txt; FIX=1 writes it there.
stack: ## The deepest stack of each program against the RAM it leaves, on each AVR target
	tools/stack.sh $(if $(FIX),--fix)

# Built with clang, which brings libFuzzer, into build/fuzz; what each found before is the corpus
# it goes on from.
fuzz: ## The fuzzers of test/fuzz/, FUZZ_SECONDS each, under ASan and UBSan
	cmake --workflow --preset $(PRESET)fuzz
	tools/fuzz.sh

## Analysers

tidy: ## clang-tidy: the library and the examples with each target's flags, and the tests
	tools/tidy.sh

cppcheck: ## cppcheck over the library
	tools/cppcheck.sh

# The host's database from CMake, each target's from tools/tidy.sh, which lists them in
# build/tidy/databases: each header is compiled by the compiler that database names, so an #if
# only a board takes is compiled for that board.
headers: ## Every header of src/ compiled on its own, for the host and for each target
	cmake --preset default >/dev/null
	tools/tidy.sh --database-only >/dev/null
	python3 tools/self_contained_headers.py build/host @build/tidy/databases

docs: ## The reference from the Doxygen blocks, failing on a gap
	tools/docs.sh

# What git has, tracked or new, copied into build/arduino-lint/<name>: the Library Manager sees
# the repository, not the working tree with its build/ and uv's environments, whose links
# arduino-lint would report.
arduino-lint: ## The rules of the Arduino Library Manager
	tools/arduino_lint.sh

## Housekeeping

# A change adds its entry to changelog.d/ rather than to CHANGELOG.md, so that two pull requests do
# not write the same lines; tools/changelog.py says how an entry is written. The version goes into
# library.properties, library.json and project() of CMakeLists.txt as well, where there are, which
# release.yml compares with the tag, and into the headers of VERSION_HEADERS; it is printed, for the
# tag: commit, then `git tag -a`.
changelog: ## The entries of changelog.d/ into CHANGELOG.md, for a release; VERSION=x.y.z to name it
	python3 tools/changelog.py release $(VERSION) $(addprefix --header ,$(VERSION_HEADERS))

# Each pin of PIN_FILES that a comment `pin:` marks, against the newest release or commit of its
# repository that is a week old; tools/pins.py says how a pin is marked. FIX=1 moves them, as the
# workflow Pins does every week in a pull request of its own.
pins: ## The pins of PIN_FILES against their newest releases; FIX=1 to move them
	python3 tools/pins.py $(if $(FIX),--fix) $(PIN_FILES)

clean: ## Every build directory
	rm -rf build
