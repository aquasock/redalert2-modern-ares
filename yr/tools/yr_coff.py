#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""COFF spellings of the YR units' assembler labels (the x86_64 Windows build; lane Y13).

The generated YR units (yr/fixups.json "append" texts among them) name symbols in
assembler labels in the Mach-O spelling, as the RA2 tree's units do; tools/coff_asm_labels.py
drops the one leading underscore for COFF. This writes a copy in <gen>/coff/units of each unit that
holds a label (when its text changes) and <out>, the units.cmake to compile (YR_NATIVE_UNITS).

    python3 yr/tools/yr_coff.py --gen <gen-yr> --out <gen-yr>/coff_units.cmake
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import coff_asm_labels  # noqa: E402
import host_tools  # noqa: E402


# File-scope assembly written as several string literals (the glue's `.globl` + `=` aliases, one
# literal per line), which coff_asm_labels.py's one-literal pattern does not take. Two literals or more
# only: a one-literal block is coff_asm_labels.py's (lane P101: taking it here too dropped the underscore
# twice where the literal starts with a name, `.globl __ZN8Unsorted9SWAllowedE\n__ZN8... = _Session + 51`
# became `.globl ZN8...` beside a local `_ZN8...`, so on Windows Unsorted::SWAllowed and the other C++
# member aliases (yr/data/member_aliases.tsv) were storage of their own, not Session's members).
MULTI_ASM = re.compile(r'^__asm__\(((?:\s*"(?:[^"\\]|\\.)*"){2,})\s*\);', re.M)
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')


def coff_text(text):
    def multi(m):
        # Each literal as assembly text (its \n a line break, as coff_asm_labels.py reads a one-literal block), so a
        # name after a line break inside a literal loses its underscore as one at a literal's start does.
        def literal(l):
            return '"%s"' % coff_asm_labels.SYMBOL.sub('', l.group(1).replace('\\n', '\n')).replace('\n', '\\n')
        return '__asm__(%s);' % LITERAL.sub(literal, m.group(1))
    return coff_asm_labels.coff_text(MULTI_ASM.sub(multi, text))


ANY_ASM = re.compile(r'^__asm__\(((?:\s*"(?:[^"\\]|\\.)*")+)\s*\);', re.M)


def unbound_globals(text):
    """`.globl` names a file-scope assembly block exports without defining (`name =`, `name:` or `.set name`) in
    the same block, and C++ names not in the COFF spelling: in a COFF copy, a name whose underscore was dropped once
    too often or not at all (lane P101)."""
    out = []
    for m in ANY_ASM.finditer(text):
        body = ''.join(LITERAL.findall(m.group(1))).replace('\\n', '\n')
        defined = set(re.findall(r'^\s*([^\s=:,]+)\s*=', body, re.M)) | set(re.findall(r'^\s*([^\s:]+):', body, re.M)) \
            | set(re.findall(r'\.set\s+([^\s,]+)', body))
        out += [name for name in re.findall(r'\.globl\s+(\S+)', body) if name not in defined]
        # A C++ name is _Z... in COFF: ZN... lost one underscore too many, __Z... kept the Mach-O one.
        out += re.findall(r'(?<![\w.$])(?:Z[NL]?\d\w*|__Z\w+)', body)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--gen', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--var', default='YR_NATIVE_UNITS', help='the CMake variable the list is written to')
    a = ap.parse_args()
    units = re.findall(r'"([^"]+)"', (a.gen / 'units.cmake').read_text())
    names, copies = [], 0
    for unit in units:
        path = Path(unit)
        text = path.read_text(errors='replace')
        if not (coff_asm_labels.LABEL.search(text) or coff_asm_labels.TOP_ASM.search(text) or MULTI_ASM.search(text)):
            names.append(unit)
            continue
        copy = a.gen / 'coff' / 'units' / path.name
        copy.parent.mkdir(parents=True, exist_ok=True)
        new = host_tools.line_directive(path) + coff_text(text)
        unbound = unbound_globals(new)
        if unbound:
            sys.exit('yr_coff: %s: .globl without its definition in the COFF copy: %s' % (path.name, ', '.join(unbound)))
        if not copy.exists() or copy.read_text(errors='replace') != new:
            copy.write_text(new)
        names.append(str(copy))
        copies += 1
    a.out.write_text(host_tools.cmake_list(a.var, names))
    print('yr_coff: %d of %d units with COFF labels' % (copies, len(names)))


if __name__ == '__main__':
    main()
