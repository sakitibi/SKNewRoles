#include "chunk_veritier.h"
#include <chrono>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void ChunkVeritier::verity_initial_collisions(
    const HashMap<Vector2i, HashMap<String, Vector<Vector3>>> &chunk_block_data_map
) {
    auto start_time = std::chrono::high_resolution_clock::now();

    UtilityFunctions::print("[ChunkManager Verification] --- Block Data & Collision Source Verification ---");

    uint32_t total_chunks = chunk_block_data_map.size();
    uint32_t total_blocks = 0;

    for (const auto &E : chunk_block_data_map) {
        const HashMap<String, Vector<Vector3>> &block_map = E.value;
        for (const auto &subE : block_map) {
            total_blocks += static_cast<uint32_t>(subE.value.size());
        }
    }

    UtilityFunctions::print(vformat("[ChunkManager Verification] Loaded chunks count: %d", total_chunks));
    UtilityFunctions::print(vformat("[ChunkManager Verification] Total registered block positions: %d", total_blocks));

    if (total_blocks == 0) {
        UtilityFunctions::printerr("[ChunkManager ERROR] There are zero block data positions! Collision generation will fail because no blocks were parsed!");
    } else {
        UtilityFunctions::print("[ChunkManager Verification] SUCCESS: Block data exists and is ready for collision generation.");
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat("Chunk data verification time: %d ms", static_cast<int>(duration_ms)));
}