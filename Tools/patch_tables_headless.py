"""Patch DataTables with the editor CLOSED (2026-12-03). The MCP importers (import_loot_content.py) need the editor open;
this does the same merge in a commandlet: export the table to JSON, merge rows, fill it back, save.

  1. DT_DCCConsumables: adds/updates Cillinan's potions (Docs/DT_DCCConsumables.json rows named in POTIONS).
  2. DT_DCCLootBoxTables: Bronze and Silver get their Torch / Dynamite entries from Docs/DT_DCCLootBoxTables.json.
  3. Reports whether DT_DCCEquipment has the Torch row the mine chests use.

Needs a build that has FDCCConsumableEffect::InstantManaChange. Stage it somewhere without spaces:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/patch_tables_headless.py --docs C:/.../Docs" -unattended -nosplash -nullrhi
"""
import argparse
import copy
import json
import shlex
import sys

import unreal

POTIONS = ["HealthPotionCounter", "ManaPotionCounter"]
BOX_TIERS = ["Bronze", "Silver"]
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
    unreal.log_warning(f"[patch] {path}: filled={ok}, {len(rows)} rows")


def tags_like(template, names):
    """Build a tag container in the same shape the export used."""
    if isinstance(template, dict):
        key = next((k for k in template if isinstance(template[k], list)), "GameplayTags")
        return {key: [{"TagName": n} for n in names]}
    if isinstance(template, str):
        return "(GameplayTags=(" + ",".join(f'(TagName="{n}")' for n in names) + "))"
    return template


def main():
    a = args()
    # 1. Potions
    path = "/Game/DCC/Items/DT_DCCConsumables"
    table = unreal.load_asset(path)
    rows = export(table)
    docs = {r["Name"]: r for r in json.load(open(f"{a.docs}/DT_DCCConsumables.json", encoding="utf-8"))}
    template = next(r for r in rows if r["Name"] == "TraumaKitParamedic")
    for name in POTIONS:
        src = docs[name]
        row = copy.deepcopy(template)
        for k, v in src.items():
            if k == "Tags":
                row[k] = tags_like(template.get(k), v)
            elif k == "Effects":
                eff = copy.deepcopy(template["Effects"][0]) if template.get("Effects") else {}
                for key in eff:
                    eff[key] = 0 if isinstance(eff[key], (int, float)) and not isinstance(eff[key], bool) else eff[key]
                eff.update(v[0])
                row[k] = [eff]
            elif k in row or k in ("Name",):
                row[k] = v
        rows = [r for r in rows if r["Name"] != name] + [row]
    fill(table, rows, path)
    back = {r["Name"]: r for r in export(table)}
    for name in POTIONS:
        unreal.log_warning(f"[patch] read back {name}: {json.dumps(back.get(name, {}).get('Effects'))}")

    # 2. Loot boxes
    path = "/Game/DCC/Items/DT_DCCLootBoxTables"
    table = unreal.load_asset(path)
    rows = export(table)
    docs = {r["Name"]: r for r in json.load(open(f"{a.docs}/DT_DCCLootBoxTables.json", encoding="utf-8"))}
    for row in rows:
        if row["Name"] not in BOX_TIERS:
            continue
        live = row["ItemEntries"]
        gear_template = next((e for e in live if e.get("EquipmentItemId")), None)
        if not gear_template:
            continue
        want = [e for e in docs[row["Name"]]["ItemEntries"] if e["EquipmentItemId"] in ("Torch", "DynamiteBundledSingle")]
        for w in want:
            hit = next((e for e in live if e.get("EquipmentItemId") == w["EquipmentItemId"]), None)
            if hit:
                hit["Chance"] = w["Chance"]
            else:
                e = copy.deepcopy(gear_template)
                e["EquipmentItemId"] = w["EquipmentItemId"]
                e["Chance"] = w["Chance"]
                live.append(e)
    fill(table, rows, path)
    for row in export(table):
        if row["Name"] in BOX_TIERS:
            unreal.log_warning("[patch] " + row["Name"] + ": " + ", ".join(
                f"{e.get('EquipmentItemId')} {e.get('Chance')}" for e in row["ItemEntries"] if e.get("EquipmentItemId") in ("Torch", "DynamiteBundledSingle")))

    # 3. The torch row
    eq = {r["Name"]: r for r in export(unreal.load_asset("/Game/DCC/Equipment/DT_DCCEquipment"))}
    t = eq.get("Torch")
    unreal.log_warning(f"[patch] Torch row: {'present' if t else 'MISSING'} slot={t and t.get('Slot')} light={t and t.get('bEmitsLight')}")
    for need in ["DynamiteBundledSingle", "PipeBombHardwareSpecial", "GoblinBombProbablyStable", "DemolitionChargeUnion",
                 "ContractorSledgehammer", "CampingSectionHatchet", "DecorativeHardHat", "ThrowingStarsGiftShop", "BootKnifeRegrettable"]:
        if need not in eq:
            unreal.log_warning(f"[patch] equipment row MISSING: {need}")


main()
