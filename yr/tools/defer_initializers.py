#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Defer the YR units' static initialisers until the YR globals hold their values (lane Y2).

The original's _initterm runs every static initialiser with gamemd.exe's data already in
place (it is part of the image). Natively the YR globals the tree only declares are filled
from the user's gamemd.exe by the port (load_original_data, before WinMain), so an
initialiser that reads one (MapClass's TabClass reads a sidebar name) must run after that,
not while dyld loads the program. This pre-link step renames each YR object's initialiser
pointer section (__DATA,__mod_init_func, S_MOD_INIT_FUNC_POINTERS) to an ordinary data
section __DATA,__yr_init_func: dyld no longer calls the pointers, the linker keeps them in
link order (the units' order) with their relocations, and yr/glue/yr_original_data.cpp
calls them, in that order, once the data is loaded (ra2_native_original_records). Object files
already renamed are left as they are. The Windows (COFF) and Linux (ELF) objects take the same step
with their own section names (defer_coff, defer_elf).

    python3 yr/tools/defer_initializers.py --inputs <link_inputs.txt>
"""
import argparse
import struct
from pathlib import Path

MH_MAGIC_64 = 0xFEEDFACF
LC_SEGMENT_64 = 0x19
S_MOD_INIT_FUNC_POINTERS = 0x9


IMAGE_FILE_MACHINE_AMD64 = 0x8664
COFF_SECTION = b'.yrini$m'


def defer_coff(path, data, coff_section=COFF_SECTION):
    """The x86_64 Windows build (lane Y13): each COFF object's .ctors section (the mingw-w64
    runtime's initialiser list) is renamed .yrini$m: the runtime no longer runs the pointers, lld
    keeps them in link order, grouped between yr_host_glue.cpp's .yrini$a and .yrini$z markers
    (lld sorts grouped sections by the part after the $), relocations and all."""
    nsects = struct.unpack_from('<H', data, 2)[0]
    optsize = struct.unpack_from('<H', data, 16)[0]
    changed = 0
    for i in range(nsects):
        s = 20 + optsize + 40 * i
        if bytes(data[s:s + 8]).rstrip(b'\0') == b'.ctors':
            data[s:s + 8] = coff_section.ljust(8, b'\0')
            changed += 1
    if changed:
        path.write_bytes(bytes(data))
    return changed


ELF_MAGIC = b'\x7fELF'
ELFCLASS64, ELFDATA2LSB, ET_REL = 2, 1, 1
SHT_PROGBITS, SHT_INIT_ARRAY = 1, 14
SHF_GNU_RETAIN = 0x200000
SHN_XINDEX = 0xFFFF


def elf_section_name(section):
    """The ELF name for a --section value: its leading underscores dropped (__rb_init_func is
    rb_init_func), so ra2.cmake's and yr.cmake's Mach-O names serve as they are and the result is
    a C identifier, the one shape lld makes __start_<name> and __stop_<name> for."""
    return section.lstrip(b'_')


def defer_elf(path, data, section):
    """The x86_64 Linux build (lane L5): each ELF relocatable object's initialiser list (.init_array,
    SHT_INIT_ARRAY, which clang emits for x86_64-linux by default; .ctors under -fno-use-init-array) is
    renamed `section` and made SHT_PROGBITS: the loader runs only what lld puts in the output
    .init_array (from SHT_INIT_ARRAY inputs and the .init_array/.ctors names), so the pointers become
    plain data that lld places in link order (the units' order, a COMDAT group's copy where its group
    is kept) with their relocations, between __start_<section> and __stop_<section>, which the host's
    glue walks once the data is loaded. llvm-objcopy --rename-section keeps SHT_INIT_ARRAY, hence this.
    SHF_GNU_RETAIN keeps the list under --gc-sections, as .init_array is kept (a GC root).
    Prioritised lists (.init_array.<N>, .ctors.<N>) are left to the loader and reported: lld orders
    them by priority across all objects, which a walk in link order cannot keep (no unit has one).
    The new name goes at the end of a copy of the section-name table appended to the file: clang
    shares the name table with the symbols' and tail-merges .init_array into .rela.init_array, so
    no name is rewritten in place."""
    if data[4] != ELFCLASS64 or data[5] != ELFDATA2LSB or struct.unpack_from('<H', data, 16)[0] != ET_REL:
        return 0
    shoff = struct.unpack_from('<Q', data, 40)[0]
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', data, 58)
    if shnum == 0:   # extended numbering: the counts are in section 0
        shnum = struct.unpack_from('<Q', data, shoff + 32)[0]
    if shstrndx == SHN_XINDEX:
        shstrndx = struct.unpack_from('<I', data, shoff + 40)[0]
    strhdr = shoff + shentsize * shstrndx
    stroff, strsize = struct.unpack_from('<QQ', data, strhdr + 24)
    names = bytes(data[stroff:stroff + strsize])

    def name_at(off):
        return names[off:names.index(b'\0', off)]

    targets, prioritised = [], []
    for i in range(shnum):
        h = shoff + shentsize * i
        sh_name, sh_type = struct.unpack_from('<II', data, h)
        name = name_at(sh_name)
        if (name == b'.init_array' and sh_type == SHT_INIT_ARRAY) or (name == b'.ctors' and sh_type == SHT_PROGBITS):
            targets.append(h)
        elif name.startswith((b'.init_array.', b'.ctors.')):
            prioritised.append(name.decode())
    if prioritised:
        print('defer_initializers: %s: prioritised initialisers left to the loader: %s' % (path, ', '.join(prioritised)))
    if not targets:
        return 0
    at = names.find(b'\0' + section + b'\0')
    if at >= 0:
        name_off = at + 1
    else:   # a copy of the table, with the name, after everything else
        name_off = strsize
        table = names + section + b'\0'
        struct.pack_into('<QQ', data, strhdr + 24, len(data), len(table))
        data += table
    for h in targets:
        flags = struct.unpack_from('<Q', data, h + 8)[0]
        struct.pack_into('<II', data, h, name_off, SHT_PROGBITS)
        struct.pack_into('<Q', data, h + 8, flags | SHF_GNU_RETAIN)
    path.write_bytes(bytes(data))
    return len(targets)


def defer(path, section=b'__yr_init_func', coff_section=COFF_SECTION):
    data = bytearray(path.read_bytes())
    if len(data) >= 20 and struct.unpack_from('<H', data, 0)[0] == IMAGE_FILE_MACHINE_AMD64:
        return defer_coff(path, data, coff_section)
    if len(data) >= 64 and data[:4] == ELF_MAGIC:
        return defer_elf(path, data, elf_section_name(section))
    if struct.unpack_from('<I', data, 0)[0] != MH_MAGIC_64:
        return 0
    ncmds = struct.unpack_from('<I', data, 16)[0]
    off, changed = 32, 0
    for _ in range(ncmds):
        cmd, size = struct.unpack_from('<II', data, off)
        if cmd == LC_SEGMENT_64:
            nsects = struct.unpack_from('<I', data, off + 64)[0]
            s = off + 72
            for _ in range(nsects):
                name = bytes(data[s:s + 16]).rstrip(b'\0')
                flags = struct.unpack_from('<I', data, s + 64)[0]
                if name == b'__mod_init_func' and (flags & 0xFF) == S_MOD_INIT_FUNC_POINTERS:
                    data[s:s + 16] = section.ljust(16, b'\0')
                    struct.pack_into('<I', data, s + 64, flags & ~0xFF)   # S_REGULAR
                    changed += 1
                s += 80
        off += size
    if changed:
        path.write_bytes(bytes(data))
    return changed


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--inputs', type=Path)
    ap.add_argument('--object', type=Path, help='one object (an engine\'s ld -r output, lane Y8) instead of --inputs')
    ap.add_argument('--section', default='__yr_init_func', help='the section the pointers move to (ELF: without its leading underscores)')
    ap.add_argument('--coff-section', default=COFF_SECTION.decode(), help='COFF: the section .ctors becomes (8 bytes at most)')
    ap.add_argument('--only', default='/gen-yr/units/', help='objects whose path contains this')
    a = ap.parse_args()
    if a.object:
        paths = [a.object]
    else:
        paths = [Path(l.strip()) for l in a.inputs.read_text().splitlines() if l.strip() and a.only in l]
    n = sum(defer(p, a.section.encode(), a.coff_section.encode()) for p in paths)
    print('defer_initializers: %d initialiser sections deferred in %d objects' % (n, len(paths)))


if __name__ == '__main__':
    main()
