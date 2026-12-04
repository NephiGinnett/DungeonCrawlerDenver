"""Merge chosen rows from a Docs/*.json file into a DataTable, with the editor CLOSED (2026-11-30).

Tools/import_loot_content.py does this over MCP and needs the editor open. This is the commandlet version, for a few rows:
it exports the table to JSON, replaces or appends the rows named, fills the table back from the merged JSON and saves.
Every other row is written back exactly as it was read.

    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<abs>/merge_table_rows.py --table /Game/DCC/Equipment/DT_DCCEquipment
        --rows <abs>/Docs/DT_DCCEquipment_LootBatch1.json --names MimicHelm,TrafficConeGreathelm" -unattended -nosplash -nullrhi

Paths with spaces split the commandlet's argument: stage this script and the JSON somewhere without spaces (D:/Temp).
"""
import argparse
import json
import shlex
import sys

import unreal


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--table", required=True)
    ap.add_argument("--rows", required=True)
    ap.add_argument("--names", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def main():
    a = args()
    table = unreal.load_asset(a.table)
    if not table:
        unreal.log_error(f"[merge] no table {a.table}")
        return
    wanted = [n.strip() for n in a.names.split(",") if n.strip()]
    source = {r["Name"]: r for r in json.load(open(a.rows, encoding="utf-8"))}
    current = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
    by_name = {r["Name"]: i for i, r in enumerate(current)}
    for name in wanted:
        row = source.get(name)
        if not row:
            unreal.log_error(f"[merge] {name} is not in {a.rows}")
            continue
        if name in by_name:
            merged = dict(current[by_name[name]])
            merged.update(row)
            current[by_name[name]] = merged
            unreal.log_warning(f"[merge] {name}: replaced")
        else:
            current.append(row)
            unreal.log_warning(f"[merge] {name}: added")
    ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(current))
    unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False)
    after = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
    unreal.log_warning(f"[merge] {a.table}: fill {'ok' if ok else 'FAILED'}, {len(after)} rows (was {len(by_name)})")


main()
