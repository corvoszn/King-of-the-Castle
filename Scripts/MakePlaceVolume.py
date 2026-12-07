import unreal

asset_path = "/Game/BP_PlaceVolume"
if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
    unreal.log("BP_PlaceVolume already exists.")
else:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("ParentClass", unreal.MurderAtMidnightPlaceVolume)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    blueprint = tools.create_asset("BP_PlaceVolume", "/Game", unreal.Blueprint, factory)
    if blueprint is None:
        raise RuntimeError("Could not create BP_PlaceVolume.")
    generated = blueprint.generated_class()
    defaults = unreal.get_default_object(generated)
    defaults.set_editor_property("PlaceId", "StewPot")
    unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log("Created BP_PlaceVolume with Place Id StewPot.")
