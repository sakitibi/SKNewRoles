#include <godot_cpp/godot.hpp>

#include "register_types.h"
#include "config_manager.h"

#include "Blocks/block_registry.h"
#include "Blocks/block_mesh_cache.h"
#include "Blocks/falling_block.h"
#include "Blocks/grass_block.h"

#include "Game/world/chunk/edit/chunk_block_editor.h"
#include "Game/world/chunk/core/chunk_manager.h"
#include "Game/world/chunk/mesh/chunk_mesh_builder.h"
#include "Game/world/cycle/day_night_cycle_manager.h"
#include "Game/world/cycle/indoor/indoor_light_controller.h"
#include "Game/realtime/realtime_broadcaster.h"
#include "Game/realtime/realtime_connection.h"
#include "Game/role_manager.h"
#include "Game/hud_manager.h"
#include "Game/health_component.h"
#include "Game/spectator_component.h"
#include "Game/fall_damage_component.h"
#include "Game/hunger_component.h"
#include "Game/hotbar.h"
#include "Game/combat_registry.h"
#include "Game/victory_manager.h"
#include "Game/oreui_slider.h"

#include "Game/skills/students/fortune_teller/fortune_teller_ft_skill.h"
#include "Game/skills/witch/witch/witch_magic.h"

#include "Lobby/lobby_manager.h"
#include "Lobby/lobby_query_service.h"

#include "Player/player.h"
#include "Player/player_attack.h"
#include "Player/remote_player.h"
#include "Player/skin_painter.h"
#include "Player/skin_edit_scene.h"
#include "Player/player_spawner.h"

#ifndef GDEXTENSION_API_CC
#define GDEXTENSION_API_CC
#endif

using namespace godot;

void initialize_player_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    ClassDB::register_class<SNR2Player>();
    ClassDB::register_class<PlayerSpawner>();
    ClassDB::register_class<PlayerAttack>();
    ClassDB::register_class<BlockRegistry>();
    ClassDB::register_class<BlockMeshCache>();
    ClassDB::register_class<SNR2FallingBlock>();
    ClassDB::register_class<SNR2GrassBlock>();
    ClassDB::register_class<RemotePlayer>();
    ClassDB::register_class<RoleManager>();
    ClassDB::register_class<ConfigManager>();
    ClassDB::register_class<ChunkBlockEditor>();
    ClassDB::register_class<ChunkManager>();
    ClassDB::register_class<ChunkMeshBuilder>();
    ClassDB::register_class<RealtimeBroadcaster>();
    ClassDB::register_class<RealtimeConnection>();
    ClassDB::register_class<HUDManager>();
    ClassDB::register_class<HealthComponent>();
    ClassDB::register_class<SpectatorComponent>();
    ClassDB::register_class<FallDamageComponent>();
    ClassDB::register_class<HungerComponent>();
    ClassDB::register_class<Hotbar>();
    ClassDB::register_class<CombatRegistry>();
    ClassDB::register_class<VictoryManager>();
    ClassDB::register_class<OreUISlider>();
    ClassDB::register_class<DayNightCycleManager>();
    ClassDB::register_class<IndoorLightController>();
    ClassDB::register_class<LobbyManager>();
    ClassDB::register_class<LobbyQueryService>();
    ClassDB::register_class<SkinPainter>();
    ClassDB::register_class<SkinEditScene>();
    ClassDB::register_class<FortuneTellerFTSkill>();
    ClassDB::register_class<WitchMagic>();
}

void uninitialize_player_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    CombatRegistry *registry = CombatRegistry::get_singleton();
    if (registry != nullptr) {
        CombatRegistry::clear_registry();
    }
}

extern "C" {
    GDExtensionBool player_library_init(
        GDExtensionInterfaceGetProcAddress p_get_proc_address,
        const GDExtensionClassLibraryPtr p_library,
        GDExtensionInitialization *r_initialization
    ) {
        godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

        init_obj.register_initializer(initialize_player_module);
        init_obj.register_terminator(uninitialize_player_module);
        init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

        return init_obj.init();
    }
}