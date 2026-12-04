import json
import unreal

W = unreal.log_warning
EQ = "/Script/DungeonCrawlerDenver.DCCPickup_Equipment"
COIN = "/Script/DungeonCrawlerDenver.DCCPickup_Coins"


def coin(lo, hi):
    return {"PickupClass": COIN, "Chance": 1.0, "MinGold": lo, "MaxGold": hi, "ScatterRadius": 120.0, "EquipmentItemId": ""}


def gear(item, chance):
    return {"PickupClass": EQ, "Chance": chance, "MinGold": 0, "MaxGold": 0, "ScatterRadius": 120.0, "EquipmentItemId": item}


def boons(*pairs):
    return [{"BoonId": b, "Chance": c} for b, c in pairs]


ROWS = [
    ("Brawler", "Brawler Kit",
     [coin(40, 90), gear("ApprenticeForgeHammer", 0.6), gear("RockiesGiveawayBat", 0.5), gear("IronicallyBeardedAxe", 0.45),
      gear("MaceOfRegulatoryCompliance", 0.35), gear("HalberdOfZoningVariance", 0.22), gear("HistoricallyInaccurateHelm", 0.35),
      gear("DemolitionNotice", 0.08), gear("HostileTakeover", 0.03)],
     boons(("SecondWind", 0.6), ("AdrenalineSurge", 0.25))),
    ("Tank", "Tank Kit",
     [coin(40, 90), gear("GiftShopVikingShield", 0.7), gear("HistoricallyInaccurateHelm", 0.55), gear("BrandedFleeceVest", 0.5),
      gear("HeatLampBulwark", 0.28), gear("ChieftainsHelmRental", 0.22), gear("PlateOfLimitedLiability", 0.12),
      gear("StuckNonStickPan", 0.4), gear("AegisOfTheTermsOfService", 0.05)],
     boons(("MinorFortitude", 0.6), ("IronWill", 0.3), ("PlotArmor", 0.12))),
    ("Caster", "Caster Kit",
     [coin(40, 90), gear("SomeoneElsesBifocals", 0.6), gear("HardShellBriefcase", 0.45), gear("NoiseCancellingHeadset", 0.32),
      gear("FireworksSurplus", 0.3), gear("ExpiredVisitorLanyard", 0.3), gear("CrownOfMiddleManagement", 0.06),
      # A caster's kit finally has a weapon (2026-12-03): one staff, most often a plain one.
      gear("TrailheadWalkingStaff", 0.45), gear("ThermostatStaffLockedAt62", 0.15), gear("JumperCableStaff", 0.15),
      gear("CommunityGardenStaff", 0.15), gear("OpenOfficeHushfall", 0.05),
      gear("HaloOfMaximumEngagement", 0.02)],
     boons(("ClarityOfPurpose", 0.5), ("SecondOpinion", 0.4), ("SponsorsBlessing", 0.1))),
    ("Healer", "Healer Kit",
     [coin(40, 90), gear("BrandedFleeceVest", 0.55), gear("ClipboardOfImpliedAuthority", 0.55), gear("TenYearServiceRing", 0.35),
      gear("MonogrammedExecutiveFleece", 0.2), gear("DecorativeHardHat", 0.4), gear("WorldsOkayestMug", 0.4),
      gear("ExpiredVisitorLanyard", 0.35)],
     boons(("SecondWind", 0.6), ("ComplimentaryRefill", 0.5), ("SteadyHands", 0.3))),
    ("Ranger", "Ranger Kit",
     [coin(40, 90), gear("ThrowingStarsGiftShop", 0.6), gear("DynamiteBundledSingle", 0.45), gear("PineappleNotTheFruit", 0.35),
      gear("PipeBombHardwareSpecial", 0.3), gear("GoblinBombProbablyStable", 0.25), gear("ExecutiveLetterOpener", 0.4),
      gear("SickleOfRollingDeadlines", 0.25), gear("DemolitionChargeUnion", 0.06)],
     boons(("SteadyHands", 0.5), ("CaffeineDrip", 0.3))),
    ("Warden", "Warden Kit",
     [coin(40, 90), gear("SpearOfAnnualReview", 0.5), gear("MaceOfRegulatoryCompliance", 0.4), gear("GiftShopVikingShield", 0.5),
      gear("HistoricallyInaccurateHelm", 0.4), gear("HighVisibilitySafetyVest", 0.5), gear("FireAxe", 0.4),
      gear("HalberdOfZoningVariance", 0.18), gear("PlateOfLimitedLiability", 0.08)],
     boons(("MinorFortitude", 0.5), ("SecondWind", 0.4))),
    ("Generalist", "Walker Kit",
     [coin(60, 120), gear("RenFaireLongsword", 0.4), gear("ContractorSledgehammer", 0.3), gear("BrandedFleeceVest", 0.4),
      gear("DecorativeHardHat", 0.4), gear("ClipboardOfImpliedAuthority", 0.35), gear("FiveKiloDumbbell", 0.3),
      gear("PineappleNotTheFruit", 0.2), gear("TenYearServiceRing", 0.2)],
     boons(("SecondWind", 0.4), ("SilverTongue", 0.3), ("CaffeineDrip", 0.3))),
]

tbl = unreal.load_asset("/Game/DCC/Items/DT_DCCLootBoxTables")
if not tbl:
    W("[box] table not found")
else:
    cur = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(tbl))
    names = [r.get("Name") for r in cur]
    W(f"[box] existing rows: {names}")
    W(f"[box] sample keys: {list(cur[0].keys())}")
    for name, display, items, bns in ROWS:
        row = {"Name": name, "DisplayName": display, "ItemEntries": items, "BoonEntries": bns}
        cur = [r for r in cur if r.get("Name") != name] + [row]
    ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(tbl, json.dumps(cur))
    after = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(tbl))
    W(f"[box] fill {ok}; rows now {[r.get('Name') for r in after]}")
    tank = [r for r in after if r.get("Name") == "Tank"]
    if tank:
        W(f"[box] Tank items {len(tank[0].get('ItemEntries', []))} boons {len(tank[0].get('BoonEntries', []))}; first gear {tank[0]['ItemEntries'][1]}")
    unreal.EditorAssetLibrary.save_loaded_asset(tbl, False)
    W("[box] saved")
