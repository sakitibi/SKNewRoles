#include "chunk_loader.h"
#include "chunk_loader_gpu.h"
#include "../builders/chunk_node_applier.h"
#include "../collision/chunk_collision_builder.h"
#include "../../nbt/mca_parser.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <chrono>
#include <cmath>
#include <mutex>

using namespace godot;

bool ChunkLoader::is_stair_block_type(const String &block_type) {
    return block_type.to_lower().contains("stair");
}

bool ChunkLoader::is_gpu_compute_available() {
    return ChunkLoaderGpu::is_gpu_compute_available();
}

void ChunkLoader::load_chunk_collision_cpu(ChunkLoadData *data) {
    if (!data) return;

    Dictionary chunk_data = MCAParser::parse_chunk(data->region_folder_path, data->coord.x, data->coord.y);
    if (chunk_data.is_empty()) {
        data->categorized_positions.clear();
        data->block_biomes.clear();
        data->has_data = true;
        return;
    }

    HashMap<String, Vector<Vector3>> raw_positions = ChunkMeshBuilder::parse_chunk_positions(chunk_data);

    HashMap<String, Vector<Vector3>> filtered_positions;
    HashMap<Vector3, String> block_biomes;

    Array sections;
    if (chunk_data.has("sections")) {
        sections = chunk_data["sections"];
    }
    const int origin_x = chunk_data.has("_8x8_origin_x")
        ? static_cast<int>(chunk_data["_8x8_origin_x"])
        : 0;
    const int origin_z = chunk_data.has("_8x8_origin_z")
        ? static_cast<int>(chunk_data["_8x8_origin_z"])
        : 0;

    for (uint32_t i = 0; i < static_cast<uint32_t>(sections.size()); ++i) {
        Dictionary section = sections[i];
        if (!section.has("Y") && !section.has("y")) continue;

        int section_y = section.has("Y") ? static_cast<int>(section["Y"]) : static_cast<int>(section["y"]);
        if (section_y > 127) section_y -= 256; // 負のセクション座標対応

        if (section.has("biomes") || section.has("Biomes")) {
            Dictionary biomes_dict = section.has("biomes") ? section["biomes"] : section["Biomes"];

            if (biomes_dict.has("palette") || biomes_dict.has("Palette")) {
                Array biome_palette = biomes_dict.has("palette") ? biomes_dict["palette"] : biomes_dict["Palette"];
                PackedInt64Array biome_data_array;

                if (biomes_dict.has("data")) {
                    biome_data_array = biomes_dict["data"];
                } else if (biomes_dict.has("Data")) {
                    biome_data_array = biomes_dict["Data"];
                }

                for (int y = 0; y < 16; ++y) {
                    for (int z = origin_z; z < origin_z + 8; ++z) {
                        for (int x = origin_x; x < origin_x + 8; ++x) {
                            int bx = x / 4;
                            int by = y / 4;
                            int bz = z / 4;
                            int b_idx = by * 16 + bz * 4 + bx;

                            int palette_idx = 0;
                            if (!biome_data_array.is_empty() && b_idx >= 0 && b_idx < biome_data_array.size()) {
                                palette_idx = static_cast<int>(biome_data_array[b_idx]);
                            }

                            if (palette_idx >= 0 && palette_idx < biome_palette.size()) {
                                Dictionary b_entry = biome_palette[palette_idx];
                                String biome_name = b_entry.get("Name", b_entry.get("name", "minecraft:plains"));

                                float world_y = static_cast<float>(section_y * 16 + y);
                                Vector3 block_pos(
                                    static_cast<float>(x - origin_x),
                                    world_y,
                                    static_cast<float>(z - origin_z)
                                );

                                // ブロック位置ごとにバイオームを紐付け
                                block_biomes[block_pos] = biome_name;
                            }
                        }
                    }
                }
            }
        }
    }

    uint32_t total_filtered_blocks = 0;
    for (const KeyValue<String, Vector<Vector3>> &entry : raw_positions) {
        String block_type = entry.key;
        const Vector<Vector3> &pos_list = entry.value;
        uint32_t size = pos_list.size();

        if (size == 0) continue;

        Vector<Vector3> valid_positions;
        valid_positions.resize(size);
        uint32_t valid_count = 0;

        for (uint32_t i = 0; i < size; ++i) {
            const Vector3 &block_pos = pos_list[i];
            float world_y = data->base_y_position + block_pos.y;

            if (world_y >= data->min_height && world_y <= data->max_height) {
                valid_positions.set(valid_count++, block_pos);
            }
        }

        if (valid_count > 0) {
            valid_positions.resize(valid_count);
            filtered_positions[block_type] = valid_positions;
            total_filtered_blocks += valid_count;
        }
    }

    data->categorized_positions = filtered_positions;
    data->block_biomes = block_biomes;

    const int chunk_origin_x = static_cast<int>(std::round(data->coord.x * data->chunk_size));
    const int chunk_origin_y = static_cast<int>(std::round(data->base_y_position));
    const int chunk_origin_z = static_cast<int>(std::round(data->coord.y * data->chunk_size));

    if (data->world_stair_blocks && data->stair_mutex) {
        std::lock_guard<std::mutex> lock(*data->stair_mutex);
        for (const KeyValue<String, Vector<Vector3>> &entry : filtered_positions) {
            if (!is_stair_block_type(entry.key)) continue;

            const Vector<Vector3> &pos_list = entry.value;
            for (uint32_t i = 0; i < static_cast<uint32_t>(pos_list.size()); ++i) {
                const Vector3 &p = pos_list[i];
                int wx = chunk_origin_x + static_cast<int>(std::round(p.x));
                int wy = chunk_origin_y + static_cast<int>(std::round(p.y));
                int wz = chunk_origin_z + static_cast<int>(std::round(p.z));
                data->world_stair_blocks->insert(Vector3i(wx, wy, wz));
            }
        }
    }

    data->collision_faces = ChunkCollisionBuilder::build_collision_faces(data->categorized_positions);
    data->has_data = true;

    UtilityFunctions::print(vformat("[ChunkLoader] Coord (%d, %d) parsed block types: %d, total blocks: %d, biomes count: %d",
        data->coord.x, data->coord.y, data->categorized_positions.size(), total_filtered_blocks, data->block_biomes.size()));
}

void ChunkLoader::build_chunk_mesh_cpu(ChunkLoadData *data) {
    if (!data || !data->has_data) return;

    const Vector3i chunk_origin(
        static_cast<int>(std::round(data->coord.x * data->chunk_size)),
        static_cast<int>(std::round(data->base_y_position)),
        static_cast<int>(std::round(data->coord.y * data->chunk_size))
    );
    const int chunk_size_int = static_cast<int>(std::round(data->chunk_size));
    data->built_data = ChunkMeshBuilder::build_chunk_data_cpu(
        data->categorized_positions,
        chunk_origin,
        chunk_size_int,
        data->world_stair_blocks,
        data->stair_mutex,
        {},
        0u,
        false
    );
}

void ChunkLoader::async_load_collision_worker(void *p_userdata) {
    auto start_time = std::chrono::high_resolution_clock::now();

    ChunkLoadData *data = static_cast<ChunkLoadData *>(p_userdata);
    if (!data) return;

    load_chunk_collision_cpu(data);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat("Chunk collision preparation time: %d ms", (int)duration_ms));
}

void ChunkLoader::async_build_mesh_worker(void *p_userdata) {
    ChunkLoadData *data = static_cast<ChunkLoadData *>(p_userdata);
    if (!data) return;

    build_chunk_mesh_cpu(data);
}

Node3D *ChunkLoader::create_collision_chunk_node(
    const Vector2i &coord,
    float chunk_size,
    const PackedVector3Array &collision_faces
) {
    Node3D *chunk_node = memnew(Node3D);
    chunk_node->set_name(vformat("Chunk_%d_%d", coord.x, coord.y));

    Vector3 pos(coord.x * chunk_size, 0.0f, coord.y * chunk_size);
    chunk_node->set_position(pos);

    ChunkNodeApplier::apply_collision_data_to_node(chunk_node, collision_faces);
    return chunk_node;
}

void ChunkLoader::apply_chunk_mesh_to_node(Node3D *chunk_node, const PureChunkData &built_data) {
    ChunkNodeApplier::apply_mesh_data_to_node(chunk_node, built_data);
}