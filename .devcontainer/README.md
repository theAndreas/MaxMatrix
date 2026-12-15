# MaxMatrix development containers

VS Code offers three configurations when running **Dev Containers: Reopen in Container**:

- **MaxMatrix (Linux)** for native Linux and remote environments. It mounts the host's SSH agent.
- **MaxMatrix (WSL2)** when VS Code runs in WSL2. It relies on VS Code's own SSH-agent forwarding and
  mounts nothing.
- **MaxMatrix (macOS)** with Docker Desktop or OrbStack. It mounts nothing either, see
  [macOS](#macos).

Open the repository from a checkout on the host, in WSL2 the Linux side of it: a folder inside
another container is lost with that container.

## What the container carries

| Tool | What for |
|---|---|
| `arduino-cli` with the core of `tools/project.sh` | the library and its examples with the real toolchain, pinned as in CI |
| `simavr` | `examples/SelfCheck` as the board runs it: `tools/self_check.sh` |
| `g++`, `gdb` (from the base image) | the tests on the host, and what `tools/project.sh` prepares |
| `cmake`, `ninja`, GoogleTest | the tests on the host: `cmake --workflow --preset default` |
| `uv` | the Python tools that `uv.lock` pins, in `.venv-devcontainer`: clang-format, clang-tidy, cpplint, gcovr, shellcheck, actionlint, ruff, copier |
| `clang` | the tests a second time, by another compiler: `make clang`, and as C++20 by both: `make cxx20` |
| `clangd` | IntelliSense, see below |
| LLVM's headers, in `/opt/llvm-23/include` | the checks of our own, `house-*`, a module that `tools/lib/tidy/tidy_module.sh` builds and `tools/tidy.sh` loads |
| `jq` | the compilation database of `tools/tidy.sh` |
| `cppcheck` | a second analyser beside clang-tidy: `tools/cppcheck.sh` |
| `arduino-lint` | the rules of the Arduino Library Manager |
| what `apt-packages.txt` lists | the project's own, as a simulator's libraries |

Features of your own, such as `gh`, go into the user settings of VS Code rather than into the
project: `dev.containers.defaultFeatures` adds them to every dev container, for example

```json
"dev.containers.defaultFeatures": {
    "ghcr.io/devcontainers/features/github-cli:1": {}
}
```

`apt-packages.txt` is the project's: the Dockerfile installs what it lists, last, so that a
change to it rebuilds that layer alone, and a workflow of the project's installs the same with
the action `apt-install` and `file: .devcontainer/apt-packages.txt`, as the jobs of `ci.yml` and
`static-analysis.yml` that build with CMake do. `copier update` leaves it alone.

The `postCreateCommand` runs `tools/setup.sh`, which checks out the submodules a clone left
empty, installs the core and builds what
`tools/project.sh` prepares, configures CMake and writes the compilation databases, so that a new container can build, check and complete code at once.

**Built in CI by hand.** No workflow that runs on a pull request builds the image: CI installs
what a job needs on the runner. `.github/workflows/devcontainer.yml` builds and starts the Linux
variant as VS Code does, the Dockerfile, the shared feature and its `postCreateCommand`; inside,
it builds the checks of our own against the image's LLVM headers and runs `make lint`. Start it
after a change to `.devcontainer/`, `pyproject.toml` or `uv.lock`, or a `copier update` that
brings one: `gh workflow run devcontainer.yml`, or from the Actions tab, where another variant
can be named.

**Flashing is not covered.** The container builds; getting a USB serial adapter into it is another
matter, and under WSL2 it needs `usbipd-win` on the Windows side first. Build here, flash from the
host.

## IntelliSense: clangd

clangd does completion, navigation and the findings of clang-tidy, with the repository's
`.clang-tidy`, so the editor shows what CI would. cpptools stays installed for debugging, with its
IntelliSense off, so that the two do not answer twice.

clangd reads the compilation database that `.clangd` names for a path, as no single one covers
everything:

- `src/` and `test/` from CMake, against the mock of the core, in `build/host/`.
- `examples/` and a firmware's `platform/` from `tools/tidy.sh --database-only`, in
  `build/tidy/clangd/`, with the flags the first target is compiled with: only that one has them,
  an `.ino` as C++ with `Arduino.h` included first.

Both are written when the container is created. After adding a file, run `cmake --preset default`
or `tools/tidy.sh --database-only` again. clangd inserts no includes: a sketch includes
`<MaxMatrix.h>` first, which an include put in by the editor would not know.

clangd does not load the module of the checks of our own, `house-*`: those findings come from
`make tidy` alone. The module's own sources in `tools/lib/tidy/tidy_module/` are read against LLVM's
headers, without the checks of `.clang-tidy`, which are the library's rules and not LLVM's.

uv makes the Python tools' environment in `.venv-devcontainer`, which `UV_PROJECT_ENVIRONMENT` in
`shared/devcontainer-feature.json` names, not in `.venv`: the workspace is the host's folder, and a
`.venv` that uv made on the host names the host's paths in its scripts. uv takes such an
environment as current, and the tools fail to start (`Failed to spawn: clang-tidy`). A `.venv` in
the workspace is the host's, which the container leaves alone.

clangd comes from PyPI at 22.1.1, the newest there, one behind the clang-tidy 23 of CI, which stays
the measure. The package wraps the binary in a Python script whose interpreter would lie in root's
home; `/usr/local/bin/clangd` links to the binary itself.

## Volumes

The Arduino core and its toolchain, and the checkers uv fetches, are not part of the image. They live
in the named volumes `max_matrix-arduino15` and `max_matrix-uv-cache`, so that a rebuild does not download them
again. What ccache compiled for the host builds lives in `max_matrix-ccache` at `/home/vscode/.cache/ccache`, so
that the first build after a rebuild takes it from there rather than compiling everything again.
The shell history lives in `max_matrix-history` at `/home/vscode/.commandhistory`, written after every
command (`HISTFILE` and `PROMPT_COMMAND` in `shared/devcontainer-feature.json`); remove the volume to
forget it.

The `Dockerfile` creates each path as the remote user first: an empty named volume takes its
ownership from the path it covers, and one that does not exist in the image gives a volume owned by
root that nothing can write into.

## SSH agent on Linux

The Linux variant mounts the host's `SSH_AUTH_SOCK` at the fixed path `/tmp/ssh-agent`, as the host
socket carries a random name. An `initializeCommand` checks that the agent runs first, so that a
missing one is reported as such rather than as a docker error about an empty `source=`:

```sh
ssh-add -l
```

## macOS

The Linux variant cannot start on a Mac: there is no `/tmp/.X11-unix` to mount, and the agent's
socket in `SSH_AUTH_SOCK` belongs to launchd, which Docker Desktop and OrbStack cannot bind into a
container. The macOS variant mounts neither and takes the agent from VS Code, which forwards the
host's. For git over SSH, that agent has to hold the key: macOS's `ssh` can take a key from the
keychain without adding it to the agent, so check with `ssh-add -l` on the host, and add it with
`ssh-add --apple-use-keychain` if the list is empty. A checkout over HTTPS needs no agent: VS Code
forwards the host's credentials until `gh auth login` has run in the container.

The image is built for the Mac's own architecture, arm64 on Apple silicon, with the checksums the
`Dockerfile` pins for it. A window needs an X server, which macOS lacks; a page served from the
container works, as VS Code forwards its port.

GitHub's SSH host key is written into `/etc/ssh/ssh_known_hosts` by the `Dockerfile`, as published
by GitHub, so the first SSH operation does not fail with `Host key verification failed`.

## Pinned tools

`arduino-cli`, `arduino-lint`, `uv` and `grim` are pinned release downloads, each verified against
its published SHA-256 in the `Dockerfile`; `clangd` is pinned on PyPI. The comment `pin:` above
each download's version is for `tools/pins.py`: the template's workflow Pins moves the version and
its checksums every week, and `copier update` brings them, so a project leaves them to it.

LLVM's headers are not pinned closer than their major version, `ARG LLVM_MAJOR`: `llvm_headers.sh`
takes them from apt.llvm.org, which keeps only the newest build of a release branch, and checks the
archive's signature against the fingerprint in the script. Within a major version LLVM keeps its
ABI. When `uv.lock` moves clang-tidy to the next major version, `make tidy` says so, and
`LLVM_MAJOR` follows it, as does the path in `.clangd`.

## Shared configuration

Extensions, settings, volumes and the `postCreateCommand` live in the
local feature in `shared/`, which every configuration references with
`"features": { "./../shared": {} }`. A variant can add extensions of its own on top. Feature metadata is baked into the image, so a change to
`shared/devcontainer-feature.json` needs **Dev Containers: Rebuild Container**.

## Site-specific variants

Another directory beside `linux/`, `wsl2/` and `macos/` shows up as another entry in the same picker: the
place for what must not be committed, such as an internal base image through the `BASE_IMAGE`
build argument. `/.devcontainer/vector/` is listed in `.gitignore` for that.

Behind a TLS-intercepting proxy the public base image cannot build, as it does not trust the proxy's
certificate and the first download fails with `curl` exit code 60. A base image that carries the
proxy's CA, set through `BASE_IMAGE`, fixes that, if it also sets
`ENV NODE_EXTRA_CA_CERTS=/etc/ssl/certs/ca-certificates.crt`: Node does not read the system's CAs,
and without it a feature that installs with npm, as Claude Code's official one, fails with
`SELF_SIGNED_CERT_IN_CHAIN`.
