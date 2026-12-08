"""The summit's prize becomes a fire axe that is actually on fire (2026-12-08, Zoe). Run with the editor CLOSED.

1. Adds SummitFireAxe to DT_DCCEquipment: a copy of FireAxe (same mesh, grip and socket) that deals Fire, sets what it hits
   burning for 4 s (IgniteSeconds, read by ADCCCharacterBase's attack path) and glows. FireAxe itself is untouched: it is
   the Gate Warden's starter weapon and rivals carry it.
2. Checks every item in the class kit boxes (DT_DCCLootBoxTables) has a model: its Mesh or GroundMesh set, and the asset
   on disk.

It saves only if every other row came back unchanged, the same way Tools/patch_torch_row.py does. Stage it somewhere
without spaces:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/patch_summit_axe.py" -unattended -nosplash -nullrhi
"""
import json

import unreal

EQUIPMENT = "/Game/DCC/Equipment/DT_DCCEquipment"
BOXES = "/Game/DCC/Items/DT_DCCLootBoxTables"
CLASS_BOXES = ["Brawler", "Tank", "Caster", "Healer", "Ranger", "Warden", "Generalist"]
NEW = "SummitFireAxe"
DTL = unreal.DataTableFunctionLibrary
W = unreal.log_warning


def export(table):
    return json.loads(DTL.export_data_table_to_json_string(table))


def asset_exists(path):
    if not path or path in ("None", ""):
        return False
    package = path.split(".")[0]
    return unreal.EditorAssetLibrary.does_asset_exist(package)


def add_axe(table):
    before = export(table)
    rows = json.loads(json.dumps(before))
    base = next((r for r in rows if r["Name"] == "FireAxe"), None)
    if not base:
        unreal.log_error("[axe] no FireAxe row")
        return
    if "IgniteSeconds" not in base:
        unreal.log_error("[axe] the table has no IgniteSeconds field: build the C++ first")
        return
    axe = json.loads(json.dumps(base))
    axe["Name"] = NEW
    axe["ItemId"] = NEW
    axe["DisplayName"] = "Fire Axe, Actually On Fire"
    axe["Description"] = ("Somebody read the label on the glass as an instruction. It burns, and whatever it hits burns for a "
                          "while after. Management has asked you to stop. Management has not asked you to give it back.")
    axe["WeaponDamageType"] = "Fire"
    axe["IgniteSeconds"] = 4.0
    axe["Rarity"] = "Gold"
    axe["GoldValue"] = max(int(base.get("GoldValue", 0)), 160)
    axe["bEmitsLight"] = True
    axe["LightIntensity"] = 30.0
    axe["LightAttenuationRadius"] = 450.0
    colour = base.get("LightColor")
    if isinstance(colour, dict):
        axe["LightColor"] = {"R": 1.0, "G": 0.45, "B": 0.12, "A": 1.0}
    else:
        axe["LightColor"] = "(R=1.000000,G=0.450000,B=0.120000,A=1.000000)"
    rows = [r for r in rows if r["Name"] != NEW] + [axe]

    ok = DTL.fill_data_table_from_json_string(table, json.dumps(rows))
    after = export(table)
    others_before = {r["Name"]: r for r in before if r["Name"] != NEW}
    others_after = {r["Name"]: r for r in after if r["Name"] != NEW}
    now = next((r for r in after if r["Name"] == NEW), None)
    W(f"[axe] filled={ok} rows {len(before)} -> {len(after)}, other rows unchanged={others_before == others_after}")
    if now:
        W(f"[axe] now: {now.get('DisplayName')!r} type {now.get('WeaponDamageType')} die {now.get('WeaponDamageDie')} "
          f"ignite {now.get('IgniteSeconds')} light {now.get('bEmitsLight')} mesh {now.get('Mesh')!r}")
    if ok and now and others_before == others_after:
        if unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False):
            W("[axe] saved")
        else:
            unreal.log_error("[axe] SAVE FAILED: is another copy of the game or editor holding the table open?")
    else:
        unreal.log_error("[axe] NOT saved")


def check_models(equipment):
    items = {r["Name"]: r for r in export(equipment)}
    boxes = {r["Name"]: r for r in export(unreal.load_asset(BOXES))}
    for box in CLASS_BOXES:
        row = boxes.get(box)
        if not row:
            W(f"[models] {box}: NO BOX ROW")
            continue
        for entry in row.get("ItemEntries", []):
            item_id = entry.get("EquipmentItemId") or ""
            if not item_id or item_id == "None":
                continue  # coins
            item = items.get(item_id)
            if not item:
                W(f"[models] {box}: {item_id} MISSING FROM THE EQUIPMENT TABLE")
                continue
            mesh, ground = item.get("Mesh") or "", item.get("GroundMesh") or ""
            held_ok, ground_ok = asset_exists(mesh), asset_exists(ground)
            verdict = "ok" if (held_ok or ground_ok) else "NO MODEL"
            W(f"[models] {box}: {item_id} ({item.get('Slot')}) {verdict}  mesh={mesh or '-'}{'' if not mesh or held_ok else ' (not on disk)'}"
              f"  ground={ground or '-'}{'' if not ground or ground_ok else ' (not on disk)'}")


table = unreal.load_asset(EQUIPMENT)
add_axe(table)
check_models(table)
