"""Push the whole loot list from Tools/gen_loot_content.py into the tables with the editor CLOSED (2026-12-03).
The MCP importer (import_loot_content.py) does the same with the editor open. This one runs as a commandlet:
export a table to JSON, merge, fill it back, save.

  1. DT_DCCSkills: adds/updates the book skills (Docs/DT_DCCSkills_BookSkills.json), e.g. Staff.
  2. DT_DCCEquipment: adds/updates every row in DT_DCCEquipment_LootBatch1.json and _SkillGear.json.
     Rows not in those files are left alone. Fields a row does not name are reset from a template row.
  3. DT_DCCLootBoxTables: every tier's ItemEntries and BoonEntries become the generated ones.

Run python Tools/gen_loot_content.py first. Stage this file somewhere without spaces:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/patch_loot_batch_headless.py --docs C:/.../Docs" -unattended -nosplash -nullrhi
"""
import argparse
import copy
import json
import shlex
import sys

import unreal

DTL = unreal.DataTableFunctionLibrary


def args():
    raw = sys.argv[1:]
    if len(raw) == 1 and " " in raw[0]:
        raw = shlex.split(raw[0], posix=False)
    ap = argparse.ArgumentParser()
    ap.add_argument("--docs", required=True)
    return ap.parse_args([a.strip('"') for a in raw])


def export(table):
    return json.loads(DTL.export_data_table_to_json_string(table))


def fill(table, rows, path):
    ok = DTL.fill_data_table_from_json_string(table, json.dumps(rows))
    unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False)
    unreal.log_warning(f"[loot] {path}: filled={ok}, {len(rows)} rows")
    return ok


def blank(template):
    """A template row with its numbers zeroed and strings emptied, so nothing leaks from the row it was copied from."""
    row = copy.deepcopy(template)
    for k, v in row.items():
        if isinstance(v, bool):
            row[k] = False
        elif isinstance(v, (int, float)):
            row[k] = 0
        elif isinstance(v, str) and k not in ("Slot", "Rarity", "WeaponDamageType", "ResistanceDamageType",
                                              "ResistanceLevel", "AttachSocket", "Archetype", "Targeting", "CastingAbility"):
            row[k] = ""
        elif isinstance(v, list):
            row[k] = []
    return row


def merge(path, new_rows, template_name):
    table = unreal.load_asset(path)
    rows = export(table)
    by_name = {r["Name"]: r for r in rows}
    template = by_name.get(template_name) or rows[0]
    added = updated = 0
    for src in new_rows:
        row = copy.deepcopy(by_name[src["Name"]]) if src["Name"] in by_name else blank(template)
        for k, v in src.items():
            row[k] = v
        if src["Name"] in by_name:
            updated += 1
        else:
            added += 1
        by_name[src["Name"]] = row
    order = [r["Name"] for r in rows] + [r["Name"] for r in new_rows if r["Name"] not in {x["Name"] for x in rows}]
    fill(table, [by_name[n] for n in order], path)
    back = {r["Name"] for r in export(table)}
    missing = [r["Name"] for r in new_rows if r["Name"] not in back]
    unreal.log_warning(f"[loot] {path}: added {added}, updated {updated}, missing after fill: {missing}")
    return table


def main():
    a = args()
    load = lambda f: json.load(open(f"{a.docs}/{f}", encoding="utf-8"))

    merge("/Game/DCC/Skills/DT_DCCSkills", load("DT_DCCSkills_BookSkills.json"), "Club")

    gear = load("DT_DCCEquipment_LootBatch1.json") + load("DT_DCCEquipment_SkillGear.json")
    eq = merge("/Game/DCC/Equipment/DT_DCCEquipment", gear, "TableLegLiberated")
    for r in export(eq):
        if r["Name"] in ("MinersLampHelmet", "ThermostatStaffLockedAt62", "ResinatorHeartstone"):
            unreal.log_warning(f"[loot] read back {r['Name']}: mesh={r.get('Mesh')} dmg={r.get('WeaponDamageType')} "
                               f"res={r.get('ResistanceDamageType')}/{r.get('ResistanceLevel')} light={r.get('bEmitsLight')}")

    path = "/Game/DCC/Items/DT_DCCLootBoxTables"
    table = unreal.load_asset(path)
    rows = export(table)
    docs = {r["Name"]: r for r in load("DT_DCCLootBoxTables.json")}
    for row in rows:
        want = docs.get(row["Name"])
        if not want:
            continue
        live = row["ItemEntries"]
        coin_t = next((e for e in live if not e.get("EquipmentItemId")), live[0])
        gear_t = next((e for e in live if e.get("EquipmentItemId")), coin_t)
        entries = []
        for w in want["ItemEntries"]:
            e = copy.deepcopy(gear_t if w["EquipmentItemId"] else coin_t)
            for k in ("Chance", "MinGold", "MaxGold", "ScatterRadius", "EquipmentItemId"):
                e[k] = w[k]
            entries.append(e)
        row["ItemEntries"] = entries
        if row.get("BoonEntries"):
            boon_t = row["BoonEntries"][0]
            row["BoonEntries"] = [dict(copy.deepcopy(boon_t), BoonId=b["BoonId"], Chance=b["Chance"]) for b in want["BoonEntries"]]
    fill(table, rows, path)
    for row in export(table):
        unreal.log_warning(f"[loot] box {row['Name']}: {len(row['ItemEntries'])} entries, {len(row.get('BoonEntries', []))} boons")


main()
