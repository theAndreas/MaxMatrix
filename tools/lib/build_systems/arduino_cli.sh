#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The build system arduino-cli: how a target with BUILD_SYSTEM=arduino-cli is set up, how an
# example is compiled for it, and the flags clang-tidy reads it with. tools/common.sh sources this
# file and calls the functions arduino_cli_*, which target_setup() and the others there describe;
# every function works on the target select_target() selected, through its FQBN, ARDUINO_CORE,
# ARDUINO_BOARD_URLS and DATABASE_EXAMPLE. This file comes from the template.

# Prints the name of every example the selected target compiles, one per line: those EXAMPLES
# names, else every folder of examples/. Fails on a name that is no folder there, as a misspelt
# one would be compiled by no target, without a word.
list_examples() {
  local example
  if ((${#EXAMPLES[@]} > 0)); then
    for example in "${EXAMPLES[@]}"; do
      if [[ ! -d "${ROOT_DIR}/examples/${example}" ]]; then
        err "Target ${TARGET}: EXAMPLES names ${example}, which is no folder of examples/."
        return 1
      fi
      echo "${example}"
    done
    return 0
  fi
  local dir
  for dir in "${ROOT_DIR}"/examples/*/; do
    basename "${dir}"
  done
}

# Installs the cores of the selected target, pinned, from the index of ARDUINO_BOARD_URLS as well
# if it names one.
arduino_cli_setup() {
  local urls=()
  if [[ -n "${ARDUINO_BOARD_URLS}" ]]; then
    urls=(--additional-urls "${ARDUINO_BOARD_URLS}")
  fi
  download arduino-cli core update-index "${urls[@]}"
  download arduino-cli core install "${ARDUINO_CORE[@]}" "${urls[@]}"
}

# Prints the bin directory of the avr-gcc that arduino-cli uses for FQBN.
avr_gcc_bin_dir() {
  local properties
  properties="$(arduino-cli compile --fqbn "${FQBN}" --show-properties \
    "${ROOT_DIR}/examples/${DATABASE_EXAMPLE}" 2>/dev/null)"
  sed -n 's/^compiler\.path=//p' <<< "${properties}"
}

# The warnings the host build has (cmake/checks.cmake) beyond the -Wall -Wextra of --warnings all.
# On the board they find what the host's compiler lets pass: avr-gcc 7.3 reports a sum or a
# product of two uint8_t handed back as a uint8_t, which GCC 15 and clang let pass, and on a
# 32-bit board, where uint_fast8_t is 32 bits wide, the cast back to the exact width that
# coding-style.md T-1 asks for. First, so that a variant's own flags can turn one of them off again.
readonly BOARD_WARNINGS="-Wconversion -Wsign-conversion -Wshadow"

# Compiles an example in a variant into <target build dir>/<variant>/<example> and prints what
# arduino-cli prints. BOARD_WARNINGS and the flags of the variant go into
# compiler.cpp.extra_flags, which reaches every C++ file of the build, the core's and its
# libraries' as well, but no C file. Its callers test its status, which turns off set -e within it, so it returns
# on a failure itself.
# Arguments:
#   variant: one of VARIANTS
#   example: the name of a folder in examples/
compile_example() {
  local variant="$1"
  local example="$2"
  local args=(
    --fqbn "${FQBN}"
    --library "${ROOT_DIR}"
    --warnings all
    --build-path "$(target_build_dir)/${variant}/${example}"
  )
  local flags
  flags="$(variant_flags "${variant}")" || return
  flags="${flags//$'\n'/ }"
  args+=(--build-property "compiler.cpp.extra_flags=${BOARD_WARNINGS}${flags:+ ${flags}}")
  arduino-cli compile "${args[@]}" "${ROOT_DIR}/examples/${example}" 2>&1
}

# Prints the path of the file arduino_cli_build() keeps what arduino-cli printed for an example
# in, which arduino_cli_sizes() reads.
# Arguments:
#   variant, example
arduino_cli_log() {
  local variant="$1"
  local example="$2"
  local dir
  dir="$(target_build_dir)"
  echo "${dir}/${variant}/${example}.log"
}

# Compiles every example in a variant, or the one named, and fails where one does not compile
# or warns in a file of the project's own, as own_warnings() of common.sh reads it: not in the
# board's core, cores/arduino/ of Arduino's own or another of a third party's, as cores/xmega/ of
# XMegaForArduino's, nor in a library outside the repository, one that comes with the core, as
# SPI, or one installed beside it, which BOARD_WARNINGS reach as well. A warning with no file, as
# cc1plus gives of an option of a variant, fails it too, as it did before the warnings were read
# by their file.
# Arguments:
#   variant: one of VARIANTS
#   example: optional, the name of a folder in examples/
arduino_cli_build() {
  local variant="$1"
  local to_build=("${2:-}")
  if [[ -z "${to_build[0]}" ]]; then
    local listed
    listed="$(list_examples)"
    mapfile -t to_build <<< "${listed}"
  fi
  local label
  label="$(target_label "${variant}")"
  local failed=0
  local example
  local log
  local output
  local warnings
  for example in "${to_build[@]}"; do
    log="$(arduino_cli_log "${variant}" "${example}")"
    mkdir -p "${log%/*}"
    rm -f "${log}"
    if ! output="$(compile_example "${variant}" "${example}")"; then
      err "${example} (${label}) does not compile:"
      err "${output}"
      failed=1
      continue
    fi
    echo "${output}" > "${log}"
    warnings="$(own_warnings "${output}" "${ROOT_DIR}" 1)"
    if [[ -n "${warnings}" ]]; then
      err "${example} (${label}) warns:"
      err "${warnings}"
      failed=1
    fi
  done
  return "${failed}"
}

# Prints the name of every example, which arduino_cli_build() compiles each.
arduino_cli_programs() {
  list_examples
}

# Prints the path of the ELF file of an example that arduino_cli_build() made.
arduino_cli_elf() {
  elf_of "$@"
}

# Prints flash and RAM of an example as arduino-cli reported them, nothing where it did not
# compile.
# Arguments:
#   variant, example
arduino_cli_sizes() {
  local log
  log="$(arduino_cli_log "$1" "$2")"
  if [[ ! -f "${log}" ]]; then
    return 0
  fi
  local output
  output="$(< "${log}")"
  local flash
  local ram
  flash="$(sed -n 's/^Sketch uses* \([0-9]*\) bytes.*/\1/p' <<< "${output}")"
  ram="$(sed -n 's/^Global variables uses* \([0-9]*\) bytes.*/\1/p' <<< "${output}")"
  echo "${flash} ${ram}"
}

# Writes the database of a variant for the sources of src/ and of the examples the target compiles
# with the flags of arduino_flags(), rewritten for clang into <dir> with
# tools/lib/build_systems/clang_database.py, and prints the folder of the one with avr-gcc's
# flags, which tools/self_contained_headers.py compiles each header with. Read as avr-gcc's, clang
# guesses the folders of the C library for the host: its <limits.h> goes on with #include_next to
# the host's, which does not compile for the AVR, and every file that includes it, as through the
# ETL, stops part of the way, with findings of what is left.
# Arguments:
#   variant: one of TIDY_VARIANTS
#   dir: the folder to write into
arduino_cli_database() {
  local variant="$1"
  local dir="$2"
  local files
  list_files files '\.(cpp|ino)$' 'src/*' 'examples/*'
  local sources
  target_files sources "${files[@]}"
  local build="${BUILD_DIR}/tidy/arduino/${TARGET}/${variant}"
  local flags
  flags="$(arduino_flags "${variant}" "${build}")"
  local compiler_dir="${build}/compiledb"
  write_database "${compiler_dir}" "${flags}" "${sources[@]}"
  python3 "${ROOT_DIR}/tools/lib/build_systems/clang_database.py" "${compiler_dir}" "${dir}" \
    || return
  echo "${compiler_dir}"
}

# Writes <dir>/compile_commands.json for the files given, with the flags of arduino_flags() of
# tools/lib/build_systems/arduino_cli.sh.
# Arguments:
#   dir, flags, then the files
write_database() {
  local dir="$1"
  local flags="$2"
  shift 2
  mkdir -p "${dir}"
  jq -n --arg dir "${ROOT_DIR}" --argjson flags "${flags}" '
    $ARGS.positional | map({
      directory: $dir,
      file: .,
      arguments: ($flags
        + (if endswith(".ino") then ["-x", "c++", "-include", "Arduino.h"]
           else [] end)
        + [.])
    })' --args "$@" > "${dir}/compile_commands.json"
}

# Prints the path of the ELF file that compile_example made.
elf_of() {
  local variant="$1"
  local example="$2"
  local dir
  dir="$(target_build_dir)"
  echo "${dir}/${variant}/${example}/${example}.ino.elf"
}

# Prints, as a JSON array, the arguments arduino-cli compiles a file of the sketch
# DATABASE_EXAMPLE with in VARIANT, without the file, its output and -w, and changed for the
# checks; tools/lib/build_systems/clang_database.py changes them for clang after.
# Compiled with the defines of the variant, as arduino-cli finds the libraries a sketch needs by
# its includes: one that only a variant includes, as SPI under a switch, has its folder in the
# database of that variant alone. Only the defines: a plugin or an optimization of avr-gcc means
# nothing to clang.
# - The include folders outside the repository, the core's and the board's, become -isystem,
#   so that nothing is reported from headers we do not own.
# - -Wall -Wextra, so that clang's own warnings are reported as well.
# - -Wno-unknown-attributes: clang does not know avr-gcc's attribute __progmem__, which
#   PROGMEM stands for, and takes the tables as in RAM. That changes nothing clang-tidy checks.
# Arguments:
#   variant: one of TIDY_VARIANTS
#   dir: a folder for arduino-cli's own build and database
arduino_flags() {
  local variant="$1"
  local dir="$2"
  local flags
  flags="$(variant_flags "${variant}")"
  local flag
  local defines=()
  while IFS= read -r flag; do
    if [[ "${flag}" == -D* ]]; then
      defines+=("${flag}")
    fi
  done <<< "${flags}"
  local args=(
    --fqbn "${FQBN}"
    --library "${ROOT_DIR}"
    --only-compilation-database
    --build-path "${dir}"
  )
  if ((${#defines[@]} > 0)); then
    args+=(--build-property "compiler.cpp.extra_flags=${defines[*]}")
  fi
  arduino-cli compile "${args[@]}" "${ROOT_DIR}/examples/${DATABASE_EXAMPLE}" >/dev/null
  jq --arg root "${ROOT_DIR}" '[.[] | select(.file | endswith(".ino.cpp"))][0]
    | .file as $file
    | .arguments
    | del(.[index("-o"), index("-o") + 1])
    | map(select(. != $file and . != "-w"))
    | map(if startswith("-I") and (startswith("-I" + $root) | not)
          then "-isystem" + .[2:] else . end)
    + ["-Wall", "-Wextra", "-Wno-unknown-attributes"]' \
    "${dir}/compile_commands.json"
}
