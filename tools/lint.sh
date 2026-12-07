#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Checks the style of the C++ sources (clang-format, cpplint, and the indent
# of the lines that continue a Doxygen command, tools/lib/lint/doc_indent.py), of the
# scripts (shellcheck, with the checks .shellcheckrc turns on) and of the CI
# workflow (actionlint), that every C++ source, script and Python file of the
# repository is ASCII, and that every file of changelog.d/ is an entry as
# tools/changelog.py reads it. With --fix, formats the C++ sources instead of only
# checking them. The Python scripts are read by ruff. The tools run from the
# environment uv.lock pins, through `uv run --frozen`, so that every machine
# checks the same; doc_indent.py needs only Python's standard library.

set -euo pipefail

# shellcheck source=tools/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

readonly UV_RUN=(uv run --frozen)

main() {
  local fix=0
  if [[ "${1:-}" == "--fix" ]]; then
    fix=1
  elif [[ $# -gt 0 ]]; then
    err "Usage: $0 [--fix]"
    exit 2
  fi

  cd "${ROOT_DIR}"
  # The library and its examples, or a firmware and its platform/, the tests, and the code of
  # HOST_CODE beside them.
  local host_code
  host_code_dirs host_code
  local paths=('src/*' 'examples/*' 'platform/*' 'test/*')
  local dir
  for dir in "${host_code[@]}"; do
    paths+=("${dir}/*")
  done
  local sources
  list_files sources '\.(h|cpp|ino)$' "${paths[@]}"
  local scripts
  list_files scripts '\.sh$' '*.sh'
  # The project's own, as ruff, given a folder, would read a submodule's as well.
  local python
  list_files python '\.py$' '*.py'

  local failed=0
  # The lines that continue a command of a Doxygen block start under its text,
  # docs/Documentation.md. clang-format keeps them so, but a line it breaks
  # starts at the margin again, so the indent comes after it.
  if ((fix)); then
    "${UV_RUN[@]}" clang-format -i "${sources[@]}"
    tools/lib/lint/doc_indent.py --fix "${sources[@]}"
  else
    "${UV_RUN[@]}" clang-format --dry-run --Werror \
      "${sources[@]}" || failed=1
    tools/lib/lint/doc_indent.py --check "${sources[@]}" || failed=1
  fi
  # Through tools/lib/lint/cpplint_house.py, which lets a NOLINT of a check of our own, house-*,
  # pass.
  "${UV_RUN[@]}" python tools/lib/lint/cpplint_house.py --quiet "${sources[@]}" || failed=1
  "${UV_RUN[@]}" shellcheck -x "${scripts[@]}" || failed=1
  "${UV_RUN[@]}" actionlint || failed=1
  # CodingStyle F-10: a source is ASCII, the template's own in tools/ as well. grep names the file
  # and the line of each byte above 0x7F, -a also in a file with a NUL; /dev/null keeps it from
  # reading standard input where there is no file. Its status 1 is no match, 2 a file it could
  # not read.
  local text
  list_files text '\.(h|cpp|ino|sh|py)$' '*'
  local status=0
  LC_ALL=C grep -naH $'[\x80-\xff]' /dev/null "${text[@]}" || status=$?
  if ((status == 0)); then
    err "Not ASCII (CodingStyle F-10): write a char beyond it as an escape, or by its name."
    failed=1
  elif ((status > 1)); then
    failed=1
  fi
  "${UV_RUN[@]}" ruff check --quiet --force-exclude "${python[@]}" || failed=1
  tools/changelog.py check || failed=1
  exit "${failed}"
}

main "$@"
