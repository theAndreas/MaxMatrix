#!/usr/bin/env python3
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs clang-tidy on one file, unless it passed before on exactly the same input.

tools/tidy.sh hands it to run-clang-tidy.py as the clang-tidy to call, with the arguments
clang-tidy takes, the file last. A pass leaves a stamp named by the hash of everything that
decides the result, and the same hash later is a pass again without clang-tidy:

- the file as the compiler sees it: preprocessed by the command of its entry in the database,
  with its comments, as a NOLINT is one, and with every header it reads;
- the bytes of the file and of every header it reads, as written: preprocessing drops a
  directive, as a #define, and a comment on its line, which a check of macros or of includes
  reads, and its NOLINT; and the macros defined, which -dD keeps, as one a __has_include
  switches by a file that is not read;
- that command, and the arguments clang-tidy gets: the header filter, the module of our own
  checks;
- the bytes of that module, the version of clang-tidy and the configuration it reads for the
  file, as --dump-config prints it, so that a change of .clang-tidy anywhere above the file
  counts.

The project's folder is replaced by a placeholder before hashing, so that a clone or a worktree
elsewhere hits what another one passed; every path the header filter reads is relative to it.
Only a pass is kept: a finding is found again on every run, and printed. A file without an
entry, or one the compiler cannot preprocess, is checked as without the cache. A database that
clang_database.py rewrote for clang names GCC's cross compiler, which refuses the flags it got
for clang: its files are preprocessed by clang, as clang-tidy reads them. A pass skipped touches
its stamp, so that the stamps a run did not touch, which CI drops before it keeps the cache, are
those no file reaches any more.

The stamps are empty files in $XDG_CACHE_HOME/embedded-cpp-template/tidy, ~/.cache by default,
outside of build/, so that `make clean` keeps them; removing the folder empties the cache.

Usage:
    run-clang-tidy.py -clang-tidy-binary tools/lib/tidy/tidy_cache.py ...
"""

import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]

# A flag that clang_database.py gives, and GCC refuses: the database is one for clang.
CLANG_ONLY_FLAG = '-fgnuc-version='

# What -E must not get from a compile command: the output and the dependency files, which -E
# would write into the project instead of the object's folder.
DROPPED_FLAGS = {'-c', '-MD', '-MMD', '-MP'}
DROPPED_WITH_VALUE = {'-o', '-MF', '-MT', '-MQ'}


def cache_folder():
    base = os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache'
    return Path(base) / 'embedded-cpp-template' / 'tidy'


def relative(text):
    """The project's folder as a placeholder, in a str or in bytes."""
    if isinstance(text, bytes):
        return text.replace(str(ROOT).encode(), b'<root>')
    return text.replace(str(ROOT), '<root>')


def source_of(arguments):
    """The file to check: run-clang-tidy.py names it last, and asks without one for the checks."""
    if arguments and not arguments[-1].startswith('-'):
        return arguments[-1]
    return None


def option_values(arguments, name):
    prefix = f'{name}='
    return [argument[len(prefix):] for argument in arguments if argument.startswith(prefix)]


def entry_of(database_folder, source):
    """The source's entry in the compilation database, by its whole path."""
    wanted = os.path.normpath(os.path.abspath(source))
    database = json.loads((Path(database_folder) / 'compile_commands.json').read_text())
    for entry in database:
        if os.path.normpath(os.path.join(entry['directory'], entry['file'])) == wanted:
            return entry
    return None


def preprocess_command(entry, dependencies):
    """The entry's command, preprocessing alone, which writes the files it reads to dependencies."""
    arguments = entry['arguments'] if 'arguments' in entry else shlex.split(entry['command'])
    command = []
    skip = False
    for argument in arguments:
        if skip:
            skip = False
        elif argument in DROPPED_WITH_VALUE:
            skip = True
        elif argument not in DROPPED_FLAGS:
            command.append(argument)
    if any(argument.startswith(CLANG_ONLY_FLAG) for argument in command):
        command[0] = 'clang++' if command[0].endswith('++') else 'clang'
    return command + ['-E', '-C', '-dD', '-MD', '-MF', str(dependencies)]


def files_read(dependencies):
    """The files of a rule of make, as -MD writes it: after the target's colon, split at blanks
    that no backslash escapes, a line continued by one; a blank and a # escaped by a backslash,
    a $ doubled."""
    text = dependencies.read_text().replace('\\\n', ' ')
    _, _, files = text.partition(': ')
    names = [name for name in re.split(r'(?<!\\)\s+', files) if name]
    return [name.replace('\\ ', ' ').replace('\\#', '#').replace('$$', '$') for name in names]


def output_of(command, cwd=None):
    """What the command prints, or None where it fails or is not there, as clang may not be."""
    try:
        result = subprocess.run(command, cwd=cwd, capture_output=True, check=False)
    except OSError:
        return None
    return result.stdout if result.returncode == 0 else None


def key_of(clang_tidy, arguments, source):
    """The hash of all that decides clang-tidy's result for the source, or None where something
    of it cannot be had."""
    databases = option_values(arguments, '-p')
    if len(databases) != 1:
        return None
    entry = entry_of(databases[0], source)
    if entry is None:
        return None
    with tempfile.TemporaryDirectory() as temporary:
        dependencies = Path(temporary) / 'dependencies'
        command = preprocess_command(entry, dependencies)
        preprocessed = output_of(command, cwd=entry['directory'])
        read = files_read(dependencies) if preprocessed is not None else []
    configuration = output_of([clang_tidy, '--dump-config']
                              + [f'--config-file={path}'
                                 for path in option_values(arguments, '--config-file')]
                              + [source])
    version = output_of([clang_tidy, '--version'])
    if preprocessed is None or configuration is None or version is None:
        return None
    # The command without the temporary folder, which differs from one call to the next.
    command = command[:-1]
    parts = [relative('\0'.join(arguments)).encode(), relative('\0'.join(command)).encode(),
             relative(preprocessed), configuration, version]
    for name in read:
        path = Path(entry['directory']) / name
        parts += [relative(str(path.resolve())).encode(), path.read_bytes()]
    parts += [Path(module).read_bytes() for module in option_values(arguments, '-load')]
    digest = hashlib.sha256()
    for part in parts:
        digest.update(len(part).to_bytes(8, 'little'))
        digest.update(part)
    return digest.hexdigest()


def main():
    clang_tidy = shutil.which('clang-tidy')
    if clang_tidy is None:
        raise SystemExit('tidy_cache.py: no clang-tidy on the PATH')
    arguments = sys.argv[1:]
    source = source_of(arguments)
    if source is None:
        os.execv(clang_tidy, [clang_tidy] + arguments)
    key = key_of(clang_tidy, arguments, source)
    stamp = cache_folder() / key[:2] / key[2:] if key else None
    if stamp is not None and stamp.exists():
        stamp.touch()
        return 0
    result = subprocess.run([clang_tidy] + arguments, capture_output=True, check=False)
    sys.stdout.buffer.write(result.stdout)
    sys.stderr.buffer.write(result.stderr)
    # A pass is a clean one: a warning that does not fail the run is printed again next time.
    if stamp is not None and result.returncode == 0 and not result.stdout.strip():
        stamp.parent.mkdir(parents=True, exist_ok=True)
        stamp.touch()
    return result.returncode


if __name__ == '__main__':
    sys.exit(main())
