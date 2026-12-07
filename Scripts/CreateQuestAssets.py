import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
unreal.EditorAssetLibrary.make_directory("/Game/Quests")


def load_or_create(name, asset_class):
    path = f"/Game/Quests/{name}"
    existing = unreal.EditorAssetLibrary.load_asset(path)
    if existing:
        return existing
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", asset_class)
    return tools.create_asset(name, "/Game/Quests", asset_class, factory)


def condition(kind, item_id=""):
    entry = unreal.MurderAtMidnightAgendaCondition()
    entry.set_editor_property("kind", kind)
    if item_id:
        entry.set_editor_property("item_id", item_id)
    return entry


def quest(name, asset_class, title, body, item_id, hint):
    asset = load_or_create(name, asset_class)
    asset.set_editor_property("title", title)
    asset.set_editor_property("body", body)
    asset.set_editor_property("policy", unreal.MurderAtMidnightAgendaPolicy.ANY)
    asset.set_editor_property("conditions", [
        condition(unreal.MurderAtMidnightAgendaConditionKind.ACQUIRE_ITEM, item_id)
    ])
    asset.set_editor_property("hint", hint)
    return asset


egg = quest(
    "DA_FindTheGoldenEgg",
    unreal.MurderAtMidnightGrandQuest,
    "Find the Golden Egg",
    "A valuable golden egg is hidden somewhere in the manor.",
    "GoldenEgg",
    "Someone in the house has written down where it is.",
)
journal = quest(
    "DA_LandlordsJournal",
    unreal.MurderAtMidnightClueQuest,
    "The Landlord's Journal",
    "Find the landlord's journal.",
    "LandlordJournal",
    "It is a book, not a person.",
)
old_key = quest(
    "DA_KeyToThePast",
    unreal.MurderAtMidnightClueQuest,
    "A Key to the Past",
    "Find the old key.",
    "OldKey",
    "It is older than the locks on the guest rooms.",
)


def clue(asset, reward, phase):
    entry = unreal.MurderAtMidnightScenarioClue()
    entry.set_editor_property("clue", asset)
    entry.set_editor_property("reward", reward)
    entry.set_editor_property("available_at", phase)
    return entry


def placement(placement_id, note):
    entry = unreal.MurderAtMidnightPlacementOption()
    entry.set_editor_property("placement_id", placement_id)
    entry.set_editor_property("note", note)
    return entry


def scenario(name, display_name, placement_id, journal_reward, key_reward):
    asset = load_or_create(name, unreal.MurderAtMidnightScenarioProfile)
    asset.set_editor_property("display_name", display_name)
    asset.set_editor_property("grand_quest", egg)
    asset.set_editor_property("placements", [placement(placement_id, display_name)])
    asset.set_editor_property("clues", [
        clue(journal, journal_reward, unreal.MurderAtMidnightPhase.ARRIVAL),
        clue(old_key, key_reward, unreal.MurderAtMidnightPhase.DINNER),
    ])
    asset.set_editor_property("weight", 1)
    unreal.EditorAssetLibrary.save_asset(asset.get_path_name(), only_if_is_dirty=False)


scenario(
    "DA_StudyMystery",
    "The Study Mystery",
    "Study",
    "The egg is hidden in the study.",
    "The old key opens the study box.",
)
scenario(
    "DA_GardenSecret",
    "The Garden Secret",
    "Garden",
    "The egg is hidden in the garden.",
    "The old key opens the garden gate.",
)
scenario(
    "DA_AtticMystery",
    "The Attic Mystery",
    "Attic",
    "The egg is hidden in the attic.",
    "The old key opens the attic chest.",
)

for asset in (egg, journal, old_key):
    unreal.EditorAssetLibrary.save_asset(asset.get_path_name(), only_if_is_dirty=False)

unreal.log("Quest assets are in /Game/Quests.")
