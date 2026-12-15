#!/bin/bash
#
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Installs what each target of tools/project.sh needs, as the pinned Arduino core of one built by
# arduino-cli, and builds what prepare() there builds beyond them. The dev container runs it when
# it is created, CI before it compiles an example; run it again after ARDUINO_CORE has changed.
# It checks out the submodules as well, where the project has any.
# With --systems it prints the build systems the targets use, one per line, and installs nothing.

set -euo pipefail

# shellcheck source=tools/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

# Checks out the submodules that are not yet, a library the project builds on among them, as a
# clone without --recursive leaves them empty and every build would stop at their first include.
# Only those: one already checked out may be on a branch of its own, with changes, which
# `git submodule update` would take back to the commit the project records, or stop on. Nothing
# for a project without any, nor for a copy of one without git, as a download of its sources.
init_submodules() {
  if [[ ! -f "${ROOT_DIR}/.gitmodules" ]] ||
    ! git -C "${ROOT_DIR}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    return 0
  fi
  init_submodules_of "${ROOT_DIR}"
}

# Checks out the submodules of one repository that are not yet, with theirs, and goes on into
# those that were, whose own may not be: git names a nested one by its path from the top, which
# only its own repository takes as a pathspec.
# Arguments:
#   the repository
init_submodules_of() {
  local repository="$1"
  local status
  status="$(git -C "${repository}" submodule status)"
  # A line of one not checked out is '-', its commit, a space and its path.
  local missing
  missing="$(sed -n 's/^-[0-9a-f]* //p' <<< "${status}")"
  if [[ -n "${missing}" ]]; then
    local paths
    mapfile -t paths <<< "${missing}"
    git -C "${repository}" submodule update --init --recursive -- "${paths[@]}"
  fi
  local present
  # shellcheck disable=SC2016  # $sm_path is git's, expanded by the shell git starts
  present="$(git -C "${repository}" submodule foreach --quiet 'echo "${sm_path}"')"
  if [[ -n "${present}" ]]; then
    local submodules
    mapfile -t submodules <<< "${present}"
    local submodule
    for submodule in "${submodules[@]}"; do
      init_submodules_of "${repository}/${submodule}"
    done
  fi
}

# Installs the skills, agents, rules and hooks grimoire.toml declares, at the versions grimoire.lock
# pins, for every agent client: the reviewer AGENTS.md asks for before a pull request among them. A
# hook is armed only where the clone's user consented: grim asks in a terminal until it is given,
# or `grim consent allow` gives it. Only where grim is, as in the dev container; CI reviews
# nothing and has none.
install_agent_packages() {
  if [[ ! -f "${ROOT_DIR}/grimoire.lock" ]] || ! command -v grim >/dev/null; then
    return 0
  fi
  (cd "${ROOT_DIR}" && grim install)
}

main() {
  # The build systems of the targets, one per line, so that CI installs arduino-cli only where a
  # target needs it.
  if [[ "${1:-}" == "--systems" ]]; then
    local target
    local systems=()
    for target in "${TARGETS[@]}"; do
      select_target "${target}"
      if [[ " ${systems[*]} " != *" ${BUILD_SYSTEM} "* ]]; then
        systems+=("${BUILD_SYSTEM}")
      fi
    done
    printf '%s\n' "${systems[@]}"
    exit 0
  fi
  if [[ $# -gt 0 ]]; then
    err "Usage: $0 [--systems]"
    exit 2
  fi

  init_submodules
  install_agent_packages
  local target
  for target in "${TARGETS[@]}"; do
    select_target "${target}"
    target_setup
  done
  prepare
}

main "$@"
