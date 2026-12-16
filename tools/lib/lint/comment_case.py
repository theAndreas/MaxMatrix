#!/usr/bin/env python3
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks that every comment of a C++ source starts with a capital letter, as documentation.md asks.

A comment is read from its first word: a `//` comment, and the `//` lines below it that start
in its column, which are one comment wrapped; a comment behind code; a block `/* ... */`,
and in a Doxygen block also the text after each command that takes a sentence, as \\brief,
\\param and \\return. That word starts with a capital letter, unless it is not a word of
prose:

- a name of the code as it is written, `count_`, `digitalWrite()`, `Bit::Read`, `kMask`, `x2`:
  a word with anything in it but letters and an apostrophe, or with a capital after its first
  letter. So a directive to a tool passes as it is written, `// clang-format off`,
  `// cppcheck-suppress`, and so does a word with a hyphen, `non-zero`;
- a letter alone but `a`, as `x` or `i` name a variable;
- a word in backticks, as a name of the code that reads as a word, `index`, or of a tool,
  `cpplint`, is written;
- a word of C++ that no sentence starts with otherwise, as `true`, `constexpr` or `bool`;
- a block of one name before a comma or a closing parenthesis, as `int /* count */)`, which
  names a parameter that is not used;
- `namespace` or `extern` behind a closing brace, as `}  // namespace demo`, which cpplint asks
  for so.

So a lower-case word of letters alone, `the`, `if`, `don't`, is reported, and --fix makes its
first letter a capital. A string or a character literal is no comment, and neither is the text
of an #error or a #warning.

Usage:
    tools/lib/lint/comment_case.py --fix FILE...
    tools/lib/lint/comment_case.py --check FILE...
"""

import argparse
import bisect
import re
import sys
from pathlib import Path

# The commands of documentation.md that take a sentence, and their kin, with the word each
# names first, as \param names its parameter.
COMMAND = re.compile(
    r'\\(?:(?:param(?:\[[a-z,]+\])?|tparam|retval)[ \t]+\S+|return|pre|post|note|warning'
    r'|stddiff|brief|details)[ \t]+', re.ASCII)
# A word of prose: letters, and an apostrophe between them, as in don't.
PROSE = re.compile(r"[a-z]+(?:'[a-z]+)*", re.ASCII)
# The words of C++ that start a comment as code, never as prose.
KEYWORDS = frozenset((
    'alignas', 'alignof', 'auto', 'bool', 'char', 'const', 'constexpr', 'decltype', 'enum',
    'explicit', 'false', 'inline', 'int', 'mutable', 'noexcept', 'nullptr', 'override', 'signed',
    'sizeof', 'struct', 'true', 'typedef', 'typename', 'unsigned', 'void', 'volatile'))
# What cpplint asks for behind a brace that closes a namespace or a linkage.
CLOSING = re.compile(r'(?:namespace|extern)\b', re.ASCII)
# A name of the code, as a block inside a line names a parameter that is not used.
NAME = re.compile(r'[A-Za-z_][A-Za-z0-9_]*', re.ASCII)
# What follows the name of a parameter: the next one, or the end of the list.
AFTER_PARAMETER = re.compile(r'[ \t]*[,)]', re.ASCII)
# The characters of a number, a separator among them: 0xFF'FF, 1'000, 1.5e3.
NUMBER = re.compile(r"[0-9A-Za-z_.']*$", re.ASCII)
# A preprocessor line whose text is prose, where a quote opens no literal.
PROSE_DIRECTIVE = re.compile(r'[ \t]*#[ \t]*(?:error|warning)\b', re.ASCII)


def comments(text):
    """The comments of a C++ source: (offset of the text, the text, kind, own_line, closing).

    The text is what follows `//` or `/*`; kind is '//' or '/*'; own_line says that only white
    space stands before the comment on its line; closing that a closing brace does.
    """
    i = 0
    length = len(text)
    line_start = 0
    while i < length:
        char = text[i]
        if char == '\n':
            line_start = i + 1
            i += 1
            continue
        if i == line_start and PROSE_DIRECTIVE.match(text, i):
            # Its text may hold a quote that opens nothing; a comment behind it still counts.
            end = text.find('\n', i)
            end = length if end < 0 else end
            slash = text.find('//', i, end)
            i = end if slash < 0 else slash
            continue
        before = text[line_start:i]
        if text.startswith('//', i):
            end = text.find('\n', i)
            end = length if end < 0 else end
            yield (i + 2, text[i + 2:end], '//', not before.strip(), closes(before))
            i = end
        elif text.startswith('/*', i):
            end = text.find('*/', i + 2)
            end = length if end < 0 else end
            yield (i + 2, text[i + 2:end], '/*', not before.strip(), closes(before))
            i = end + 2
        elif char == '"':
            i = string_end(text, i)
        elif char == "'" and not separates(before):
            i = literal_end(text, i, "'")
        else:
            i += 1


def closes(before):
    """Whether the code before a comment ends in a closing brace, or in one and a semicolon."""
    return before.rstrip().rstrip(';').rstrip().endswith('}')


def separates(before):
    """Whether a quote after before separates the digits of a number, as in 0xFF'FF or 1'000:
    the word it ends starts with a digit. Any other quote opens a character, u8'a' as well."""
    word = NUMBER.search(before)[0]
    return word[:1].isdigit()


def string_end(text, start):
    """The offset after the string literal that opens at start, a raw one as well."""
    prefix = re.search(r'(?:u8|[uUL])?R$', text[max(0, start - 3):start])
    if prefix:
        match = re.compile(r'"([^()\\ \t\n]{0,16})\(').match(text, start)
        if match:
            end = text.find(f'){match[1]}"', match.end())
            return len(text) if end < 0 else end + len(match[1]) + 2
    return literal_end(text, start, '"')


def literal_end(text, start, quote):
    """The offset after the literal that opens with quote at start, or of the end of its line,
    where one that is not closed ends, so that the next line is read as a line."""
    i = start + 1
    while i < len(text) and text[i] not in (quote, '\n'):
        i += 2 if text[i] == '\\' else 1
    return i + 1 if i < len(text) and text[i] == quote else i


def first_words(text, kind, closing):
    """The offsets, within text, of each word that has to start with a capital letter."""
    if kind == '//':
        # ///, //! and //!< as Doxygen writes them.
        lead = re.match(r'/*!?<?[ \t]*', text)
        starts = [lead.end()]
    else:
        # Past the white space and the stars that start its lines, also of a line left empty.
        lead = re.match(r'[*!]?<?(?:\s|\*(?!/))*', text)
        starts = [lead.end()]
        starts += [match.end() for match in COMMAND.finditer(text)]
    found = []
    for start in starts:
        word = re.match(r'\S*', text[start:])[0].rstrip(',;:.!?)')
        if closing and CLOSING.match(word):
            continue
        # A letter alone names a variable, x or i, but for the article.
        letter = len(word) == 1 and word != 'a'
        if PROSE.fullmatch(word) and word not in KEYWORDS and not letter:
            found.append(start)
    return found


def lower_starts(text):
    """The offsets in text of every word that has to start with a capital letter."""
    found = []
    previous = None
    newlines = [match.start() for match in re.finditer('\n', text)]
    for offset, body, kind, own_line, closing in comments(text):
        line = bisect.bisect_left(newlines, offset)
        column = offset - (newlines[line - 1] + 1 if line else 0)
        # A // comment on a line of its own goes on with one on the line above that starts in
        # its column, of its own or behind code.
        continued = kind == '//' and own_line and previous == (line - 1, column)
        previous = (line, column) if kind == '//' else None
        # A block of one name before the next parameter or the end of the list names a
        # parameter left unused.
        unused = (kind == '/*' and NAME.fullmatch(body.strip())
                  and AFTER_PARAMETER.match(text, offset + len(body) + 2))
        if continued or unused:
            continue
        found += [offset + start for start in first_words(body, kind, closing)]
    return found


def read_source(file):
    """The text of a source, or None, said on stdout, where it is not UTF-8: its comments are
    not read then, and tools/lint.sh's check of ASCII names the byte (coding-style.md F-10)."""
    # newline='': a line ends where it ends in the file, \r\n stays \r\n.
    try:
        with file.open(encoding='utf-8', newline='') as source:
            return source.read()
    except UnicodeDecodeError as error:
        print(f'{file}: not UTF-8, byte {error.start}, so its comments are not read '
              '(coding-style.md F-10)')
        return None


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--fix', action='store_true', help='capitalize in place')
    mode.add_argument('--check', action='store_true', help='fail where a comment starts low')
    parser.add_argument('files', type=Path, nargs='*', metavar='FILE')
    arguments = parser.parse_args()

    failed = 0
    for file in arguments.files:
        text = read_source(file)
        if text is None:
            failed = 1
            continue
        starts = lower_starts(text)
        if not starts:
            continue
        if arguments.fix:
            chars = list(text)
            for start in starts:
                chars[start] = chars[start].upper()
            with file.open('w', encoding='utf-8', newline='') as target:
                target.write(''.join(chars))
        else:
            for start in starts:
                line = text.count('\n', 0, start) + 1
                word = re.match(r'\S*', text[start:])[0]
                print(f"{file}:{line}: a comment that starts with '{word}' in lower case; "
                      'tools/lint.sh --fix makes it a capital (documentation.md)')
            failed = 1
    return failed


if __name__ == '__main__':
    sys.exit(main())
