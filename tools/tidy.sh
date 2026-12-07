#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Runs clang-tidy on the library and its examples, or on a firmware and its platform/, with the
# flags each target compiles them with, once for each of TIDY_VARIANTS in tools/project.sh, and on
# the tests on the host; the checks are in .clang-tidy. The database of a target and variant is
# build/tidy/targets/<target>/<variant>, written by target_database() of tools/common.sh and
# rewritten for clang by tools/lib/build_systems/clang_database.py, whichever build system wrote it.
# build/tidy/clangd points to that of the first target and variant, which clangd reads for
# examples/ and platform/, see .clangd.
#
# With --database-only it writes the database of the first variant of each target, lists in
# build/tidy/databases the folders of those that name the target's own compiler, one per line,
# for tools/self_contained_headers.py, and stops. clang-tidy runs from the environment uv.lock
# pins, like the tools of lint.sh.
#
# arduino-cli compiles copies of a sketch's files in its build folder, and a finding there would
# point to the copy. So the flags are taken from its compilation database, and a database of our
# own names the files in the repository; an .ino is compiled as C++ with Arduino.h included
# first, which is what arduino-cli adds to it.
#
# The library is read with each target's flags, not only through the host's database: an int has
# 16 bits on the AVR and 32 on the host, and a check that only saw the host would never meet the
# code as the board does. A header is read where a source includes it, and every header of src/
# through build/tidy/headers.cpp as well, which includes them all: one that no source includes,
# as one of templates alone, is read so too. misc-include-cleaner and house-unused-core-include
# report in the main file of a translation unit alone, and neither way makes a header one; so
# each header is read once more as a file of its own, with those two checks alone, each where the
# .clang-tidy of its folder turns it on.
#
# A firmware of several targets has a folder of platform/ for each, and a target compiles its own
# and leaves the others' out. So a source of src/ or examples/ is read with every target, and one
# of platform/ with those whose database has it; one of platform/ that no target compiles fails,
# as it would otherwise never be read. The code of HOST_CODE is read with the tests, and that of
# TIDY_SKIP by a target of the project's own, with a database of its own.
#
# The checks of our own, house-*, are a module of clang-tidy's that tools/lib/tidy/tidy_module.sh
# builds from tools/lib/tidy/tidy_module/ and clang-tidy loads; the database alone does not need
# it.
#
# clang-tidy is called through tools/lib/tidy/tidy_cache.py, which skips a file that passed
# before on the same input, preprocessed, with the same configuration and checks: a second run
# without a change takes seconds, and one after a change reads only the files it reaches. A
# finding is never kept, and shows on every run.

set -euo pipefail

# shellcheck source=tools/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

readonly RUN_CLANG_TIDY=(uv run --frozen run-clang-tidy.py)
readonly TIDY_DIR="${BUILD_DIR}/tidy"
# Relative to the repository, as run_tidy() takes its files.
readonly HEADERS_SOURCE="${TIDY_DIR#"${ROOT_DIR}/"}/headers.cpp"

# Runs clang-tidy on the files given, with the entries the database in <dir> has for them, one
# file per core: clang-tidy alone reads one file after the other. run-clang-tidy prints the
# findings of a file together, and reads every file of the database it is given, so it gets a
# database of these files alone, written beside the others; a file the database lacks fails
# here, as clang-tidy fails on it, rather than going unread. One entry per file: CMake compiles a
# source of the library into each example, and the file would be read once for each.
# Arguments:
#   dir, the header filter (empty for that of .clang-tidy), the checks (empty for those of
#   .clang-tidy and the compiler's warnings), then the files
run_tidy() {
  local dir="$1"
  local header_filter="$2"
  local checks="$3"
  shift 3
  local selected="${TIDY_DIR}/selected/${dir#"${BUILD_DIR}/"}"
  mkdir -p "${selected}"
  jq --arg root "${ROOT_DIR}" '
    def path: if (.file | startswith("/")) then .file else .directory + "/" + .file end;
    ($ARGS.positional | map($root + "/" + .)) as $wanted
    | [.[] | select(path as $path | any($wanted[]; . == $path))] | unique_by(path)
    | . as $entries
    | ($wanted - ($entries | map(path))) as $missing
    | if ($missing | length) > 0
      then error("in no entry of the database: " + ($missing | join(", ")))
      else $entries end' \
    "${dir}/compile_commands.json" --args "$@" > "${selected}/compile_commands.json" ||
    return 1
  local args=(-p "${selected}" -j "$(nproc)" -quiet -hide-progress
    -clang-tidy-binary "${ROOT_DIR}/tools/lib/tidy/tidy_cache.py")
  if [[ -n "${MODULE}" ]]; then
    args+=("-load=${MODULE}")
  fi
  if [[ -n "${header_filter}" ]]; then
    args+=("-header-filter=${header_filter}")
  fi
  # Checks of their own read no warning of the compiler: -checks leaves one out, but not where
  # -Werror has made it an error, as CMake's flags do, and the run is for those checks alone.
  if [[ -n "${checks}" ]]; then
    args+=("-checks=${checks}" "-extra-arg=-w")
  fi
  "${RUN_CLANG_TIDY[@]}" "${args[@]}"
}

# Writes HEADERS_SOURCE, a file that includes the headers given, every header of src/, so that
# clang-tidy reads a header that no source includes, as one of templates alone, which the tests
# include but read as C++17 and with a filter that leaves src/ out. One file, not one per
# header: each header alone is what tools/self_contained_headers.py compiles, and here it would
# only cost time.
# Arguments:
#   the headers, relative to the repository
write_headers_source() {
  local header
  {
    echo '// Written by tools/tidy.sh: every header of src/, for clang-tidy alone.'
    echo '// NOLINTBEGIN(misc-include-cleaner): included to be read, not used'
    for header in "$@"; do
      printf '#include "%s/%s"\n' "${ROOT_DIR}" "${header}"
    done
    echo '// NOLINTEND(misc-include-cleaner)'
  } > "${ROOT_DIR}/${HEADERS_SOURCE}"
}

# Adds to the database in <dir> an entry for each file given, with the flags of a source of src/,
# else of an example, as a library of headers alone has no source: the flags the library is
# compiled with on that target. The source is named in its command as the build system named it,
# arduino-cli relative to the folder of the entry, and replaced in either form. A header is
# compiled as C++, which its name does not say. An entry of an earlier run is replaced.
# Arguments:
#   dir, then the files, relative to the repository
add_entries() {
  local dir="$1"
  shift
  local database="${dir}/compile_commands.json"
  jq --arg root "${ROOT_DIR}" '
    def path: if (.file | startswith("/")) then .file else .directory + "/" + .file end;
    def from($part; $suffix):
      map(select(path | startswith($root + "/" + $part) and endswith($suffix)));
    ($ARGS.positional | map($root + "/" + .)) as $added
    | map(select(path as $path | $added | index($path) | not))
    | (from("src/"; ".cpp") + from("examples/"; ".ino") + from("examples/"; ".cpp")) as $library
    | if ($library | length) == 0
      then error("no source of src/ or examples/ in the database")
      else . end
    | $library[0] as $entry
    | . + [$added[] as $file
      | (if ($file | endswith(".h")) then ["-xc++", $file] else [$file] end) as $in_place
      | $entry
      | if has("arguments")
        then .arguments |= [.[] | if . == $entry.file or . == ($entry | path)
                                     or $entry.directory + "/" + . == ($entry | path)
                                  then $in_place[] else . end]
        else .command |= (split($entry.file) | join($in_place | join(" "))) end
      | .file = $file]' \
    "${database}" --args "$@" > "${database}.new" && mv "${database}.new" "${database}"
}

# Prints those of the files given that the database in <dir> has an entry for, one per line.
# Arguments:
#   dir, then the files, relative to the repository
in_database() {
  local dir="$1"
  shift
  jq -r --arg root "${ROOT_DIR}" '
    def path: if (.file | startswith("/")) then .file else .directory + "/" + .file end;
    map(path) as $paths
    | $ARGS.positional[] | select(($root + "/" + .) as $wanted | any($paths[]; . == $wanted))' \
    "${dir}/compile_commands.json" --args "$@"
}

# Prints, for each of the headers given whose configuration turns on misc-include-cleaner or
# house-unused-core-include, the checks of the two it turns on, separated by a comma, then a tab
# and the header, one per line. The pass of the includes of each header names those checks
# itself, and would bring one back where a project turns it off in its .clang-tidy, for src/ or
# for a folder of it, with a reason of its own. Asked once per folder, as a .clang-tidy holds for
# a folder, of the clang-tidy uv.lock pins, found once rather than through uv run on every call,
# with the module loaded, without which it lists no check of the house. clang-tidy exits with 1
# and says "No checks enabled." for a folder that turns every check off, which is an answer,
# both off; any other failure stops the run, as a folder whose headers were left out unasked
# would pass.
# Arguments:
#   the headers, relative to the repository
include_checks() {
  local clang_tidy
  clang_tidy="$(uv run --frozen sh -c 'command -v clang-tidy')"
  local -A on=()
  local header
  local folder
  local listed
  local status
  local check
  for header in "$@"; do
    folder="${header%/*}"
    if [[ -z "${on[${folder}]+set}" ]]; then
      status=0
      listed="$("${clang_tidy}" "-load=${MODULE}" --list-checks "${header}" -- 2>&1)" ||
        status=$?
      on["${folder}"]=''
      for check in misc-include-cleaner house-unused-core-include; do
        if grep -qx "[[:space:]]*${check}" <<< "${listed}"; then
          on["${folder}"]+="${on[${folder}]:+,}${check}"
        fi
      done
      if [[ -z "${on[${folder}]}" ]] && ((status != 0)) &&
        ! grep -q 'No checks enabled\.' <<< "${listed}"; then
        err "${listed}"
        err "clang-tidy could not say which checks the .clang-tidy of ${folder}/ turns on."
        return 1
      fi
    fi
    if [[ -n "${on[${folder}]}" ]]; then
      printf '%s\t%s\n' "${on[${folder}]}" "${header}"
    fi
  done
}

main() {
  local database_only=0
  if [[ "${1:-}" == "--database-only" ]]; then
    database_only=1
  elif [[ $# -gt 0 ]]; then
    err "Usage: $0 [--database-only]"
    exit 2
  fi

  cd "${ROOT_DIR}"
  mkdir -p "${TIDY_DIR}"
  local sources
  list_files sources '\.(cpp|ino)$' 'src/*' 'examples/*'
  local host_code
  host_code_dirs host_code
  local platform_paths=('platform/*')
  local dir
  for dir in "${host_code[@]}" "${TIDY_SKIP[@]}"; do
    platform_paths+=(":!${dir%/}/*")
  done
  # Asked only where the folder is: a library has none, and list_files fails on no file.
  local platform_sources=()
  if [[ -d platform ]]; then
    list_files platform_sources '\.cpp$' "${platform_paths[@]}"
  fi
  local -A compiled=()
  MODULE=''
  local headers=()
  # The headers of the pass of the includes, by the checks their folder turns on: one run each.
  local -A include_headers=()
  local include_groups=()
  local include_checks_found
  local header
  local found_headers=()
  local headers_source=()
  local found
  if ((!database_only)); then
    MODULE="$(tools/lib/tidy/tidy_module.sh)"
    # Asked by git rather than list_files, which fails on no file: src/ may have no header.
    found="$(git ls-files --cached --others --exclude-standard -- 'src/*.h')"
    if [[ -n "${found}" ]]; then
      mapfile -t headers <<< "${found}"
      write_headers_source "${headers[@]}"
      headers_source=("${HEADERS_SOURCE}")
      found="$(include_checks "${headers[@]}")"
      if [[ -n "${found}" ]]; then
        while IFS=$'\t' read -r include_checks_found header; do
          include_headers["${include_checks_found}"]+="${header}"$'\n'
        done <<< "${found}"
        found="$(printf '%s\n' "${!include_headers[@]}" | sort)"
        mapfile -t include_groups <<< "${found}"
      fi
    fi
  fi

  # Each variant takes other branches of #if, and each target other ones again. The first of both
  # is the one clangd reads, see .clangd.
  local failed=0
  local target
  local variant
  local compiler_database
  local label
  local own
  local source
  local target_sources
  local databases=()
  for target in "${TARGETS[@]}"; do
    select_target "${target}"
    for variant in "${TIDY_VARIANTS[@]}"; do
      dir="${TIDY_DIR}/targets/${target}/${variant}"
      compiler_database="$(target_database "${variant}" "${dir}")"
      if ((database_only)); then
        databases+=("${compiler_database}")
        break
      fi
      label="$(target_label "${variant}")"
      if ((${#headers[@]} > 0)); then
        add_entries "${dir}" "${headers_source[@]}" "${headers[@]}" || failed=1
      fi
      own=()
      if ((${#platform_sources[@]} > 0)); then
        found="$(in_database "${dir}" "${platform_sources[@]}")"
        if [[ -n "${found}" ]]; then
          mapfile -t own <<< "${found}"
        fi
      fi
      # The examples of the target alone: one of another, which stops the compiler for any board
      # but its own, is no entry of this database.
      target_files target_sources "${sources[@]}"
      for source in "${own[@]}" "${target_sources[@]}"; do
        compiled["${source}"]=1
      done
      echo "clang-tidy, ${label}:"
      run_tidy "${dir}" '' '' "${target_sources[@]}" "${own[@]}" "${headers_source[@]}" ||
        failed=1
      # misc-include-cleaner and house-unused-core-include report in the main file alone, so each
      # header is read as one, with no other check: a warning such as -Wunused-macros reports in
      # the main file alone as well, and on a header, whose macros a sketch uses, it would be
      # wrong. Each header with those of the two that its .clang-tidy turns on.
      for include_checks_found in "${include_groups[@]}"; do
        mapfile -t found_headers < <(printf '%s' "${include_headers[${include_checks_found}]}")
        echo "clang-tidy, ${label}, the includes of each header (${include_checks_found}):"
        run_tidy "${dir}" '' "-*,${include_checks_found}" "${found_headers[@]}" || failed=1
      done
    done
  done
  if ((!database_only)); then
    for source in "${platform_sources[@]}" "${sources[@]}"; do
      if [[ -z "${compiled[${source}]:-}" ]]; then
        err "${source} is compiled by no target of tools/project.sh, so clang-tidy never reads it."
        failed=1
      fi
    done
  fi
  ln -sfn "targets/${TARGETS[0]}/${TIDY_VARIANTS[0]}" "${TIDY_DIR}/clangd"
  if ((database_only)); then
    printf '%s\n' "${databases[@]}" > "${TIDY_DIR}/databases"
    printf 'Wrote %s/compile_commands.json\n' "${databases[@]}"
    exit 0
  fi

  # The tests on the host, against the mock, with the database CMake writes. Only what lies in
  # test/: the tests are C++17, and the headers of the library, checked above as the gnu++11
  # they are, would be held to C++17. Not the sources of the mock in test/mock/, which stands in
  # for the Arduino core and follows it, not the Google style; its headers are read through the
  # tests that include them, as the filter below takes all of test/. Nor what lies in
  # test/compile_fail/, which must not compile, and in test/compile_warn/, which warns on
  # purpose: neither is in a database. And the code of HOST_CODE, which CMake builds beside
  # the tests, and its headers.
  local paths=('test/*' ':!test/mock/*' ':!test/compile_fail/*' ':!test/compile_warn/*'
    ':!test/fuzz/*')
  local filter='test'
  for dir in "${host_code[@]}"; do
    paths+=("${dir}/*")
    filter+="|${dir}"
  done
  for dir in "${TIDY_SKIP[@]}"; do
    paths+=(":!${dir%/}/*")
  done
  local tests
  list_files tests '\.cpp$' "${paths[@]}"
  cmake --preset default >/dev/null
  echo "clang-tidy, the tests on the host:"
  run_tidy "${BUILD_DIR}/host" "(^|/)(${filter})/" '' "${tests[@]}" || failed=1

  # The fuzzers, with the database of the preset fuzz, which alone builds them; configured, not
  # built, as clang-tidy compiles each file itself.
  local fuzzers=()
  # Asked only where the folder is: git warns of one it cannot open, as a project has none
  # until its first fuzzer.
  local found=''
  if [[ -d test/fuzz ]]; then
    found="$(git ls-files --cached --others --exclude-standard -- 'test/fuzz/*Fuzz.cpp' \
      'test/fuzz/*_fuzz.cpp')"
  fi
  if [[ -n "${found}" ]]; then
    mapfile -t fuzzers <<< "${found}"
    cmake --preset fuzz >/dev/null
    echo "clang-tidy, the fuzzers:"
    run_tidy "${BUILD_DIR}/fuzz" '(^|/)test/' '' "${fuzzers[@]}" || failed=1
  fi
  exit "${failed}"
}

main "$@"
