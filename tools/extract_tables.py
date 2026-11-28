"""
Name:        extract_tables.py
Description: writes the program's tables out of your own copy of the game as text the game reads back
             (assets/tables, game/table_files.h): a table changed there changes the game. The repository keeps no
             game data: this is made on your machine and not committed
Version:     0.2.0
Created:     25-11-2026
Modified:    25-11-2026

  python3 tools/extract_tables.py [SOURCE] [--out DIR] [--named-only] [--max-bytes N] [--name PATTERN]

SOURCE is the folder ssf2t_extract wrote from your ROM set (program.bin and fetch.bin; assets/ by default). DIR is
SOURCE/tables (where the game looks for them). Each table of the registry the C reads by name (src/table.cpp's
game_tables: its name, address, element size, and whether the code reads it PC-relative) is written to
DIR/<the source file that uses it>.h, src/characters/ryu.cpp's to DIR/characters/ryu.h, as a C array in the
element's width and the game's (big-endian) order:

  /* 0x07FE82, 32 bytes, read PC-relative (the deciphered program) */
  const uint8_t ryu_hadouken_motion_windows[32] = { ... };

The comment gives the game the table's place and view: keep it. The program's other data labels (tools/labels.txt) (the data the
game reaches through pointers: animation records, hitboxes and the like) go as bytes of the data view to
DIR/unnamed/<their 64 KB block>.h, unless --named-only. A table's extent is not recorded anywhere: it runs here
to the next label of tools/labels.txt (any kind), so a table the code reads only in part, or whose next part has no
label, comes out longer than the game uses (the game reads it back the same, so that changes nothing). --max-bytes
cuts longer tables (0, the default: none); --name keeps only the tables whose name matches the regular
expression. DIR/index.txt lists every table written: address, name, element size, length, view, file.
"""
import argparse
import bisect
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROGRAM_SIZE = 0x380000
ELEMENT_TYPES = {1: "uint8_t", 2: "uint16_t", 4: "uint32_t"}
PER_LINE = {1: 16, 2: 12, 4: 8}


def load_program(source):
    """The program's two views, (data, deciphered), from an assets folder (build/bin/ssf2t_extract ROMSET FOLDER)."""
    source = Path(source)
    if not ((source / "program.bin").exists() and (source / "fetch.bin").exists()):
        sys.exit(f"{source}: no program.bin and fetch.bin (extract the assets first: build/bin/ssf2t_extract ROMSET "
                 f"{source})")
    return (source / "program.bin").read_bytes(), (source / "fetch.bin").read_bytes()


def registry():
    """src/table.cpp's game_tables: [(name, address, element, pc_relative)]."""
    text = (ROOT / "src" / "table.cpp").read_text()
    pattern = r'\t\{ "(\w+)", 0x([0-9A-Fa-f]+)u, &\w+, (\d+), (\d+) \}'
    return [(m[1], int(m[2], 16), int(m[3]), m[4] == "1") for m in re.finditer(pattern, text)]


def labels():
    """tools/labels.txt: {address: (kind, name)} and the sorted addresses."""
    found = {}
    for line in (ROOT / "tools" / "labels.txt").read_text().splitlines():
        m = re.match(r"([0-9A-F]{6})\s+(func|code|data)\s+(\S+)", line)
        if m:
            found.setdefault(int(m[1], 16), (m[2], m[3]))
    return found, sorted(found)


def users(names):
    """{table name: the first file under src/ (not table.cpp) that names it, as name, name_data or name_ADDRESS}."""
    wanted = set(names)
    found = {}
    for path in sorted((ROOT / "src").rglob("*.cpp")):
        if path.name == "table.cpp":
            continue
        for token in set(re.findall(r"\b\w+\b", path.read_text(errors="replace"))):
            for name in (token, re.sub(r"_(data|ADDRESS)$", "", token)):
                if name in wanted and name not in found:
                    found[name] = path.relative_to(ROOT / "src").with_suffix("")
    return found


def extent(address, element, addresses):
    """The table's length up to the next label, whole elements."""
    at = bisect.bisect_right(addresses, address)
    end = addresses[at] if at < len(addresses) else PROGRAM_SIZE
    length = min(end, PROGRAM_SIZE) - address
    return length - length % element


def array(name, address, element, length, image, note):
    """One table as C text."""
    values = [int.from_bytes(image[address + at:address + at + element], "big") for at in range(0, length, element)]
    width = {1: None, 2: 4, 4: 8}[element]
    words = [str(v) if width is None else f"0x{v:0{width}X}" for v in values]
    rows = [", ".join(words[at:at + PER_LINE[element]]) for at in range(0, len(words), PER_LINE[element])]
    body = ",\n\t".join(rows)
    return (f"/* 0x{address:06X}, {length} bytes, {note} */\n"
            f"const {ELEMENT_TYPES[element]} {name}[{len(values)}] =\n{{\n\t{body}\n}};\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("source", nargs="?", default=str(ROOT / "assets"))
    parser.add_argument("--out")
    parser.add_argument("--named-only", action="store_true")
    parser.add_argument("--max-bytes", type=int, default=0)
    parser.add_argument("--name")
    args = parser.parse_args()

    data, deciphered = load_program(args.source)
    tables = registry()
    found, addresses = labels()
    where = users([name for name, _, _, _ in tables])
    keep = re.compile(args.name) if args.name else None

    files = defaultdict(list)
    index = []
    named = set()
    for name, address, element, pc_relative in sorted(tables, key=lambda t: t[1]):
        named.add(address)
        if keep and not keep.search(name):
            continue
        length = extent(address, element, addresses)
        cut = args.max_bytes and length > args.max_bytes
        if cut:
            length = args.max_bytes - args.max_bytes % element
        view = "read PC-relative (the deciphered program)" if pc_relative else "read as data"
        note = view + (f"; cut at {length} bytes of {extent(address, element, addresses)}" if cut else "")
        image = deciphered if pc_relative else data
        file = str(where.get(name, "unreferenced"))
        files[file].append(array(name, address, element, length, image, note))
        index.append(f"{address:06X}  {name}  {element}  {length}  {'pc' if pc_relative else 'data'}  {file}")

    if not args.named_only:
        for address in addresses:
            kind, name = found[address]
            if kind != "data" or address in named or address >= PROGRAM_SIZE or (keep and not keep.search(name)):
                continue
            length = extent(address, 1, addresses)
            cut = args.max_bytes and length > args.max_bytes
            if cut:
                length = args.max_bytes
            note = "a data label the C does not name, read as data" + (
                f"; cut at {length} bytes of {extent(address, 1, addresses)}" if cut else "")
            block = f"unnamed/{address & ~0xFFFF:06X}"
            files[block].append(array(name, address, 1, length, data, note))
            index.append(f"{address:06X}  {name}  1  {length}  data  {block}")

    source = Path(args.source)
    out = Path(args.out) if args.out else (
        source / "tables" if (source / "program.bin").exists() else ROOT / "build" / "tables")
    for file, parts in files.items():
        path = out / f"{file}.h"
        path.parent.mkdir(parents=True, exist_ok=True)
        what = f"The tables src/{file}.cpp names" if not file.startswith(("unnamed", "unreferenced")) else (
            "The data labels no file of src/ names" if file.startswith("unnamed") else "The tables no file of src/ names")
        head = (f"/* {what}, from your copy of the game (tools/extract_tables.py). The game reads them back"
                f" (game/table_files.h): a change here changes the game. Not to be committed. */\n\n")
        path.write_text(head + "\n".join(parts))
    out.mkdir(parents=True, exist_ok=True)
    (out / "index.txt").write_text("# address  name  element  bytes  view  file\n" + "\n".join(sorted(index)) + "\n")
    print(f"{len(index)} tables in {len(files)} files under {out}")


if __name__ == "__main__":
    main()
