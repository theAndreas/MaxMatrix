# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# What every build on the host is checked with, for CMakeLists.txt to include: the warnings,
# the instrumentation of the presets sanitize and coverage, the option of the presets cxx20 and
# clang-cxx20, and the tests of what must not compile. This file comes from the template and is
# brought up to date with `copier update`; what the project builds is in CMakeLists.txt.
#
#   CHECK_WARNINGS     the warnings, for target_compile_options(); errors only where
#                      CMAKE_COMPILE_WARNING_AS_ERROR is on, as the ci- presets set it
#   CHECK_INSTRUMENT   --coverage, or the sanitizers, for the compile and the link options
#   add_host_tests(VARIANT name LIBRARY target FEATURE feature [NO_PRETTY_VALUES]
#                  [PROPERTIES prop value...])
#   add_compile_fail_tests(DIRECTORY dir STANDARDS std... INCLUDES dir...)
#   add_compile_warn_tests(DIRECTORY dir STANDARDS std... INCLUDES dir...)
#   add_fuzzers(DIRECTORY dir LIBRARY target)

option(MAXMATRIX_COVERAGE "Build with --coverage, for gcovr" OFF)
option(MAXMATRIX_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
option(MAXMATRIX_FUZZ "Build the fuzzers of test/fuzz/, with libFuzzer, ASan and UBSan" OFF)
option(MAXMATRIX_CXX20 "Build code and tests as C++20, as a newer toolchain does" OFF)

# CMakeLists.txt picks the standards by the option; it is the project's, and copier update leaves
# it as it is. One from before the option would build C++17 under the name of C++20 and pass, so
# the configure fails where nothing read the option.
function(check_cxx20_note_read variable access)
  if(access STREQUAL "READ_ACCESS")
    set_property(GLOBAL PROPERTY CHECK_CXX20_READ ON)
  endif()
endfunction()
function(check_cxx20_read)
  get_property(read GLOBAL PROPERTY CHECK_CXX20_READ)
  if(NOT read)
    message(FATAL_ERROR "MAXMATRIX_CXX20 is on, but CMakeLists.txt never reads it and "
      "builds in its own standards: pick them by the option, as the template's "
      "CMakeLists.txt does.")
  endif()
endfunction()
if(MAXMATRIX_CXX20)
  variable_watch(MAXMATRIX_CXX20 check_cxx20_note_read)
  cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL check_cxx20_read)
endif()

# ccache where it is installed, as in the dev container, so that a build that compiles what an
# earlier one compiled, in another clone, worktree or build folder, takes it from the cache. Paths
# below the source folder are hashed relative to it (base_dir), and written so into the debug
# information and __FILE__ (-ffile-prefix-map): with -g, ccache otherwise hashes the absolute
# folder, and no other worktree ever hits. A debugger finds the sources from the project's root.
# Not under --coverage, whose notes need the absolute paths for gcovr; ccache hits there only in
# the same folder. A launcher set by the caller wins.
find_program(CHECK_CCACHE ccache)
if(CHECK_CCACHE AND NOT DEFINED CMAKE_CXX_COMPILER_LAUNCHER)
  set(CMAKE_CXX_COMPILER_LAUNCHER ${CHECK_CCACHE} base_dir=${CMAKE_SOURCE_DIR})
  if(NOT MAXMATRIX_COVERAGE)
    add_compile_options(-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=)
  endif()
endif()

# -Wconversion and -Wsign-conversion above all: an int has 16 bits on the AVR, and a
# conversion that is harmless on the host can lose a value there. Braced initialization finds
# a narrowing only where a variable is initialized, not in the arithmetic after it. -Wshadow,
# as a name that hides another is read as the other. No -Werror: CMAKE_COMPILE_WARNING_AS_ERROR
# decides, on in CI and under `make check`, off while somebody is in the middle of debugging.
set(CHECK_WARNINGS -Wall -Wextra -Wconversion -Wsign-conversion -Wshadow)

set(CHECK_INSTRUMENT)
if(MAXMATRIX_COVERAGE)
  list(APPEND CHECK_INSTRUMENT --coverage)
  # And whether each condition of a decision alone turns its outcome, MC/DC, which gcovr reads
  # beside the lines and branches (docs/testing.md TS-4): GCC from 14. Without it,
  # tools/coverage.sh checks no condition and would not say so, so the configuration does.
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 14)
    list(APPEND CHECK_INSTRUMENT -fcondition-coverage)
  else()
    message(WARNING "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} measures no condition: "
                    "tools/coverage.sh checks the lines and branches alone. GCC 14 and later do.")
  endif()
endif()
if(MAXMATRIX_SANITIZE)
  list(APPEND CHECK_INSTRUMENT -fsanitize=address,undefined
       -fno-sanitize-recover=all -fno-omit-frame-pointer)
endif()
# The library as well as each fuzzer: libFuzzer steers by the coverage of the code it reaches, and
# code built without -fsanitize=fuzzer-no-link is code it cannot see into. clang only, which
# brings libFuzzer; the preset fuzz names it.
if(MAXMATRIX_FUZZ)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "MAXMATRIX_FUZZ needs clang, which brings libFuzzer: cmake --preset fuzz")
  endif()
  list(APPEND CHECK_INSTRUMENT -fsanitize=fuzzer-no-link,address,undefined
       -fno-sanitize-recover=all -fno-omit-frame-pointer)
  # What the preset fuzz builds: the fuzzers of add_fuzzers() and nothing else, as the other
  # presets build and run the tests. Here rather than in add_fuzzers(), so that a project that
  # calls it nowhere builds nothing instead of failing on a target it lacks.
  add_custom_target(max_matrix_fuzzers)
endif()

# The tests on the host, by their level (docs/testing.md TS-33): each test file below test/unit/,
# test/multi_unit/ and test/component/, named <Class>Test.cpp or <name>_test.cpp, goes into the
# program of its level, max_matrix_test_<VARIANT>_<level>, with the sources of test/support/,
# linked with LIBRARY and GoogleTest, in the standard of FEATURE, as cxx_std_17. A level without
# a test has no program. Each test is one of CTest, <VARIANT>/<level>/<Suite>.<Test>, labelled
# with its level, so that `ctest -L unit` runs the unit tests alone; and each program runs once
# more as a whole, <VARIANT>/<level>/shuffled, labelled shuffled as well, its tests in a random
# order and twice: CTest runs each test in a process of its own, which never shows one that
# passes only after another or leaves behind what trips the next (TS-17); the order it took is
# the seed in its output. The presets sanitize run the programs as a whole alone and leave out the
# single tests by their names, a / and the level before a name with a dot, so a program registered
# otherwise, which has no run as a whole, takes no such prefix: each process registers every test
# of its program before it runs its one, which under the sanitizers took most of the run. By the
# name, not by a second label, as CMake's versions differ in how gtest_discover_tests() hands on a
# list. PROPERTIES go to each test, the single ones and the run as a whole,
# as a RESOURCE_LOCK where tests share what only one may hold. NO_PRETTY_VALUES, the option of
# gtest_discover_tests(), names a case of a parameterized test in CTest as the test names it
# (TS-14), .../Suite.Test/Umlaut; without it CMake puts the value as GoogleTest prints it in place
# of the name, for a struct its bytes, the addresses its pointers hold among them, which may
# change with every build. The programs of the unit tests are dependencies of the target
# unit_tests, which `make unit` builds alone. A test file anywhere else below test/ but the cases
# of what must not compile or must warn and the fuzzers fails the configuration, as no program
# would build it and it would pass unseen.
function(add_host_tests)
  cmake_parse_arguments(PARSE_ARGV 0 arg "NO_PRETTY_VALUES" "VARIANT;LIBRARY;FEATURE" "PROPERTIES")
  set(names)
  if(arg_NO_PRETTY_VALUES)
    set(names NO_PRETTY_VALUES)
  endif()
  set(root ${CMAKE_SOURCE_DIR}/test)
  file(GLOB_RECURSE tests RELATIVE ${root} CONFIGURE_DEPENDS ${root}/*Test.cpp ${root}/*_test.cpp)
  list(FILTER tests EXCLUDE REGEX "^(compile_fail|compile_warn|fuzz)/")
  set(misplaced ${tests})
  list(FILTER misplaced EXCLUDE REGEX "^(unit|multi_unit|component)/")
  if(misplaced)
    list(JOIN misplaced "\n  test/" listed)
    message(FATAL_ERROR "A test outside test/unit/, test/multi_unit/ and test/component/, "
                        "which no program builds (docs/testing.md TS-33):\n  test/${listed}")
  endif()
  file(GLOB_RECURSE support CONFIGURE_DEPENDS ${root}/support/*.cpp)
  if(NOT TARGET unit_tests)
    add_custom_target(unit_tests)
  endif()
  foreach(level IN ITEMS unit multi_unit component)
    set(sources ${tests})
    list(FILTER sources INCLUDE REGEX "^${level}/")
    if(NOT sources)
      continue()
    endif()
    list(TRANSFORM sources PREPEND ${root}/)
    set(program max_matrix_test_${arg_VARIANT}_${level})
    add_executable(${program} ${sources} ${support})
    target_compile_features(${program} PRIVATE ${arg_FEATURE})
    # The root, so that a test includes what it shares as "test/support/...", as Google wants an
    # include to name the directory.
    target_include_directories(${program} PRIVATE ${CMAKE_SOURCE_DIR})
    target_compile_options(${program} PRIVATE ${CHECK_WARNINGS} ${CHECK_INSTRUMENT})
    target_link_libraries(${program} PRIVATE ${arg_LIBRARY} GTest::gtest_main)
    if(level STREQUAL "unit")
      add_dependencies(unit_tests ${program})
    endif()
    gtest_discover_tests(${program} TEST_PREFIX ${arg_VARIANT}/${level}/ ${names}
                         PROPERTIES LABELS ${level} ${arg_PROPERTIES})
    set(shuffled ${arg_VARIANT}/${level}/shuffled)
    add_test(NAME ${shuffled} COMMAND ${program} --gtest_shuffle --gtest_repeat=2)
    set_tests_properties(${shuffled} PROPERTIES LABELS "${level};shuffled" ${arg_PROPERTIES})
  endforeach()
endfunction()

# What must not compile: each .cpp file in DIRECTORY uses the library wrongly, and its test
# passes only if the compiler stops it with an error that names what its line
# "// Expected: ..." names, in the error's own line or in a note on it: the message of a
# static_assert, or the name of the function that is not constexpr and so ends a constant
# evaluation, as one does that a value which does not fit calls; no static_assert can test a
# function's argument. A stop that went missing, or another error, fails it, so the line names
# what only the intended stop says. The compiler is called directly, with -fsyntax-only and in
# each of STANDARDS, as avr-gcc builds a sketch and as the tests are built: a check may differ
# between them, as one that leans on a rule of C++17. No target, so that tests run in parallel
# never build in the same tree at once.
function(add_compile_fail_tests)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "DIRECTORY" "STANDARDS;INCLUDES")
  # STANDARD, of one standard, was its keyword up to v0.10.1, and CMakeLists.txt is the
  # project's, which an update leaves as it is: such a call would make no test at all.
  if(arg_UNPARSED_ARGUMENTS OR NOT arg_STANDARDS)
    message(FATAL_ERROR "add_compile_fail_tests() takes STANDARDS std..., as "
                        "add_compile_warn_tests() does, not: ${arg_UNPARSED_ARGUMENTS}")
  endif()
  set(includes)
  foreach(dir IN LISTS arg_INCLUDES)
    list(APPEND includes -I${dir})
  endforeach()
  file(GLOB cases CONFIGURE_DEPENDS ${arg_DIRECTORY}/*.cpp)
  foreach(case IN LISTS cases)
    get_filename_component(name ${case} NAME_WE)
    file(STRINGS ${case} expected REGEX "^// Expected: " LIMIT_COUNT 1)
    string(REGEX REPLACE "^// Expected: " "" expected "${expected}")
    if(expected STREQUAL "")
      message(FATAL_ERROR "${case} names no message: a line \"// Expected: \".")
    endif()
    foreach(standard IN LISTS arg_STANDARDS)
      add_test(NAME compile_fail/${name}/${standard}
               COMMAND ${CMAKE_CXX_COMPILER} -std=${standard} -fsyntax-only
                       ${includes} ${case})
      # GCC says "error: static assertion failed: <message>", Clang "error: static assertion
      # failed due to requirement '...': <message>", both on one line. Of a function that is
      # not constexpr, GCC names it in the error, Clang in a note below. Not in the lines of
      # source both print, which start with a number: they show the case's own text.
      set_tests_properties(
        compile_fail/${name}/${standard}
        PROPERTIES PASS_REGULAR_EXPRESSION
                   "(error|note): [^\n]*${expected}")
    endforeach()
  endforeach()
endfunction()

# What the compiler has to warn of: each .cpp file in DIRECTORY does what compiles but is a
# mistake, as dropping a result MAXMATRIX_NODISCARD marks, and its test passes only if
# the compiler warns with what its line "// Expected: ..." names, a regular expression, in each
# of STANDARDS: a macro may be another attribute in each. Compiled to an object, with the
# warnings of the build, as GCC reports warn_unused_result only when it generates code, not
# under -fsyntax-only. clang-tidy does not read the cases (tools/tidy.sh), which warn on purpose
# and are in no database.
function(add_compile_warn_tests)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "DIRECTORY" "STANDARDS;INCLUDES")
  set(includes)
  foreach(dir IN LISTS arg_INCLUDES)
    list(APPEND includes -I${dir})
  endforeach()
  file(GLOB cases CONFIGURE_DEPENDS ${arg_DIRECTORY}/*.cpp)
  foreach(case IN LISTS cases)
    get_filename_component(name ${case} NAME_WE)
    file(STRINGS ${case} expected REGEX "^// Expected: " LIMIT_COUNT 1)
    string(REGEX REPLACE "^// Expected: " "" expected "${expected}")
    if(expected STREQUAL "")
      message(FATAL_ERROR "${case} names no warning: a line \"// Expected: \".")
    endif()
    foreach(standard IN LISTS arg_STANDARDS)
      add_test(NAME compile_warn/${name}/${standard}
               COMMAND ${CMAKE_CXX_COMPILER} -std=${standard} ${CHECK_WARNINGS} ${includes}
                       -c ${case} -o ${CMAKE_CURRENT_BINARY_DIR}/compile_warn_${name}_${standard}.o)
      set_tests_properties(
        compile_warn/${name}/${standard}
        PROPERTIES PASS_REGULAR_EXPRESSION "warning: [^\n]*${expected}")
    endforeach()
  endforeach()
endfunction()

# The fuzzers: each <Name>Fuzz.cpp or <name>_fuzz.cpp of DIRECTORY defines LLVMFuzzerTestOneInput()
# and becomes the program <Name> in fuzz/ of the build, linked with LIBRARY and libFuzzer, under
# ASan and UBSan, so that what a fuzzer finds is a crash, a read out of bounds or undefined
# behaviour. Only with MAXMATRIX_FUZZ on, each a dependency of max_matrix_fuzzers;
# tools/fuzz.sh runs them.
function(add_fuzzers)
  cmake_parse_arguments(PARSE_ARGV 0 arg "" "DIRECTORY;LIBRARY" "")
  if(NOT MAXMATRIX_FUZZ)
    return()
  endif()
  file(GLOB fuzzers CONFIGURE_DEPENDS ${arg_DIRECTORY}/*Fuzz.cpp ${arg_DIRECTORY}/*_fuzz.cpp)
  foreach(source IN LISTS fuzzers)
    get_filename_component(name ${source} NAME_WE)
    add_executable(${name} ${source})
    add_dependencies(max_matrix_fuzzers ${name})
    target_compile_features(${name} PRIVATE cxx_std_17)
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR})
    target_compile_options(${name} PRIVATE ${CHECK_WARNINGS} ${CHECK_INSTRUMENT})
    target_link_options(${name} PRIVATE -fsanitize=fuzzer,address,undefined)
    target_link_libraries(${name} PRIVATE ${arg_LIBRARY})
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/fuzz)
  endforeach()
endfunction()
