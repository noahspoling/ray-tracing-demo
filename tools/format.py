#!/usr/bin/env python3
"""Format the C sources, then line up function prototypes.

Step 1 runs clang-format (rules in .clang-format) if it is installed.
Step 2 does the one thing clang-format cannot: in each run of prototypes it
pads the function names so every `(` sits in the same column, and shifts
wrapped parameter lines to stay under their first parameter:

    void  initialize          (RT_Camera *camera);
    RT_Color some_longer_function(const RT_HittableList *world,
                               const RT_Camera *camera);

Usage: python3 tools/format.py [files...]     (default: src/*.c include/*.h)
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Return type, optional pointer stars, function name, then the `(`.
PROTO_START = re.compile(
    r"^(?P<type>[A-Za-z_][\w \t\*]*?)(?P<gap>[ \t]*)(?P<stars>\**)"
    r"(?P<name>[A-Za-z_]\w*)[ \t]*\((?P<rest>.*)$"
)
NOT_A_TYPE = {"typedef", "return", "if", "while", "for", "switch", "else", "do", "sizeof"}


def strip_comment(line):
    return re.sub(r"//.*$|/\*.*?\*/", "", line).rstrip()


def ignored_files():
    ignore = ROOT / ".clang-format-ignore"
    if not ignore.exists():
        return set()
    lines = (l.strip() for l in ignore.read_text().splitlines())
    return {(ROOT / l).resolve() for l in lines if l and not l.startswith("#")}


def find_prototype(lines, i):
    """If a prototype starts at line i, return (match, index of its last line)."""
    m = PROTO_START.match(lines[i])
    if not m or not m.group("gap") and not m.group("stars"):
        return None
    if m.group("type").split()[0] in NOT_A_TYPE:
        return None
    for end in range(i, min(i + 40, len(lines))):
        code = strip_comment(lines[end])
        if "{" in code or code.endswith("\\"):
            return None  # a definition or a macro, not a prototype
        if code.endswith(";"):
            return (m, end) if code.endswith(");") else None
    return None


def align_prototypes(text):
    lines = text.split("\n")
    out = list(lines)
    depth = 0
    in_macro = False
    run = []  # [(first line index, last line index, match)]

    def flush():
        if run:
            type_w = max(len(m.group("type").rstrip()) + 1 + len(m.group("stars")) for _, _, m in run)
            name_w = max(len(m.group("name")) for _, _, m in run)
            for start, end, m in run:
                ctype, stars, name = m.group("type").rstrip(), m.group("stars"), m.group("name")
                prefix = ctype + " " * (type_w - len(ctype) - len(stars)) + stars
                old_paren = lines[start].index("(", m.start("name"))
                out[start] = prefix + name.ljust(name_w) + "(" + m.group("rest")
                shift = type_w + name_w - old_paren
                for k in range(start + 1, end + 1):
                    if shift >= 0:
                        out[k] = " " * shift + lines[k] if lines[k].strip() else lines[k]
                    else:
                        indent = len(lines[k]) - len(lines[k].lstrip(" "))
                        out[k] = lines[k][min(-shift, indent):]
        run.clear()

    i = 0
    while i < len(lines):
        line = lines[i]
        code = strip_comment(line)
        stripped = line.strip()
        if in_macro or stripped.startswith("#"):
            in_macro = code.endswith("\\")
            if not in_macro and not stripped.startswith("#"):
                pass
            flush()
            i += 1
            continue
        if depth == 0:
            found = find_prototype(lines, i)
            if found:
                run.append((i, found[1], found[0]))
                i = found[1] + 1
                continue
            # Blank lines and comments do not end a run; anything else does.
            if stripped and not stripped.startswith(("//", "/*", "*")):
                flush()
        depth = max(0, depth + code.count("{") - code.count("}"))
        i += 1
    flush()
    return "\n".join(out)


def main():
    if len(sys.argv) > 1:
        files = [Path(a).resolve() for a in sys.argv[1:]]
    else:
        files = sorted((ROOT / "src").glob("*.c")) + sorted((ROOT / "include").glob("*.h"))
    skip = ignored_files()
    files = [f for f in files if f not in skip]

    clang_format = shutil.which("clang-format")
    if clang_format:
        subprocess.run([clang_format, "-i", "--style=file", *map(str, files)], check=True, cwd=ROOT)
    else:
        print("clang-format not found: only aligning prototypes", file=sys.stderr)

    for f in files:
        with open(f, newline="") as fh:
            before = fh.read()
        after = align_prototypes(before)
        if after != before:
            with open(f, "w", newline="") as fh:
                fh.write(after)
            print("aligned", f.relative_to(ROOT) if ROOT in f.parents else f)


if __name__ == "__main__":
    main()
