#include "block_registry.h"
#include <godot_cpp/variant/variant.hpp>

using namespace godot;

HashMap<String, String> BlockRegistry::block_scene_map;

BlockRegistry::BlockRegistry() {}
BlockRegistry::~BlockRegistry() {}

void BlockRegistry::_bind_methods() {
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("register_block", "block_id", "scene_path"), &BlockRegistry::register_block);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("set_block_scene_map", "map"), &BlockRegistry::set_block_scene_map);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("get_block_scene_map"), &BlockRegistry::get_block_scene_map_dict);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("clear_block_map"), &BlockRegistry::clear_block_map);
    ClassDB::bind_static_method("BlockRegistry", D_METHOD("has_block", "block_id"), &BlockRegistry::has_block);
}

const HashMap<String, String>& BlockRegistry::get_block_scene_map() {
    if (block_scene_map.is_empty()) {
        block_scene_map[vformat("%sgrass_block", MINECRAFT_NAMESPACE)]         = vformat("%sGrassBlock.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdirt", MINECRAFT_NAMESPACE)]                = vformat("%sDirt.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%scoarse_dirt", MINECRAFT_NAMESPACE)]         = vformat("%sCoarseDirt.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdirt_path", MINECRAFT_NAMESPACE)]           = vformat("%sDirtPath.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%ssand", MINECRAFT_NAMESPACE)]                = vformat("%sSand.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sgravel", MINECRAFT_NAMESPACE)]              = vformat("%sGravel.tscn", BLOCK_BASE_PATH);

        block_scene_map[vformat("%sstone", MINECRAFT_NAMESPACE)]               = vformat("%sStone/Stone.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sstone_bricks", MINECRAFT_NAMESPACE)]        = vformat("%sStone/StoneBricks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sstone_brick_stairs", MINECRAFT_NAMESPACE)]  = vformat("%sStone/StoneBrickStairs.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdeepslate", MINECRAFT_NAMESPACE)]           = vformat("%sStone/Deepslate.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sbedrock", MINECRAFT_NAMESPACE)]             = vformat("%sStone/Bedrock.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sandsite", MINECRAFT_NAMESPACE)]             = vformat("%sStone/Andsite.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdiorite", MINECRAFT_NAMESPACE)]             = vformat("%sStone/Diorite.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sgranite", MINECRAFT_NAMESPACE)]             = vformat("%sStone/Granite.tscn", BLOCK_BASE_PATH);

        block_scene_map[vformat("%soak_planks", MINECRAFT_NAMESPACE)]          = vformat("%sWood/Planks/OakPlanks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sbirch_planks", MINECRAFT_NAMESPACE)]        = vformat("%sWood/Planks/BirchPlanks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sspruce_planks", MINECRAFT_NAMESPACE)]       = vformat("%sWood/Planks/SprucePlanks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sacacia_planks", MINECRAFT_NAMESPACE)]       = vformat("%sWood/Planks/AcaciaPlanks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sjungle_planks", MINECRAFT_NAMESPACE)]       = vformat("%sWood/Planks/JunglePlanks.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdark_oak_planks", MINECRAFT_NAMESPACE)]     = vformat("%sWood/Planks/DarkOakPlanks.tscn", BLOCK_BASE_PATH);

        block_scene_map[vformat("%soak_log", MINECRAFT_NAMESPACE)]             = vformat("%sWood/Log/OakLog.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sbirch_log", MINECRAFT_NAMESPACE)]           = vformat("%sWood/Log/BirchLog.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sspruce_log", MINECRAFT_NAMESPACE)]          = vformat("%sWood/Log/SpruceLog.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sacacia_log", MINECRAFT_NAMESPACE)]          = vformat("%sWood/Log/AcaciaLog.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sjungle_log", MINECRAFT_NAMESPACE)]          = vformat("%sWood/Log/JungleLog.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sdark_oak_log", MINECRAFT_NAMESPACE)]        = vformat("%sWood/Log/DarkOakLog.tscn", BLOCK_BASE_PATH);

        block_scene_map[vformat("%scoal_ore", MINECRAFT_NAMESPACE)]            = vformat("%sOre/CoalOre.tscn", BLOCK_BASE_PATH);
        block_scene_map[vformat("%sgold_block", MINECRAFT_NAMESPACE)]          = vformat("%sOre/GoldBlock.tscn", BLOCK_BASE_PATH);
    }
    return block_scene_map;
}

void BlockRegistry::register_block(const String &block_id, const String &scene_path) {
    get_block_scene_map();
    block_scene_map[block_id] = scene_path;
}

void BlockRegistry::set_block_scene_map(const Dictionary &p_map) {
    block_scene_map.clear();
    Array keys = p_map.keys();
    for (int i = 0; i < keys.size(); ++i) {
        String key = keys[i];
        String val = p_map[key];
        block_scene_map[key] = val;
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
    block_scene_map.clear();
}

bool BlockRegistry::has_block(const String &block_id) {
    const HashMap<String, String> &map = get_block_scene_map();
    return map.has(block_id);
}