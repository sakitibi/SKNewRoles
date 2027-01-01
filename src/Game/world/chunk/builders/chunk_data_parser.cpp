#include "chunk_data_parser.h"
#include "../../../../Blocks/block_registry.h"
#include <godot_cpp/variant/array.hpp>
#include <algorithm>

using namespace godot;

bool ChunkDataParser::is_stair_block_name(const String &block_name) {
    return block_name.to_lower().contains("stair");
}

String ChunkDataParser::build_stair_category_key(const String &block_name, const Dictionary &b_entry) {
    if (!b_entry.has("Properties")) {
        return block_name;
    }

    Dictionary props = b_entry["Properties"];
    String facing = props.has("facing") ? String(props["facing"]).to_lower() : "";
    String half = props.has("half") ? String(props["half"]).to_lower() : "";

    String prop_part = "";
    if (facing == "north" || facing == "south" || facing == "east" || facing == "west") {
        prop_part += vformat("facing=%s", facing);
    }
    if (half == "top" || half == "bottom") {
        if (!prop_part.is_empty()) {
            prop_part += ",";
        }
        prop_part += vformat("half=%s", half);
    }

    if (prop_part.is_empty()) {
        return block_name;
    }
    return vformat("%s[%s]", block_name, prop_part);
}

int ChunkDataParser::get_palette_index(const PackedInt64Array &data, int palette_size, int x, int y, int z) {
    if (palette_size <= 1) return 0;

    int bits_per_entry = 4;
    while ((1 << bits_per_entry) < palette_size) {
        bits_per_entry++;
    }

    int block_index = y * 256 + z * 16 + x;
    int entries_per_long = 64 / bits_per_entry;
    
    int long_index = block_index / entries_per_long;
    int bit_offset = (block_index % entries_per_long) * bits_per_entry;

    if (long_index < 0 || long_index >= data.size()) return 0;

    uint64_t raw_long = static_cast<uint64_t>(data[long_index]);
    uint64_t mask = (1ULL << bits_per_entry) - 1;
    return static_cast<int>((raw_long >> bit_offset) & mask);
}

HashMap<String, Vector<Vector3>> ChunkDataParser::parse_chunk_positions(
    const Dictionary &chunk_data,
    int min_section_y,
    int max_section_y
) {
    HashMap<String, Vector<Vector3>> categorized_positions;
    if (!chunk_data.has("sections")) return categorized_positions;

    Array sections = chunk_data["sections"];
    const int origin_x = chunk_data.has("_8x8_origin_x")
        ? static_cast<int>(chunk_data["_8x8_origin_x"])
        : 0;
    const int origin_z = chunk_data.has("_8x8_origin_z")
        ? static_cast<int>(chunk_data["_8x8_origin_z"])
        : 0;

    for (int i = 0; i < sections.size(); ++i) {
        Dictionary section = sections[i];
        if (!section.has("block_states") && !section.has("BlockStates")) continue;
        if (!section.has("Y") && !section.has("y")) continue;

        int section_y = section.has("Y")
            ? static_cast<int>(section["Y"])
            : static_cast<int>(section["y"]);

        if (section_y > 127) {
            section_y -= 256;
        }

        if (section_y < min_section_y || section_y > max_section_y) continue;

        Dictionary block_states = section.has("block_states")
            ? Dictionary(section["block_states"])
            : Dictionary(section["BlockStates"]);
        if (!block_states.has("palette") && !block_states.has("Palette")) continue;

        Array palette = block_states.has("palette")
            ? Array(block_states["palette"])
            : Array(block_states["Palette"]);
        PackedInt64Array data_array;
        if (block_states.has("data")) {
            data_array = block_states["data"];
        } else if (block_states.has("Data")) {
            data_array = block_states["Data"];
        }

        int palette_size = palette.size();

        for (int y = 0; y < 16; ++y) {
            for (int z = origin_z; z < origin_z + 8; ++z) {
                for (int x = origin_x; x < origin_x + 8; ++x) {
                    int p_idx = 0;
                    if (!data_array.is_empty()) {
                        p_idx = get_palette_index(data_array, palette_size, x, y, z);
                    }

                    if (p_idx >= 0 && p_idx < palette_size) {
                        Dictionary b_entry = palette[p_idx];
                        String block_name = b_entry.get("Name", "minecraft:air");

                        if (block_name != "minecraft:air" && BlockRegistry::has_block(block_name)) {
                            String category_key = block_name;
                            if (is_stair_block_name(block_name)) {
                                category_key = build_stair_category_key(block_name, b_entry);
                            }

                            float world_y = static_cast<float>(section_y * 16 + y);
                            Vector3 pos(
                                static_cast<float>(x - origin_x),
                                world_y,
                                static_cast<float>(z - origin_z)
                            );
                            
                            categorized_positions[category_key].append(pos);
                        }
                    }
                }
            }
        }
    }

    return categorized_positions;
}