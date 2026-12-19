#include "block_registry.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/variant.hpp>

using namespace godot;

BlockRegistry::BlockRegistry() {}
BlockRegistry::~BlockRegistry() {}

void BlockRegistry::_bind_methods() {
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("register_block", "block_id", "scene_path"), &BlockRegistry::register_block);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("set_block_scene_map", "map"), &BlockRegistry::set_block_scene_map);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("get_block_scene_map"), &BlockRegistry::get_block_scene_map_dict);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("clear_block_map"), &BlockRegistry::clear_block_map);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("has_block", "block_id"), &BlockRegistry::has_block);
}

HashMap<String, String>& BlockRegistry::mutable_map() {
    static HashMap<String, String> map;
    return map;
}

void BlockRegistry::populate_default_blocks(HashMap<String, String> &map) {
    const String base_path = "res://Scenes/Prefabs/Blocks/";
    const String ns = "minecraft:";

    map[vformat("%sgrass_block", ns)]              = vformat("%sGrassBlock.tscn", base_path);
    map[vformat("%sdirt", ns)]                     = vformat("%sDirt.tscn", base_path);
    map[vformat("%scoarse_dirt", ns)]              = vformat("%sCoarseDirt.tscn", base_path);
    map[vformat("%sdirt_path", ns)]                = vformat("%sDirtPath.tscn", base_path);
    map[vformat("%ssand", ns)]                     = vformat("%sSand.tscn", base_path);
    map[vformat("%sgravel", ns)]                   = vformat("%sGravel.tscn", base_path);
    map[vformat("%smoss_block", ns)]               = vformat("%sMossBlock.tscn", base_path);

    map[vformat("%sstone", ns)]                    = vformat("%sStone/Stone.tscn", base_path);
    map[vformat("%scobblestone", ns)]              = vformat("%sStone/Cobblestone.tscn", base_path);
    map[vformat("%smossy_cobblestone", ns)]        = vformat("%sStone/MossyCobblestone.tscn", base_path);
    map[vformat("%sstone_bricks", ns)]             = vformat("%sStone/StoneBricks.tscn", base_path);
    map[vformat("%sstone_brick_stairs", ns)]       = vformat("%sStone/StoneBrickStairs.tscn", base_path);
    map[vformat("%smossy_stone_bricks", ns)]       = vformat("%sStone/MossyStoneBricks.tscn", base_path);
    map[vformat("%smossy_stone_brick_stairs", ns)] = vformat("%sStone/MossyStoneBrickStairs.tscn", base_path);
    map[vformat("%sdeepslate", ns)]                = vformat("%sStone/Deepslate.tscn", base_path);
    map[vformat("%sbedrock", ns)]                  = vformat("%sStone/Bedrock.tscn", base_path);
    map[vformat("%sandsite", ns)]                  = vformat("%sStone/Andsite.tscn", base_path);
    map[vformat("%sdiorite", ns)]                  = vformat("%sStone/Diorite.tscn", base_path);
    map[vformat("%sgranite", ns)]                  = vformat("%sStone/Granite.tscn", base_path);
    map[vformat("%scalcite", ns)]                  = vformat("%sStone/Calcite.tscn", base_path);
    map[vformat("%ssmooth_basalt", ns)]            = vformat("%sStone/SmoothBasalt.tscn", base_path);

    map[vformat("%soak_planks", ns)]               = vformat("%sWood/Planks/OakPlanks.tscn", base_path);
    map[vformat("%sbirch_planks", ns)]             = vformat("%sWood/Planks/BirchPlanks.tscn", base_path);
    map[vformat("%sspruce_planks", ns)]            = vformat("%sWood/Planks/SprucePlanks.tscn", base_path);
    map[vformat("%sacacia_planks", ns)]            = vformat("%sWood/Planks/AcaciaPlanks.tscn", base_path);
    map[vformat("%sjungle_planks", ns)]            = vformat("%sWood/Planks/JunglePlanks.tscn", base_path);
    map[vformat("%sdark_oak_planks", ns)]          = vformat("%sWood/Planks/DarkOakPlanks.tscn", base_path);
    map[vformat("%scrimson_planks", ns)]           = vformat("%sWood/Planks/CrimsonPlanks.tscn", base_path);
    map[vformat("%swarped_planks", ns)]            = vformat("%sWood/Planks/WarpedPlanks.tscn", base_path);
    map[vformat("%smangrove_planks", ns)]          = vformat("%sWood/Planks/MangrovePlanks.tscn", base_path);
    map[vformat("%scherry_planks", ns)]            = vformat("%sWood/Planks/CherryPlanks.tscn", base_path);
    map[vformat("%sbamboo_planks", ns)]            = vformat("%sWood/Planks/BambooPlanks.tscn", base_path);
    map[vformat("%sbamboo_mosaic", ns)]            = vformat("%sWood/Planks/BambooMosaic.tscn", base_path);
    map[vformat("%spale_oak_planks", ns)]          = vformat("%sWood/Planks/PaleOakPlanks.tscn", base_path);

    map[vformat("%soak_log", ns)]                  = vformat("%sWood/Log/OakLog.tscn", base_path);
    map[vformat("%sbirch_log", ns)]                = vformat("%sWood/Log/BirchLog.tscn", base_path);
    map[vformat("%sspruce_log", ns)]               = vformat("%sWood/Log/SpruceLog.tscn", base_path);
    map[vformat("%sacacia_log", ns)]               = vformat("%sWood/Log/AcaciaLog.tscn", base_path);
    map[vformat("%sjungle_log", ns)]               = vformat("%sWood/Log/JungleLog.tscn", base_path);
    map[vformat("%sdark_oak_log", ns)]             = vformat("%sWood/Log/DarkOakLog.tscn", base_path);
    map[vformat("%scrimson_stem", ns)]             = vformat("%sWood/Log/CrimsonStem.tscn", base_path);
    map[vformat("%swarped_stem", ns)]              = vformat("%sWood/Log/WarpedStem.tscn", base_path);
    map[vformat("%smangrove_log", ns)]             = vformat("%sWood/Log/MangroveLog.tscn", base_path);
    map[vformat("%scherry_log", ns)]               = vformat("%sWood/Log/CherryLog.tscn", base_path);
    map[vformat("%sbamboo_block", ns)]             = vformat("%sWood/Log/BambooBlock.tscn", base_path);
    map[vformat("%spale_oak_log", ns)]             = vformat("%sWood/Log/PaleOakLog.tscn", base_path);

    map[vformat("%scoal_ore", ns)]                 = vformat("%sOre/CoalOre.tscn", base_path);
    map[vformat("%scopper_ore", ns)]               = vformat("%sOre/CopperOre.tscn", base_path);
    map[vformat("%siron_ore", ns)]                 = vformat("%sOre/IronOre.tscn", base_path);
    map[vformat("%sgold_ore", ns)]                 = vformat("%sOre/GoldOre.tscn", base_path);
    map[vformat("%scoal_block", ns)]               = vformat("%sOre/CoalBlock.tscn", base_path);
    map[vformat("%scopper_block", ns)]             = vformat("%sOre/CopperBlock.tscn", base_path);
    map[vformat("%siron_block", ns)]               = vformat("%sOre/IronBlock.tscn", base_path);
    map[vformat("%sgold_block", ns)]               = vformat("%sOre/GoldBlock.tscn", base_path);
    map[vformat("%samethyst_block", ns)]           = vformat("%sOre/AmethystBlock.tscn", base_path);
}

const HashMap<String, String>& BlockRegistry::get_block_scene_map() {
    HashMap<String, String> &map = mutable_map();
    if (map.is_empty()) {
        populate_default_blocks(map);
    }
    return map;
}

void BlockRegistry::register_block(const String &block_id, const String &scene_path) {
    HashMap<String, String> &map = mutable_map();
    if (map.is_empty()) {
        populate_default_blocks(map);
    }
    map[block_id] = scene_path;
}

void BlockRegistry::set_block_scene_map(const Dictionary &p_map) {
    HashMap<String, String> &map = mutable_map();
    map.clear();
    Array keys = p_map.keys();
    for (int i = 0; i < keys.size(); ++i) {
        String key = keys[i];
        String val = p_map[key];
        map[key] = val;
    }
}

Dictionary BlockRegistry::get_block_scene_map_dict() {
    const HashMap<String, String> &map = get_block_scene_map();
    Dictionary dict;
    for (const auto &E : map) {
        dict[E.key] = E.value;
    }
    return dict;
}

void BlockRegistry::clear_block_map() {
    mutable_map().clear();
}

bool BlockRegistry::has_block(const String &block_id) {
    const HashMap<String, String> &map = get_block_scene_map();
    return map.has(block_id);
}