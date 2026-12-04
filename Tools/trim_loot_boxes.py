"""Trim every row of DT_DCCLootBoxTables so a box gives 1-3 items (2026-11-29, Zoe: "lower the items to 1-3").

Run as a commandlet with the editor CLOSED:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=Tools/trim_loot_boxes.py -unattended -nosplash -nullrhi

Every row keeps its guaranteed coin entries as they are. The gear entries' chances are scaled so a box averages about
TARGET_GEAR pieces of gear (capped at 1.0 each); the relative odds inside a box stay the same, so rare things stay rare.
The hard 3-item cap is in code (UDCCInventoryComponent::TryOpenLootBox), because independent rolls can still overshoot.
Safe to run twice: it scales to the target, not by a fixed factor.
"""
import json
import unreal

TARGET_GEAR = 1.5
W = unreal.log_warning

def is_gear(e):
    return e.get("EquipmentItemId") not in (None, "", "None")


tbl = unreal.load_asset("/Game/DCC/Items/DT_DCCLootBoxTables")
rows = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(tbl))
# Coins are never scaled. The authoring JSON holds the original coin chances for the six base tiers; the class kits'
# coins are all guaranteed.
src_path = unreal.Paths.project_dir() + "Docs/DT_DCCLootBoxTables.json"
with open(src_path, encoding="utf-8") as f:
    authored = {r["Name"]: r for r in json.load(f)}
for row in rows:
    coins = [e for e in row["ItemEntries"] if not is_gear(e)]
    if row["Name"] in authored:
        orig = [e for e in authored[row["Name"]]["ItemEntries"] if not e.get("EquipmentItemId")]
        for c, o in zip(coins, orig):
            c["Chance"] = o["Chance"]
    else:
        for c in coins:
            c["Chance"] = 1.0
    gear = [e for e in row["ItemEntries"] if is_gear(e)]
    total = sum(e["Chance"] for e in gear)
    if total > TARGET_GEAR:
        k = TARGET_GEAR / total
        for e in gear:
            e["Chance"] = round(min(1.0, e["Chance"] * k), 3)
    W(f"[trim] {row['Name']}: {len(gear)} gear entries, expected {total:.2f} -> {sum(e['Chance'] for e in gear):.2f}; "
      f"{len(coins)} coin entries at {[c['Chance'] for c in coins]}")
ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(tbl, json.dumps(rows))
unreal.EditorAssetLibrary.save_loaded_asset(tbl, False)
W(f"[trim] fill {ok}, saved")
