"""The torch stops being a diner lamp in the table too (2026-12-05). Run with the editor CLOSED.

The hand already draws a stick with a flame (UDCCEquipmentComponent). This fixes what the row itself says and shows:
the name ("Complimentary Table Torch"), the description, and the mesh a dropped torch lies on the floor as.

It exports DT_DCCEquipment to JSON, changes the Torch row only, fills the table back, and saves ONLY if every other row
came back unchanged.

Stage it somewhere without spaces:
    UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="D:/Temp/x/patch_torch_row.py" -unattended -nosplash -nullrhi
"""
import json

import unreal

TABLE = "/Game/DCC/Equipment/DT_DCCEquipment"
MESH = "/Game/Weapon_Pack/Mesh/Props/Interior/SM_Wall_Torch1.SM_Wall_Torch1"
NAME = "Torch"
DESCRIPTION = "A stick with a rag on the end. Fort Tiner hands them out. The mine is dark."
DTL = unreal.DataTableFunctionLibrary


def export(table):
    return json.loads(DTL.export_data_table_to_json_string(table))


def main():
    table = unreal.load_asset(TABLE)
    before = export(table)
    rows = json.loads(json.dumps(before))
    torch = next((r for r in rows if r["Name"] == "Torch"), None)
    if not torch:
        unreal.log_error("[torch] no Torch row")
        return
    unreal.log_warning(f"[torch] was: {torch.get('DisplayName')!r} mesh {torch.get('Mesh')!r} ground {torch.get('GroundMesh')!r}")
    torch["DisplayName"] = NAME
    torch["Description"] = DESCRIPTION
    mesh = unreal.load_asset(MESH)
    if mesh:
        size = mesh.get_bounding_box().max - mesh.get_bounding_box().min
        unreal.log_warning(f"[torch] {MESH}: {size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm")
        if max(size.x, size.y, size.z) <= 160.0:
            torch["Mesh"] = MESH
            if "GroundMesh" in torch:
                torch["GroundMesh"] = MESH
        else:
            unreal.log_warning("[torch] too big for a hand item; the mesh stays")
    else:
        unreal.log_warning("[torch] no torch mesh in the packs; the mesh stays")

    ok = DTL.fill_data_table_from_json_string(table, json.dumps(rows))
    after = export(table)
    same = {r["Name"]: r for r in before if r["Name"] != "Torch"} == {r["Name"]: r for r in after if r["Name"] != "Torch"}
    now = next(r for r in after if r["Name"] == "Torch")
    unreal.log_warning(f"[torch] filled={ok} rows {len(before)} -> {len(after)}, other rows unchanged={same}")
    unreal.log_warning(f"[torch] now: {now.get('DisplayName')!r} mesh {now.get('Mesh')!r} | {now.get('Description')!r}")
    if ok and same and len(before) == len(after):
        # Check the answer: on 2026-12-05 this printed "saved" while the save had failed, because a stuck -game copy
        # held the .uasset open ("Failed to move ... to temp directory" in the log). The file's date did not change.
        if unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False):
            unreal.log_warning("[torch] saved")
        else:
            unreal.log_error("[torch] SAVE FAILED: is another copy of the game or editor holding the table open?")
    else:
        unreal.log_error("[torch] NOT saved: the round trip changed other rows")


main()
