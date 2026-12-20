#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <unordered_set>

namespace godot {
    class FortuneTellerFTSkill : public Node {
        GDCLASS(FortuneTellerFTSkill, Node)

        private:
            String _werewolf_label = "Werewolf";
            String _student_label = "Students";
            Dictionary _custom_labels;

            std::unordered_set<uint32_t> _mod_werewolf_role_ids;
            std::unordered_set<uint32_t> _mod_werewolf_faction_ids;
            Dictionary _custom_side_keys;

            bool is_werewolf_side_for_mod(uint32_t role_id, uint32_t faction_id) const;
            String resolve_side_key_for_mod(uint32_t role_id, uint32_t faction_id, bool is_werewolf_side) const;
            String resolve_side_label_for_mod(const String &side_key, uint32_t role_id, bool is_werewolf_side) const;

        protected:
            static void _bind_methods();

        public:
            FortuneTellerFTSkill() = default;
            ~FortuneTellerFTSkill() = default;

            int32_t find_best_target_index(
                const Vector3 &user_pos,
                const Vector3 &user_forward,
                const PackedVector3Array &candidate_positions,
                float max_distance = 5.0f,
                float min_dot = 0.3f
            ) const;

            Dictionary evaluate_fortune(
                const String &target_user_id,
                uint32_t role_id,
                uint32_t faction_id
            );

            // MOD向け表示設定API
            void set_display_config(const Dictionary &config);
            Dictionary get_display_config() const;
            void set_custom_side_label(const String &key, const String &label);
            void clear_custom_side_labels();

            void set_werewolf_ids(const PackedInt32Array &role_ids, const PackedInt32Array &faction_ids);
            void clear_werewolf_ids();
            void set_custom_side_key(const String &key, const String &side_key);
            void clear_custom_side_keys();
    };
}