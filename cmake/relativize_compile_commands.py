#!/usr/bin/env python3
"""Rewrite a CMake-generated compile_commands.json so all project paths are
relative, making the compile database portable.

Problem: CMake always writes absolute paths into compile_commands.json
(e.g. /home/<user>/somewhere/src/foo.c).  If the whole project folder is
moved or copied to a new location and the build/ directory comes along, the
stale absolute paths still point at the old location, so clangd can no longer
find any source file.

This script rewrites each entry so that:

  * entry["directory"] is the build directory path *relative to the source
    root* (e.g. "build" or "build-ve"); clangd resolves this against its own
    working directory, which for the VS Code clangd extension is the opened
    workspace folder (== the source root).
  * entry["file"] and every project-internal path inside the command string
    (source files, -I include dirs, -o outputs, -DKEY=/path values) are
    rewritten to be relative to the build directory.

Anything that lives outside the source root (e.g. the absolute compiler path
in /usr/bin or ~/.local) is left untouched, because that is a toolchain
location and does not change when the project folder moves.

Usage:
    python3 relativize_compile_commands.py <compile_commands.json> <source_root>
"""

import json
import os
import sys


def is_under(path, root):
    try:
        return (os.path.commonpath([os.path.realpath(path),
                                    os.path.realpath(root)])
                == os.path.realpath(root))
    except (ValueError, OSError):
        return False


def _relativize_bare(path, build_dir, source_root):
    """Relativize a bare absolute path (no flag prefix) against build_dir."""
    if os.path.isabs(path) and is_under(path, source_root):
        return os.path.relpath(path, build_dir).replace(os.sep, "/")
    return path


def _relativize_token(value, build_dir, source_root):
    """Relativize a single command token.  The token may carry a flag prefix
    such as -I, -isystem, -o, -DKEY= ... that must be preserved; the first
    '/' in the token marks the start of the absolute path (CMake flags
    themselves never contain '/' in this project's output)."""
    slash = value.find("/")
    if slash == -1:
        return value
    prefix, path = value[:slash], value[slash:]
    if os.path.isabs(path) and is_under(path, source_root):
        rel = os.path.relpath(path, build_dir).replace(os.sep, "/")
        return prefix + rel
    return value


def rewrite_command(command, build_dir, source_root):
    """Rewrite project-internal absolute paths inside a shell command string."""
    tokens = []
    i, n = 0, len(command)
    while i < n:
        c = command[i]
        if c in " \t\n":
            i += 1
            continue
        if c == '"':
            j = command.find('"', i + 1)
            if j == -1:
                j = n
            token = command[i:j + 1]
            i = j + 1
            inner = token[1:-1] if len(token) > 1 else token
            tokens.append('"' + _relativize_token(inner, build_dir,
                                                  source_root) + '"')
        else:
            j = i
            while j < n and command[j] not in " \t\n":
                j += 1
            tokens.append(_relativize_token(command[i:j], build_dir,
                                            source_root))
            i = j
    return " ".join(tokens)


def main():
    if len(sys.argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2

    db_path = os.path.abspath(sys.argv[1])
    source_root = os.path.abspath(sys.argv[2])
    build_dir = os.path.dirname(db_path)

    with open(db_path, "r", encoding="utf-8") as fh:
        entries = json.load(fh)

    rel_build = os.path.relpath(build_dir, source_root).replace(os.sep, "/")
    for entry in entries:
        if "file" in entry:
            entry["file"] = _relativize_bare(entry["file"], build_dir,
                                             source_root)
        if "command" in entry:
            entry["command"] = rewrite_command(entry["command"], build_dir,
                                               source_root)
        entry["directory"] = rel_build

    with open(db_path, "w", encoding="utf-8") as fh:
        json.dump(entries, fh, indent=2)
        fh.write("\n")

    print(f"relativized {len(entries)} entries in {db_path} "
          f"(directory -> '{rel_build}')")
    return 0


if __name__ == "__main__":
    sys.exit(main())
