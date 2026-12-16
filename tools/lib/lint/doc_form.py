#!/usr/bin/env python3
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks that every Doxygen comment of a C++ source has the form of documentation.md.

documentation.md knows two forms: a block `/*! ... */` above what it documents, and
`/*!< ... */` behind a member on its line. Reported is every other form Doxygen reads, which
the other checks would pass unread, as comment_case.py reads only these two:

- a `///` or a `//!` comment, and Javadoc's block `/**`; not a line of slashes, `////`, nor a
  banner of stars, `/****`, which Doxygen does not read;
- a block `/*!` behind code, which Doxygen gives to what follows, and a `/*!<` on a line of its
  own, which it gives to what stands before;
- a block whose text starts on the line of its `/*!`, or whose end stands behind its text,
  where the block takes more than one line; a one-line block, `/*! \\brief ... */`, is fine;
- a line inside a block that does not start with its `*`;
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
        # Doxygen reads /**, not a banner of stars, /****, nor /**/.
        if body[:1] == '*' and body[1:2] not in ('*', ''):
            form = '/**<' if body[1:2] == '<' else '/**'
            found.append((start, f"Javadoc's block '{form}': write /*! ... */"))
            continue
        if not body.startswith('!'):
            continue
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
        if '\n' not in body:
            continue
        lines = body.split('\n')
        if body.startswith('!<'):
            found.append((start, 'a /*!< comment over more than one line: write a one-line '
                                 'block /*! \\brief ... */ above'))
            continue
        if lines[0][1:].strip():
            found.append((start, 'the text of a block on the line of its /*!: put /*! on a '
                                 'line of its own'))
        if lines[-1].strip() == '*':
            found.append((offset + len(body), "a '*' before the end of a block: put */ alone "
                                              'on its line'))
        elif lines[-1].strip():
            found.append((offset + len(body), 'the end of a block behind its text: put */ on a '
                                              'line of its own'))
        line_offset = offset + len(lines[0]) + 1
        for line in lines[1:-1]:
            if not line.lstrip().startswith('*'):
                found.append((line_offset, "a line of a block without its '*'"))
            line_offset += len(line) + 1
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
