#!/usr/bin/env python3
# Copyright 2026 Andreas Burnickl
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks each pinned version against the newest release or commit of its repository, a week old.

A pin left alone is drift of its own: the version that was current when somebody last looked.
Dependabot moves what it can read, the actions and uv.lock; this moves what it cannot, a tool
the Dockerfile downloads with its checksum, and a platform or a library platformio.ini names by
its URL. A comment on the line above each marks it and says where its versions come from:

    # pin: release grimoire-rs/grimoire amd64=grimoire-x86_64-unknown-linux-musl.tar.gz ...
    ARG GRIM_VERSION=0.17.1
    ARG GRIM_SHA256_AMD64=e2b5...
    ARG GRIM_SHA256_ARM64=ee96...

    ; pin: commit maxgerhardt/platform-raspberrypi
    platform = https://github.com/maxgerhardt/platform-raspberrypi.git#b106a27...

`release` is the release of the repository on GitHub published last that is neither a draft nor
a pre-release, `commit` the newest commit of its default branch; either at least a week old, as
Dependabot's cooldown has it, since a release that is withdrawn or followed by a quick fix is
usually so within days. A pin is never moved to a lower version than it holds: not back to a fix
of an older line published after the newer one, 6.21.5 after 7.0.0, nor from a pin moved ahead
by hand.

The line below the comment is the pin:
- `ARG <NAME>_VERSION=<version>`, a tool of the Dockerfile, of a release: the version is the
  release's tag without a leading v, and each `ARG <NAME>_SHA256_<ARCH>=` right after it the
  checksum of the release's file that the comment names as `<arch>=<file>`, `{version}` in it
  standing for the version. Every checksum needs its file, and every file its checksum.
- A URL with `.git#<tag or commit>`, as PlatformIO takes a git repository, or with
  `/releases/download/<tag>/`, as it takes a release's archive; the version in the archive's
  name moves with the tag, and the new release has to have the archive.

--fix writes the newest versions in, and a tool's checksums, from the files it downloads; a file
is written only once every pin of every file is answered. The API is GitHub's, at GITHUB_API_URL
where that is set, as in a workflow; with GITHUB_TOKEN set, the requests are made as its own,
which GitHub allows more of.

Usage:
    tools/pins.py [--fix] [FILE...]
"""

import argparse
import datetime
import hashlib
import http.client
import json
import os
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path

COOLDOWN = datetime.timedelta(days=7)
SOURCES = ('release', 'commit')
ANNOTATION = re.compile(r'^\s*[#;]\s*pin:(?P<fields>.*)$')
REPOSITORY = re.compile(r'^[\w.-]+/[\w.-]+$')
VERSION_ARG = re.compile(r'^ARG (?P<name>\w+)_VERSION=(?P<version>\S+)$')
CHECKSUM_ARG = re.compile(r'^ARG (?P<name>\w+)_SHA256_(?P<arch>[A-Z0-9]+)=\S*$')
GIT_REF = re.compile(r'\.git#(?P<ref>[^\s#;]+)')
DOWNLOAD_REF = re.compile(r'/releases/download/(?P<ref>[^/\s]+)/')


class PinError(Exception):
    """A pin that cannot be answered, with what the user is told."""


class Pin:
    """A pinned line, its source and repository, and for a tool the lines of its checksums."""

    def __init__(self, path, index, source, repository, files, pattern, checksums):
        self.path = path
        self.index = index
        self.source = source
        self.repository = repository
        self.files = files
        self.pattern = pattern
        self.checksums = checksums

    def where(self):
        return f'{self.path}:{self.index + 1}'


def parse_annotation(where, text):
    """The source, the repository and the files of a comment `pin:`."""
    fields = text.split()
    if len(fields) < 2 or fields[0] not in SOURCES or not REPOSITORY.match(fields[1]):
        raise PinError(f'{where}: a pin comment is `pin: release|commit <owner>/<repository> '
                       '[<arch>=<file>...]`')
    files = {}
    for field in fields[2:]:
        arch, separator, name = field.partition('=')
        if not separator or not arch or not name:
            raise PinError(f'{where}: `{field}` is no <arch>=<file>')
        files[arch.lower()] = name
    return fields[0], fields[1], files


def content(line):
    """The line without its end."""
    return line.rstrip('\r\n')


def read_pin(path, lines, index):
    """The pin whose comment is lines[index], and the index of its last line."""
    where = f'{path}:{index + 1}'
    source, repository, files = parse_annotation(where, ANNOTATION.match(lines[index])['fields'])
    if index + 1 == len(lines):
        raise PinError(f'{where}: a pin comment with no line below it')
    pinned = index + 1
    line = content(lines[pinned])
    version = VERSION_ARG.match(line)
    if version:
        if source != 'release':
            raise PinError(f'{where}: a tool of the Dockerfile is pinned to a release')
        checksums = {}
        last = pinned
        while last + 1 < len(lines):
            checksum = CHECKSUM_ARG.match(content(lines[last + 1]))
            if not checksum or checksum['name'] != version['name']:
                break
            last += 1
            checksums[checksum['arch'].lower()] = last
        if set(checksums) != set(files):
            raise PinError(f'{where}: the files ({", ".join(sorted(files)) or "none"}) and the '
                           f'checksums below ({", ".join(sorted(checksums)) or "none"}) name '
                           'other architectures')
        return Pin(path, pinned, source, repository, files, VERSION_ARG, checksums), last
    if files:
        raise PinError(f'{where}: only a tool of the Dockerfile names files, for its checksums')
    matches = [pattern for pattern in (GIT_REF, DOWNLOAD_REF) if len(pattern.findall(line)) == 1]
    if len(matches) != 1:
        raise PinError(f'{where}: the line below is no `ARG <NAME>_VERSION=`, nor a URL with '
                       'one `.git#<ref>` or `/releases/download/<tag>/`')
    if matches[0] is DOWNLOAD_REF and source != 'release':
        raise PinError(f'{where}: a release\'s download is pinned to a release')
    return Pin(path, pinned, source, repository, files, matches[0], {}), pinned


def read_pins(path, lines):
    """Every pin of a file, in its order."""
    pins = []
    index = 0
    while index < len(lines):
        if ANNOTATION.match(content(lines[index])):
            pin, index = read_pin(path, lines, index)
            pins.append(pin)
        index += 1
    return pins


def current(pin, lines):
    """What the pin holds now: the version of a tool, else the tag or the commit of its URL."""
    match = pin.pattern.search(content(lines[pin.index]))
    return match['version'] if pin.pattern is VERSION_ARG else match['ref']


def api(path, missing=(404,)):
    """The JSON GitHub answers for a path of its API, or None where it answers one of missing."""
    base = os.environ.get('GITHUB_API_URL') or 'https://api.github.com'
    request = urllib.request.Request(base.rstrip('/') + path,
                                     headers={'Accept': 'application/vnd.github+json'})
    token = os.environ.get('GITHUB_TOKEN')
    if token:
        request.add_header('Authorization', f'Bearer {token}')
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            return json.load(response)
    except urllib.error.HTTPError as error:
        if error.code in missing:
            return None
        raise PinError(f'GitHub answered {path} with {error.code} {error.reason}') from None
    except urllib.error.URLError as error:
        raise PinError(f'GitHub did not answer {path}: {error.reason}') from None
    except (ValueError, http.client.HTTPException) as error:
        raise PinError(f'GitHub answered {path} with no JSON: {error}') from None


def moment(text):
    """A time of the API, which ends in Z."""
    return datetime.datetime.fromisoformat(text.replace('Z', '+00:00'))


def without_v(tag):
    """A tag as a tool's version is written: v1.2.3 as 1.2.3."""
    return tag[1:] if tag[:1] == 'v' and tag[1:2].isdigit() else tag


def version_key(tag):
    """What tells whether a tag is a lower version than another: the tag's longest run of numbers
    joined by dots, 3.1.0 of esp32-3.1.0, and then what follows it. A suffix with letters is a
    pre-release, below the version without one, 2.0.0-rc1 below 2.0.0; one of numbers alone a
    later build of it, above, 55.03.312-1 above 55.03.312, as a date's 2024-06-01 above 2024-01-15.
    Only a guard against moving back: which release is the newest, the date of each says, as a
    stray tag such as 2024.07.00 among 55.03.311 and 61.04.00 would outrank them all here."""
    runs = list(re.finditer(r'\d+(?:\.\d+)*', tag))
    if not runs:
        return ((), 1, ())
    run = max(runs, key=lambda match: match.group(0).count('.'))
    numbers = tuple(int(number) for number in run.group(0).split('.'))
    suffix = tag[run.end():]
    if not suffix:
        return (numbers, 1, ())
    if re.search(r'[A-Za-z]', suffix):
        return (numbers, 0, ())
    return (numbers, 2, tuple(int(number) for number in re.findall(r'\d+', suffix)))


def newest_release(repository, cutoff):
    """The release published last before the cutoff that is neither a draft nor a pre-release."""
    releases = [release for release in api(f'/repos/{repository}/releases?per_page=100') or []
                if not release['draft'] and not release['prerelease']
                and release.get('published_at') and moment(release['published_at']) <= cutoff]
    if not releases:
        raise PinError(f'{repository} has no release a week old')
    return max(releases, key=lambda release: moment(release['published_at']))


def checksum(release, name):
    """The SHA-256 of the release's file of that name, downloaded."""
    assets = [asset for asset in release['assets'] if asset['name'] == name]
    if not assets:
        raise PinError(f'{release["tag_name"]} has no file {name}')
    digest = hashlib.sha256()
    try:
        with urllib.request.urlopen(assets[0]['browser_download_url'], timeout=300) as response:
            for block in iter(lambda: response.read(1 << 20), b''):
                digest.update(block)
    except (urllib.error.URLError, http.client.HTTPException) as error:
        raise PinError(f'{name} of {release["tag_name"]} did not download: {error}') from None
    return digest.hexdigest()


def answer_release(pin, held, cutoff):
    """The tag a release pin should hold, and the release, or None where it holds the right one."""
    tool = pin.pattern is VERSION_ARG
    newest = newest_release(pin.repository, cutoff)
    newest_ref = without_v(newest['tag_name']) if tool else newest['tag_name']
    # Equal, above it as moved ahead by hand, or of a newer line than a fix published after it.
    if version_key(held) >= version_key(newest['tag_name']):
        return None
    return newest_ref, newest


def answer_commit(pin, held, cutoff):
    """The commit a commit pin should hold, or None where it holds the right one."""
    until = cutoff.strftime('%Y-%m-%dT%H:%M:%SZ')
    commits = api(f'/repos/{pin.repository}/commits?per_page=1&until={until}')
    if not commits:
        raise PinError(f'{pin.repository} has no commit a week old')
    newest = commits[0]
    if newest['sha'].startswith(held):
        return None
    # 422, not 404, is GitHub's answer for a commit it does not know, as one a rewritten history
    # dropped: the pin moves.
    commit = api(f'/repos/{pin.repository}/commits/{held}', missing=(404, 422))
    if commit and moment(commit['commit']['committer']['date']) > \
            moment(newest['commit']['committer']['date']):
        return None
    return newest['sha']


def replaced(line, pattern, group, value):
    """The line with the one match of the pattern's group replaced, its end kept."""
    body = content(line)
    match = pattern.search(body)
    return body[:match.start(group)] + value + body[match.end(group):] + line[len(body):]


def moved_download(pin, line, held, newest, release):
    """The line with the URL of a release's download moved to the newest tag: the tag in its path,
    and the version in its file's name as well, with or without its v, as `lib-v7.0.0.zip` or
    `esp32-3.1.0.zip` name it; and the file has to be one of the release's."""
    body = content(line)
    # The file's name alone, after the tag: the owner or the repository may hold the same digits.
    url = re.search(r'/releases/download/(?P<tag>[^/\s]+)/(?P<name>\S+)', body)
    names = {held: newest, without_v(held): without_v(newest)}
    # One pass, the longer name first, so that 7.0.0 of v7.0.0 is not replaced twice.
    pattern = '|'.join(re.escape(name) for name in sorted(names, key=len, reverse=True))
    name = re.sub(pattern, lambda match: names[match.group(0)], url['name'])
    if name not in [asset['name'] for asset in release['assets']]:
        raise PinError(f'{pin.where()}: {release["tag_name"]} has no file {name}')
    moved = f'/releases/download/{newest}/{name}'
    return body[:url.start()] + moved + body[url.end():] + line[len(body):]


def move(pin, lines, cutoff, fix):
    """Answers a pin: prints whether it is behind, and with fix changes its lines. True if behind."""
    held = current(pin, lines)
    release = None
    if pin.source == 'release':
        answer = answer_release(pin, held, cutoff)
        if answer:
            newest, release = answer
    else:
        answer = newest = answer_commit(pin, held, cutoff)
    if not answer:
        print(f'{pin.where()}: {pin.repository} {held}, as pinned')
        return False
    if pin.pattern is DOWNLOAD_REF:
        line = moved_download(pin, lines[pin.index], held, newest, release)
    else:
        group = 'version' if pin.pattern is VERSION_ARG else 'ref'
        line = replaced(lines[pin.index], pin.pattern, group, newest)
    print(f'{pin.where()}: {pin.repository} {held} -> {newest}')
    if fix:
        lines[pin.index] = line
        for arch, index in pin.checksums.items():
            name = pin.files[arch].replace('{version}', newest)
            value = checksum(release, name)
            lines[index] = replaced(lines[index], re.compile(r'=(?P<value>\S*)'), 'value', value)
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('files', type=Path, nargs='*', help='the files whose pins are checked')
    parser.add_argument('--fix', action='store_true',
                        help='write the newest versions in, and a tool\'s checksums')
    arguments = parser.parse_args()
    if not arguments.files:
        print('pins.py: no file given, nothing to check.')
        return 0

    try:
        # As bytes, so that a line keeps its end, \r\n as well, which text mode would make \n.
        texts = {path: path.read_bytes().decode('utf-8').splitlines(keepends=True)
                 for path in arguments.files}
        pins = [pin for path, lines in texts.items() for pin in read_pins(path, lines)]
        cutoff = datetime.datetime.now(datetime.timezone.utc) - COOLDOWN
        behind = [pin for pin in pins if move(pin, texts[pin.path], cutoff, arguments.fix)]
    except (OSError, UnicodeDecodeError, PinError) as error:
        print(f'pins.py: {error}', file=sys.stderr)
        return 1

    if not behind:
        print(f'pins.py: {len(pins)} pins, each at the newest a week old.')
        return 0
    if not arguments.fix:
        print(f'pins.py: {len(behind)} of {len(pins)} pins behind; --fix moves them.',
              file=sys.stderr)
        return 1
    for path in {pin.path for pin in behind}:
        path.write_bytes(''.join(texts[path]).encode('utf-8'))
    print(f'pins.py: {len(behind)} of {len(pins)} pins moved.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
