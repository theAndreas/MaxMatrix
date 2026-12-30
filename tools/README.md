# tools/

The scripts behind the targets of the `Makefile`, which a developer and CI alike call them
through.

## What lies where

| File | What it is |
|---|---|
| `setup.sh` | `make setup`: the submodules a clone left empty, the skills, agents, rules and hooks of `grimoire.lock` where grim is, what each target needs, as its pinned Arduino core, and what `prepare()` of `project.sh` builds |
| `lint.sh` | `make lint` and `make fmt`: clang-format, cpplint, the Doxygen indent, shellcheck, actionlint, ruff, and that every source is ASCII |
| `compile_examples.sh` | `make examples`: every example for each target and variant; the table of flash and RAM |
| `documented_sizes.py` | `make sizes`: the README's table against the last `make examples` |
| `self_check.sh` | `make self-check`: examples/SelfCheck in simavr, on each target simavr runs |
| `fuzz.sh` | `make fuzz`: every fuzzer of `test/fuzz/` side by side, `FUZZ_SECONDS` each, from the corpus of the last run |
| `stack.sh` | `make stack`: the deepest stack of each program on each AVR target CMake builds, by `lib/stack/avr_stack.py` |
| `stack.toml` | The project's, where it has one: what a call through a pointer never reaches, each rule with its reason, for `avr_stack.py` |
| `stack_cuts.txt` | The project's, beside its `stack.toml`: the calls through a pointer each rule cuts, in which programs, as `make stack FIX=1` wrote them |
| `coverage.sh` | `make coverage`: the tests with --coverage, failing on a line, branch or condition of `src/` that no test reaches |
| `tidy.sh` | `make tidy`: clang-tidy, and each target's compilation database |
| `cppcheck.sh` | `make cppcheck` |
| `self_contained_headers.py` | `make headers`: every header compiled on its own |
| `docs.sh` | `make docs`: Doxygen, failing on a gap |
| `arduino_lint.sh` | `make arduino-lint` |
| `changelog.py` | `make changelog`: the entries of `changelog.d/`, a file for each change, gathered into `CHANGELOG.md` for a release, and the version written into `library.properties`, `library.json` and `project()` of `CMakeLists.txt`, which `release.yml` compares with the tag, and into the headers `tools/project.mk` adds to `VERSION_HEADERS`; `make lint` checks that each is an entry |
| `pins.py` | `make pins`: each pin of `PIN_FILES` that a comment `pin:` marks, a tool of the Dockerfile with its checksums or a URL of `platformio.ini`, against the newest release or commit of its repository that is a week old; `FIX=1` moves them, as the workflow Pins does every week |
| `common.sh` | What the shell scripts share: the paths, the defaults of `project.sh`, the targets, `select_target()`, the `target_` functions each build system answers, and `download`, which tries a download three times. A script of the project's own sources it as well |
| `project.sh` | The project's: the targets, each with its board and core, the variants and the hooks |
| `project.mk` | The project's: its own targets of the `Makefile` |
| `lib/` | What the scripts above call, a target of none; below |

`project.sh`, `project.mk`, `stack.toml` and `stack_cuts.txt` are the project's own: the template
wrote the first two once, and `copier update` leaves them alone. Everything else here, `lib/`
too, comes from the template and is brought up to date with `copier update`; a change of the
project's own goes into `project.sh`, `project.mk` or a script of its own beside them, never
into `lib/`.

### lib/

What the scripts above call, in a folder for what it serves: `build_systems/` the build
systems, for every script that builds a target (not `build/`, which `.gitignore` leaves out
wherever it lies), `lint/` for `lint.sh`, `tidy/` for `tidy.sh` and `stack/` for `stack.sh`. A
script of the project's own calls the scripts above or sources `common.sh`, not these, whose
paths may change with the template.

| File | What it is |
|---|---|
| `build_systems/arduino_cli.sh`, `build_systems/cmake.sh`, `build_systems/platformio.sh` | The build systems of those names: the functions `common.sh` sources and its `target_` functions call, for every script that builds a target |
| `build_systems/clang_database.py` | The compilation database of a target's build, rewritten for clang-tidy: the target, the version of GCC and its include folders, and none of the flags clang does not know |
| `build_systems/sketch_database.py` | The database of one example of a library built by PlatformIO, written for each source of the library and its examples, before `clang_database.py` |
| `lint/doc_indent.py` | For `lint.sh`: the Doxygen blocks indented and wrapped to the `ColumnLimit`, after clang-format |
| `lint/comment_case.py` | For `lint.sh`: each comment of a C++ source starts with a capital letter, unless with a name of the code |
| `lint/doc_form.py` | For `lint.sh`: each Doxygen comment is a block `/*! ... */` or `/*!< ... */` as `docs/documentation.md` writes it, not `///`, `//!` or `/**`, and a block of more than one line, Doxygen's or not, has its opening and its end on lines of their own and a `*` at the start of each line between; a comment on the implementation of three `//` lines or more is such a block |
| `lint/cpplint_house.py` | For `lint.sh`: cpplint, with the NOLINT of a check of our own, `house-*` |
| `tidy/tidy_module.sh` | For `tidy.sh`: builds the clang-tidy module in `tidy/tidy_module/`, the checks of our own |
| `tidy/tidy_cache.py` | For `tidy.sh`: clang-tidy is called through it, and it skips a file that passed before on the same input |
| `stack/avr_stack.py` | For `stack.sh`: the deepest stack of one AVR program, from avr-gcc's call graphs and its disassembly, against the RAM it leaves; a call through a pointer reaches every function whose address the program takes, but what a rule of `stack.toml` excludes |
| `stack/stack_cuts.py` | For `stack.sh`, after every program passed: what each rule of `stack.toml` cut against `stack_cuts.txt`, which `FIX=1` writes |

## Shell or Python

- **Shell drives the tools:** a script that calls arduino-cli, cmake, clang-tidy or simavr,
  passes their flags on and reports their status. Bash, with `set -euo pipefail`; it sources
  `common.sh`.
- **Python reads and writes data:** a compilation database, a table, the text of a source. The
  standard library only, so that it runs without `uv sync`.

shellcheck reads every `.sh` here, with the checks `.shellcheckrc` turns on: the output of a
command goes into a variable before it is used, as `mapfile < <(...)` never sees the command
fail; a list of files comes from `list_files` in `common.sh`. ruff reads every `.py`.
