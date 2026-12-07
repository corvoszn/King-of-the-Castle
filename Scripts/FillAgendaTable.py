import unreal

json_path = r"C:\Users\garym\Murder-at-Midnight\Scripts\AgendaTable.json"
table = unreal.EditorAssetLibrary.load_asset("/Game/AgendaTable")
if table is None:
    raise RuntimeError("AgendaTable asset was not found.")

with open(json_path, "r", encoding="utf-8") as handle:
    payload = handle.read()

row_struct = unreal.load_object(None, "/Script/MurderAtMidnight.MurderAtMidnightAgendaRow")
ok = table.fill_from_json_string(payload, row_struct)
if not ok:
    raise RuntimeError("Agenda table JSON import failed. See the editor log.")

unreal.EditorAssetLibrary.save_asset("/Game/AgendaTable", only_if_is_dirty=False)
unreal.log("Agenda table now has SaltTheStew, EnterLibrary, and Twinkle.")
