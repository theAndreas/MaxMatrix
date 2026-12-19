#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Checks the style of the C++ sources (clang-format, cpplint, the indent of the
# lines that continue a Doxygen command, tools/lib/lint/doc_indent.py, and the
# capital that starts each comment, tools/lib/lint/comment_case.py, and the form
# of each Doxygen comment and block, and a comment of three // lines or more
# that is to be a block, tools/lib/lint/doc_form.py), of the
# scripts (shellcheck, with the checks .shellcheckrc turns on) and of the CI
# workflow (actionlint), that every C++ source, script and Python file of the
# repository is ASCII, that the documents at the root and in docs/ are named as
# coding-style.md F-16 asks, and that every file of changelog.d/ is an entry as
# tools/changelog.py reads it. With --fix, formats the C++ sources instead of only
# checking them. The Python scripts are read by ruff. The tools run from the
# environment uv.lock pins, through `uv run --frozen`, so that every machine
# checks the same; the scripts of tools/lib/lint/ need only Python's standard
# library.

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
  # docs/documentation.md. clang-format keeps them so, but a line it breaks
  # starts at the margin again, so the indent comes after it. Each comment
  # starts with a capital letter, and each Doxygen comment and each block has
  # the form of docs/documentation.md, which no tool rewrites.
  if ((fix)); then
    "${UV_RUN[@]}" clang-format -i "${sources[@]}"
    tools/lib/lint/doc_indent.py --fix "${sources[@]}"
    tools/lib/lint/comment_case.py --fix "${sources[@]}"
  else
    "${UV_RUN[@]}" clang-format --dry-run --Werror \
      "${sources[@]}" || failed=1
    tools/lib/lint/doc_indent.py --check "${sources[@]}" || failed=1
    tools/lib/lint/comment_case.py --check "${sources[@]}" || failed=1
    tools/lib/lint/doc_form.py "${sources[@]}" || failed=1
  fi
  # Through tools/lib/lint/cpplint_house.py, which lets a NOLINT of a check of our own, house-*,
  # pass.
  "${UV_RUN[@]}" python tools/lib/lint/cpplint_house.py --quiet "${sources[@]}" || failed=1
  "${UV_RUN[@]}" shellcheck -x "${scripts[@]}" || failed=1
  "${UV_RUN[@]}" actionlint || failed=1
  # coding-style.md F-10: a source is ASCII, the template's own in tools/ as well. grep names the
  # file and the line of each byte above 0x7F, -a also in a file with a NUL; /dev/null keeps it
  # from reading standard input where there is no file. Its status 1 is no match, 2 a file it
  # could not read.
  local text
  list_files text '\.(h|cpp|ino|sh|py)$' '*'
  local status=0
  LC_ALL=C grep -naH $'[\x80-\xff]' /dev/null "${text[@]}" || status=$?
  if ((status == 0)); then
    err "Not ASCII (coding-style.md F-10): write a char beyond it as an escape, or by its name."
    failed=1
  elif ((status > 1)); then
    failed=1
  fi
  check_document_names || failed=1
  "${UV_RUN[@]}" ruff check --quiet --force-exclude "${python[@]}" || failed=1
  tools/changelog.py check || failed=1
  exit "${failed}"
}

# Fails on a document, a file *.md, at the root or in docs/ that is named otherwise than
# coding-style.md F-16 asks: in docs/ in lower case, its words joined by -; at the root only a
# name a host or a tool looks for, which keeps its upper case, a document of the project's own
# in docs/. Elsewhere a tool may set the name, as GitHub's issue templates or a skill's SKILL.md,
# and an entry of changelog.d/ is named after its branch, so review looks there. Names each file.
check_document_names() {
  local documents
  list_files documents '^(docs/.*|[^/]*)\.md$' '*.md' || return 1
  local failed=0
  local document name
  for document in "${documents[@]}"; do
    name="${document##*/}"
    case "${name}" in
      AGENTS.md | CHANGELOG.md | CLAUDE.md | CODE_OF_CONDUCT.md | CONTRIBUTING.md | LICENSE.md | \
        README.md | SECURITY.md)
        continue
        ;;
    esac
    if [[ "${document}" != */* ]]; then
      err "${document}: a document of the project's own lies in docs/ (coding-style.md F-16)."
      failed=1
    elif [[ ! "${name}" =~ ^[a-z0-9]+(-[a-z0-9]+)*\.md$ ]]; then
      err "${document}: a document is named in lower case, its words joined by -" \
        "(coding-style.md F-16)."
      failed=1
    fi
  done
  return "${failed}"
}

main "$@"
