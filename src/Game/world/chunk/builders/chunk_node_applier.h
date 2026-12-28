#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include "mesh/chunk_mesh_builder_new.h"

namespace godot {
    class ChunkNodeApplier {
        public:
            static void apply_chunk_data_to_node(Node3D *parent_node, const PureChunkData &built_data);
            static void apply_collision_data_to_node(Node3D *parent_node, const PackedVector3Array &collision_faces);
            static void apply_mesh_data_to_node(Node3D *parent_node, const PureChunkData &built_data);
    };
}