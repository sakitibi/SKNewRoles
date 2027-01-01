cmake_minimum_required(VERSION 3.16)

# プロジェクト名を設定
project(godot_player_extension)

# C++の標準規格をC++20に設定
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(GODOTCPP_API_VERSION "4.8" CACHE STRING "Godot API version")

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")

if(APPLE AND NOT CMAKE_OSX_SYSROOT)
    execute_process(
        COMMAND xcrun --show-sdk-path
        OUTPUT_VARIABLE CMAKE_OSX_SYSROOT
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()

include(FetchContent)
FetchContent_Declare(
    godot-cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(godot-cpp)

set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    zlib
    GIT_REPOSITORY https://github.com/madler/zlib.git
    GIT_TAG        v1.4
)
FetchContent_MakeAvailable(zlib)

if(NOT TARGET ZLIB::ZLIB)
    if(TARGET zlibstatic)
        add_library(ZLIB::ZLIB ALIAS zlibstatic)
    elseif(TARGET zlib)
        add_library(ZLIB::ZLIB ALIAS zlib)
    endif()
endif()

# コンパイル対象となる C++ ソースファイル
set(SOURCES
    src/register_types.cpp
    src/config_manager.cpp
    src/Blocks/falling_block.cpp
    src/Blocks/grass_block.cpp
    src/Blocks/block_registry.cpp
    src/Blocks/block_mesh_cache.cpp
    src/Game/world/cube_mesh_utils.cpp
    src/Game/world/chunk/core/chunk_manager.cpp
    src/Game/world/chunk/core/chunk_updater.cpp
    src/Game/world/chunk/core/player_finder.cpp
    src/Game/world/chunk/edit/chunk_block_editor.cpp
    src/Game/world/chunk/edit/chunk_override_store.cpp
    src/Game/world/chunk/edit/chunk_range_replacer.cpp
    src/Game/world/chunk/edit/chunk_spawner.cpp
    src/Game/world/chunk/edit/chunk_stair_sync.cpp
    src/Game/world/chunk/mesh/chunk_async_mesh_coordinator.cpp
    src/Game/world/chunk/mesh/chunk_neighbor_collector.cpp
    src/Game/world/chunk/collision/block_collision_shape.cpp
    src/Game/world/chunk/collision/chunk_collision_builder.cpp
    src/Game/world/chunk/collision/chunk_veritier.cpp
    src/Game/world/chunk/lighting/chunk_light_sync.cpp
    src/Game/world/chunk/loader/chunk_loader.cpp
    src/Game/world/chunk/loader/chunk_loader_gpu.cpp
    src/Game/world/chunk/loader/chunk_async_load_pipeline.cpp
    src/Game/world/chunk/mesh/chunk_mesh_builder.cpp
    src/Game/world/chunk/mesh/chunk_mesh_rebuilder.cpp
    src/Game/world/chunk/mesh/chunk_native_mesh_builder.cpp
    src/Game/world/chunk/query/chunk_biome_query.cpp
    src/Game/world/chunk/query/chunk_block_query.cpp
    src/Game/world/chunk/queue/chunk_build_queue.cpp
    src/Game/world/chunk/queue/chunk_queue_processor.cpp
    src/Game/world/chunk/builders/chunk_data_parser.cpp
    src/Game/world/chunk/builders/chunk_node_applier.cpp
    src/Game/world/chunk/builders/chunk_biome_parser.cpp
    src/Game/world/chunk/builders/greedy_slice_collector.cpp
    src/Game/world/chunk/builders/chunk_mesh_cpu_builder.cpp
    src/Game/world/chunk/builders/mesh/native_greedy_mesher.cpp
    src/Game/world/chunk/builders/mesh/chunk_mesh_builder_new.cpp
    src/Game/world/chunk/builders/mesh/chunk_mesh_worker_runner.cpp
    src/Game/world/chunk/builders/mesh/chunk_mesh_processor.cpp
    src/Game/world/chunk/builders/stairs/stair_mesh_builder.cpp
    src/Game/world/chunk/builders/stairs/stair_surface_emitter.cpp
    src/Game/world/chunk/builders/surfaces/block_surface_emitter.cpp
    src/Game/world/chunk/builders/surfaces/native_surface_layout.cpp
    src/Game/world/chunk/builders/surfaces/surface_quad_appender.cpp
    src/Game/world/chunk/builders/gpu/chunk_gpu_buffer_packer.cpp
    src/Game/world/chunk/builders/gpu/chunk_categorized_converter.cpp
    src/Game/world/chunk/builders/gpu/chunk_gpu_compute_helper.cpp
    src/Game/world/chunk/builders/gpu/flat_chunk_buffer.cpp
    src/Game/world/chunk/builders/gpu/chunk_mesh_gpu_builder.cpp
    src/Game/world/chunk/builders/gpu/chunk_occupancy_hash_builder.cpp
    src/Game/world/chunk/builders/gpu/gpu_chunk_surface_assembler.cpp
    src/Game/world/chunk/builders/gpu/face_cull/chunk_face_cull_buffer_set.cpp
    src/Game/world/chunk/builders/gpu/face_cull/chunk_face_cull_compute_runner.cpp
    src/Game/world/chunk/builders/gpu/face_cull/chunk_face_cull_dispatcher.cpp
    src/Game/world/chunk/builders/gpu/face_cull/chunk_face_cull_mesh_unpacker.cpp
    src/Game/world/chunk/builders/gpu/face_cull/chunk_face_cull_shader_loader.cpp
    src/Game/world/chunk/builders/gpu/processing/native_block_classifier.cpp
    src/Game/world/chunk/builders/gpu/skylight/gpu_chunk_skylight_builder.cpp
    src/Game/world/chunk/builders/gpu/skylight/chunk_skylight_context_builder.cpp
    src/Game/world/nbt/mca_parser.cpp
    src/Game/world/nbt/nbt_types.cpp
    src/Game/world/nbt/nbt_reader.cpp
    src/Game/world/cycle/day_night_cycle_manager.cpp
    src/Game/world/cycle/day_night_cycle_state.cpp
    src/Game/world/cycle/day_night_visual_controller.cpp
    src/Game/world/cycle/indoor/indoor_light_controller.cpp
    src/Game/world/cycle/indoor/indoor_light_debug_logger.cpp
    src/Game/world/cycle/indoor/indoor_light_tint_applier.cpp
    src/Game/world/cycle/indoor/indoor_light_world_helper.cpp
    src/Game/world/cycle/skylight/skylight_dirty_tracker.cpp
    src/Game/world/cycle/skylight/skylight_grid_bounds.cpp
    src/Game/world/cycle/skylight/skylight_propagator.cpp
    src/Game/world/cycle/skylight/skylight_grid.cpp
    src/Game/realtime/realtime_broadcaster.cpp
    src/Game/realtime/realtime_connection.cpp
    src/Game/realtime/realtime_packet_builder.cpp
    src/Game/role_manager.cpp
    src/Game/hud_manager.cpp
    src/Game/health_component.cpp
    src/Game/spectator_component.cpp
    src/Game/fall_damage_component.cpp
    src/Game/hunger_component.cpp
    src/Game/hotbar.cpp
    src/Game/combat_registry.cpp
    src/Game/victory_manager.cpp
    src/Game/oreui_slider.cpp
    src/Game/skills/students/fortune_teller/fortune_teller_ft_skill.cpp
    src/Game/skills/witch/witch/witch_magic.cpp
    src/Lobby/lobby_manager.cpp
    src/Lobby/lobby_query_service.cpp
    src/Player/player.cpp
    src/Player/player_skin.cpp
    src/Player/player_movement.cpp
    src/Player/player_attack.cpp
    src/Player/player_camera.cpp
    src/Player/remote_player.cpp
    src/Player/skin_edit_logic.cpp
    src/Player/skin_edit_scene.cpp
    src/Player/skin_painter.cpp
    src/Player/player_spawner.cpp
)

# 共有ライブラリとしてビルド
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if(SUPABASE_URL AND NOT "${SUPABASE_URL}" STREQUAL "")
    target_compile_definitions(${PROJECT_NAME} PRIVATE "DEFAULT_SUPABASE_URL=\"${SUPABASE_URL}\"")
endif()

if(SUPABASE_ANON_KEY AND NOT "${SUPABASE_ANON_KEY}" STREQUAL "")
    target_compile_definitions(${PROJECT_NAME} PRIVATE "DEFAULT_SUPABASE_ANON_KEY=\"${SUPABASE_ANON_KEY}\"")
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE godot::cpp ZLIB::ZLIB)

target_include_directories(${PROJECT_NAME} PRIVATE src)