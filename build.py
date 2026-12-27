#!/usr/bin/env python3
"""Build the game HMM2PL.exe and the scenario editor EDT2PL.exe, in Russian.

    python3 build.py [--ru] [--target game|editor|all] [-j N] [-v]

`--target` selects the program (default: the game); `all` builds both, each
as build/ru/<program>.exe.

The source files hold the Russian text as UTF-8, and the programs store it as
Windows-1251. The build compiles copies under build/ru/localized/ in which
every such letter is the escape of its Windows-1251 byte.
"""
import argparse
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parent


def escaped(text):
    """`text` with each Russian letter as a three-digit octal byte escape."""
    return ''.join(letter if letter.isascii() else '\\%03o' % letter.encode('cp1251')[0]
                   for letter in text)


def prepare():
    for directory in ('src', 'include'):
        for source in sorted((ROOT / directory).rglob('*')):
            if source.suffix not in ('.cpp', '.h'):
                continue
            output = ROOT / 'build/ru/localized' / source.relative_to(ROOT)
            output.parent.mkdir(parents=True, exist_ok=True)
            value = escaped(source.read_text(encoding='utf-8'))
            # Keep unchanged headers stable for incremental builds.
            if not output.exists() or output.read_text(encoding='utf-8') != value:
                output.write_text(value, encoding='utf-8')


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--ru', action='store_true', help='Russian, the only language here')
    parser.add_argument('--target', choices=('game', 'editor', 'all'), default='game',
                        help='the program to build (default: %(default)s)')
    parser.add_argument('--prepare', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('-j', type=int, help='parallel Ninja jobs')
    parser.add_argument('-v', action='store_true')
    args = parser.parse_args(argv)
    if args.j is not None and args.j < 0:
        parser.error('-j must be nonnegative')
    if args.prepare:
        prepare()
        return 0
    command = ['ninja']
    if args.j is not None:
        command += ['-j', str(args.j)]
    if args.v:
        command.append('-v')
    command.append(args.target)
    return subprocess.run(command, cwd=ROOT).returncode


if __name__ == '__main__':
    raise SystemExit(main())
