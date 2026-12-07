"""Which assets does the code load by path that the packaged game will not contain? (2026-12-05)

The cooker follows references from maps and from the folders in DirectoriesToAlwaysCook (Config/DefaultGame.ini). An
asset the C++ loads from a "/Game/..." string is invisible to it, so in a packaged build that load quietly returns
nothing: a prop falls back to a grey box, an effect never plays. This lists every such path in Source/ that no
always-cook folder covers, grouped by folder, and checks the asset is on disk at all.

    python Tools/check_cook_paths.py            report
    python Tools/check_cook_paths.py --fix      also add the missing folders to DefaultGame.ini

Folders are added leaf by leaf (the folder the asset is in), never a whole pack. A folder over --big MB (default 300)
is listed but not added: decide those by hand. So are the sample maps DCCSets streams in (a map brings its whole pack).

To see what the last package really held, search Saved/Cooked/Windows/DungeonCrawlerDenver/AssetRegistry.bin for the
folder's path: on 2026-12-05, 68 of 82 flagged folders had nothing in it (spell effects, the mine's rocks, Gate Run's
theme kits), so friends were seeing the fallback shapes.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INI = ROOT / "Config" / "DefaultGame.ini"
BIG = 300.0


def main() -> int:
    fix = "--fix" in sys.argv
    big = float(sys.argv[sys.argv.index("--big") + 1]) if "--big" in sys.argv else BIG
    ini = INI.read_text(encoding="utf-8")
    cooked = [m.lower().rstrip("/") for m in re.findall(r'DirectoriesToAlwaysCook=\(Path="([^"]+)"\)', ini)]
    paths = {}
    for src in list((ROOT / "Source").rglob("*.cpp")) + list((ROOT / "Source").rglob("*.h")) + list((ROOT / "Source").rglob("*.inl")):
        for m in re.finditer(r'"(/Game/[A-Za-z0-9_\-/ ]+)(?:\.[A-Za-z0-9_\-]+)?(?:_C)?[\'"]', src.read_text(encoding="utf-8", errors="replace")):
            paths.setdefault(m.group(1), src.name)
    missing, gone, folders = {}, [], {}
    for path, where in sorted(paths.items()):
        disk = ROOT / "Content" / (path[len("/Game/"):] + ".uasset")
        umap = disk.with_suffix(".umap")
        if not disk.exists() and not umap.exists():
            if (ROOT / "Content" / path[len("/Game/"):]).is_dir():
                continue  # a folder used as a prefix, not an asset
            gone.append((path, where))
            continue
        folder = path.rsplit("/", 1)[0]
        if any(folder.lower() == c or folder.lower().startswith(c + "/") for c in cooked):
            continue
        missing[path] = where
        folders.setdefault(folder, []).append(path)
    print(f"{len(paths)} asset paths in Source, {len(missing)} not covered by an always-cook folder, {len(gone)} not on disk")
    add = []
    for folder, items in sorted(folders.items()):
        size = sum(f.stat().st_size for f in (ROOT / "Content" / folder[len("/Game/"):]).glob("*.u*")) / 1e6
        # A set's sample map (DCCSets) brings its whole pack with it: hundreds of MB each. Those are added by hand, one
        # MapsToCook line each, and only for a set a real game loads.
        is_map = folder.rsplit("/", 1)[-1] in ("Maps", "Level", "Scenes")
        note = "   <-- a set map, not added (add a MapsToCook line by hand)" if is_map else "" if size <= big else "   <-- big, not added"
        print(f"  {folder}  ({len(items)} used, folder {size:.0f} MB){note}")
        if size <= big and not is_map:
            add.append(folder)
    if gone:
        print("not on disk (a typo, or a pack that was removed):")
        for path, where in gone:
            print(f"  {path}   [{where}]")
    if fix and add:
        lines = "".join(f'+DirectoriesToAlwaysCook=(Path="{f}")\n' for f in add)
        marker = "; The gear bench's saved nudges"
        block = "; Loaded by path in code and not covered above (Tools/check_cook_paths.py --fix, 2026-12-05).\n" + lines
        if marker in ini:
            ini = ini.replace(marker, block + marker, 1)
        else:
            ini += "\n" + block
        INI.write_text(ini, encoding="utf-8", newline="")
        print(f"added {len(add)} folders to {INI.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
