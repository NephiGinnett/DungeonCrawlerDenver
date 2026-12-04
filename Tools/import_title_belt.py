"""Add the Ring tournament's Undisputed Title Belt to DT_DCCEquipment in the running editor, then save.

The row itself lives in Tools/gen_loot_content.py (SKILL_GEAR), so a full re-run of the loot import also carries it.
This writes that ONE row only, leaving every other row of the table alone. Needs the editor open with MCP up, on a
build that has FDCCEquipmentDef::BonusSkillId/BonusSkillRanks (2026-12-03).

    python Tools/import_title_belt.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_loot_content as gen  # noqa: E402
from import_loot_content import EQUIPMENT, add_missing, set_rows, get_rows  # noqa: E402
from mcp_call import McpSession, unwrap  # noqa: E402

ROW = next(r for r in gen.SKILL_GEAR if r["Name"] == "UndisputedTitleBelt")

s = McpSession()
print("added" if add_missing(s, EQUIPMENT, [ROW["Name"]]) else "already there")
print(set_rows(s, EQUIPMENT, {ROW["Name"]: {k: v for k, v in ROW.items() if k != "Name"}}))
back = get_rows(s, EQUIPMENT, [ROW["Name"]])
print(back)
print(unwrap(s.call_tool("AssetTools", "save_assets", {"asset_paths": [EQUIPMENT]})))
