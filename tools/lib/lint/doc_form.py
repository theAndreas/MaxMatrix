#!/usr/bin/env python3
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks that each Doxygen comment and block of a C++ source is in documentation.md's form.

documentation.md knows two forms of a Doxygen comment: a block `/*! ... */` above what it
documents, and `/*!< ... */` behind a member on its line. Reported is every other form Doxygen
reads, which the other checks would pass unread, as comment_case.py reads only these two:

- a `///` or a `//!` comment, and Javadoc's block `/**`; not a line of slashes, `////`, nor a
  banner of stars, `/****`, which Doxygen does not read;
- a block `/*!` behind code, which Doxygen gives to what follows, and a `/*!<` on a line of its
  own, which it gives to what stands before;
- a block whose text starts on the line of its `/*!`, or whose end stands behind its text,
  where the block takes more than one line; a one-line block, `/*! \\brief ... */`, is fine;
- a line inside a block that does not start with its `*`;
- the same three in a plain block of more than one line, `/* ... */`, which Doxygen does not
  read: documentation.md writes it as a Doxygen block, but its `!`; a banner of stars keeps
  its own form;
- a `/*!<` comment over more than one line, which documentation.md writes as a one-line block
  above;
- a command written with `@`, `@brief`, where documentation.md writes `\\brief`, but in an
  example, `\\code ... \\endcode`, or a `\\verbatim` text, and the `@` of an address.

The comments are read as comment_case.py reads them, so that a string is no comment.

Usage:
    tools/lib/lint/doc_form.py FILE...
"""

import argparse
import bisect
import re
import sys
from pathlib import Path

from comment_case import comments, read_source

# A command of Doxygen written with @; not the @ of an address, someone@example.com.
AT_COMMAND = re.compile(r'(?<![\w.%+-])@[a-z]+\b', re.ASCII)
# An example or a verbatim text in a block, where Doxygen reads no command.
EXAMPLE = re.compile(r'[\\@](code|verbatim)\b.*?[\\@]end\1\b', re.ASCII | re.DOTALL)


def form_problems(offset, body):
    """The problems of a block of more than one line, a Doxygen one or not: its opening and its
    end each on a line of their own, and a '*' at the start of each line between."""
    opening = '/*!' if body.startswith('!') else '/*'
    lines = body.split('\n')
    found = []
    if lines[0][len(opening) - 2:].strip():
        found.append((offset - 2, f'the text of a block on the line of its {opening}: put '
                                  f'{opening} on a line of its own'))
    if lines[-1].strip() == '*':
        found.append((offset + len(body), "a '*' before the end of a block: put */ alone on its "
                                          'line'))
    elif lines[-1].strip():
        found.append((offset + len(body), 'the end of a block behind its text: put */ on a line '
                                          'of its own'))
    line_offset = offset + len(lines[0]) + 1
    for line in lines[1:-1]:
        if not line.lstrip().startswith('*'):
            found.append((line_offset, "a line of a block without its '*'"))
        line_offset += len(line) + 1
    return found


def doxygen_problems(offset, body, own_line):
    """The problems of a Doxygen block, /*! or /*!<, beyond the form of every block."""
    start = offset - 2
    found = []
    member = body.startswith('!<')
    if member and own_line:
        found.append((start, 'a /*!< comment on a line of its own, which documents what '
                             'stands before it: put it behind the member'))
    if not member and not own_line:
        found.append((start, 'a block /*! behind code, which documents what follows it: '
                             'put it above, or write /*!< for the member before it'))
    prose = EXAMPLE.sub(lambda match: ' ' * len(match[0]), body)
    found += [(offset + match.start(), f"the command '{match[0]}': write it with a "
               'backslash, as \\' + match[0][1:]) for match in AT_COMMAND.finditer(prose)]
    if member and '\n' in body:
        found.append((start, 'a /*!< comment over more than one line: write a one-line '
                             'block /*! \\brief ... */ above'))
    return found


def problems(text):
    """The offset in text and the message of each comment not in the form."""
    found = []
    for offset, body, kind, own_line, _ in comments(text):
        start = offset - 2
        if kind == '//':
            # Doxygen reads /// and //!, not a line of slashes, ////////.
            if body[:1] == '!' or (body[:1] == '/' and body[1:2] != '/'):
                form = '//' + body[:2].rstrip() if body[1:2] == '<' else '//' + body[:1]
                found.append((start, f"a Doxygen comment '{form}': write /*! ... */ above, or "
                                     '/*!< ... */ behind a member'))
            continue
        # Doxygen reads /**, not a banner of stars, /****, nor /**/, which keep their form.
        if body[:1] == '*':
            if body[1:2] not in ('*', ''):
                form = '/**<' if body[1:2] == '<' else '/**'
                found.append((start, f"Javadoc's block '{form}': write /*! ... */"))
            continue
        if body.startswith('!'):
            found += doxygen_problems(offset, body, own_line)
        if '\n' in body and not body.startswith('!<'):
            found += form_problems(offset, body)
    return sorted(found)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('files', type=Path, nargs='*', metavar='FILE')
    arguments = parser.parse_args()

    failed = 0
    for file in arguments.files:
        text = read_source(file)
        if text is None:
            failed = 1
            continue
        newlines = [match.start() for match in re.finditer('\n', text)]
        for offset, message in problems(text):
            line = bisect.bisect_left(newlines, offset) + 1
            print(f'{file}:{line}: {message} (documentation.md)')
            failed = 1
    return failed


if __name__ == '__main__':
    sys.exit(main())
