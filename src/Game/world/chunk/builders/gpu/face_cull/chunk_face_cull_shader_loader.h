#pragma once

#include <godot_cpp/classes/rd_shader_spirv.hpp>
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {
    class ChunkFaceCullShaderLoader {
        public:
            static Ref<RDShaderSPIRV> load_spirv(
                RenderingDevice *rd,
                const String &shader_res_path
            );
    };
}