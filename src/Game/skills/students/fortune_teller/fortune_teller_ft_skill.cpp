#include "fortune_teller_ft_skill.h"
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <cmath>
#include <limits>

using namespace godot;

void FortuneTellerFTSkill::_bind_methods() {
    ClassDB::bind_method(
        D_METHOD("find_best_target_index", "user_pos", "user_forward", "candidate_positions", "max_distance", "min_dot"),
        &FortuneTellerFTSkill::find_best_target_index,
        DEFVAL(5.0f),
        DEFVAL(0.3f)
    );
    ClassDB::bind_method(
        D_METHOD("evaluate_fortune", "target_user_id", "target_user_name", "role_id", "faction_id"),
        &FortuneTellerFTSkill::evaluate_fortune
    );

    ClassDB::bind_method(D_METHOD("set_display_config", "config"), &FortuneTellerFTSkill::set_display_config);
    ClassDB::bind_method(D_METHOD("get_display_config"), &FortuneTellerFTSkill::get_display_config);
    ClassDB::bind_method(D_METHOD("set_custom_side_label", "key", "label"), &FortuneTellerFTSkill::set_custom_side_label);
    ClassDB::bind_method(D_METHOD("clear_custom_side_labels"), &FortuneTellerFTSkill::clear_custom_side_labels);

    ClassDB::bind_method(D_METHOD("set_werewolf_ids", "role_ids", "faction_ids"), &FortuneTellerFTSkill::set_werewolf_ids);
    ClassDB::bind_method(D_METHOD("clear_werewolf_ids"), &FortuneTellerFTSkill::clear_werewolf_ids);
    ClassDB::bind_method(D_METHOD("set_custom_side_key", "key", "side_key"), &FortuneTellerFTSkill::set_custom_side_key);
    ClassDB::bind_method(D_METHOD("clear_custom_side_keys"), &FortuneTellerFTSkill::clear_custom_side_keys);

    ADD_SIGNAL(MethodInfo("fortune_evaluated", PropertyInfo(Variant::DICTIONARY, "result")));
}

int32_t FortuneTellerFTSkill::find_best_target_index(
    const Vector3 &user_pos,
    const Vector3 &user_forward,
    const PackedVector3Array &candidate_positions,
    float max_distance,
    float min_dot
) const {
    if (candidate_positions.is_empty() || max_distance <= 0.0f) {
        return -1;
    }

    Vector3 forward_flat(user_forward.x, 0.0f, user_forward.z);
    if (forward_flat.length_squared() <= 0.0001f) {
        return -1;
    }
    forward_flat.normalize();

    const float max_dist_sq = max_distance * max_distance;
    int32_t best_index = -1;
    float best_score = std::numeric_limits<float>::max();

    const int64_t count = candidate_positions.size();
    for (int64_t i = 0; i < count; ++i) {
        const Vector3 &cand_pos = candidate_positions[i];
        const float dx = cand_pos.x - user_pos.x;
        const float dz = cand_pos.z - user_pos.z;
        const float dist_sq = dx * dx + dz * dz;

        if (dist_sq <= 0.0001f || dist_sq > max_dist_sq) {
            continue;
        }

        const float dist = std::sqrt(dist_sq);
        const float inv_dist = 1.0f / dist;
        const float dir_x = dx * inv_dist;
        const float dir_z = dz * inv_dist;

        const float dot = forward_flat.x * dir_x + forward_flat.z * dir_z;
        if (dot < min_dot) {
            continue;
        }

        const float angle_penalty = (1.0f - dot) * 4.0f;
        const float score = dist + angle_penalty;
        if (score < best_score) {
            best_score = score;
            best_index = static_cast<int32_t>(i);
        }
    }

    return best_index;
}

Dictionary FortuneTellerFTSkill::evaluate_fortune(
    const String &target_user_id,
    const String &target_user_name,
    uint32_t role_id,
    uint32_t faction_id
) {
    UtilityFunctions::print(vformat("[fortune_teller_ft_skill] fortune_telling target_id: %s", target_user_id));
    const bool is_werewolf_side = is_werewolf_side_for_mod(role_id, faction_id);
    const String side_key = resolve_side_key_for_mod(role_id, faction_id, is_werewolf_side);
    const String side_label = resolve_side_label_for_mod(side_key, role_id, is_werewolf_side);

    String formatted = _summary_format;
    formatted = formatted.replace("{user_id}", target_user_id);
    formatted = formatted.replace("{user_name}", target_user_name);
    formatted = formatted.replace("{side}", side_label);
    formatted = formatted.replace("{role_id}", String::num_int64(role_id));
    formatted = formatted.replace("{faction_id}", String::num_int64(faction_id));

    Dictionary out;
    out["target_user_id"] = target_user_id;
    out["role_id"] = role_id;
    out["faction_id"] = faction_id;
    out["is_werewolf_side"] = is_werewolf_side;
    out["side_key"] = side_key;
    out["side_label"] = side_label;
    out["summary"] = formatted;

    emit_signal("fortune_evaluated", out);
    UtilityFunctions::print(vformat("[fortune_teller_ft_skill] out_summary: %s", out["summary"]));
    return out;
}

void FortuneTellerFTSkill::set_display_config(const Dictionary &config) {
    if (config.has("werewolf_label")) {
        _werewolf_label = config["werewolf_label"].operator String();
    }
    if (config.has("student_label")) {
        _student_label = config["student_label"].operator String();
    }
    if (config.has("summary_format")) {
        _summary_format = config["summary_format"].operator String();
    }
    if (config.has("custom_labels") && config["custom_labels"].get_type() == Variant::DICTIONARY) {
        Dictionary labels = config["custom_labels"];
        Array keys = labels.keys();
        for (int i = 0; i < keys.size(); ++i) {
            _custom_labels[keys[i]] = labels[keys[i]];
        }
    }
}

Dictionary FortuneTellerFTSkill::get_display_config() const {
    Dictionary cfg;
    cfg["werewolf_label"] = _werewolf_label;
    cfg["student_label"] = _student_label;
    cfg["summary_format"] = _summary_format;
    cfg["custom_labels"] = _custom_labels.duplicate();
    return cfg;
}

void FortuneTellerFTSkill::set_custom_side_label(const String &key, const String &label) {
    _custom_labels[key] = label;
}

void FortuneTellerFTSkill::clear_custom_side_labels() {
    _custom_labels.clear();
}

void FortuneTellerFTSkill::set_werewolf_ids(const PackedInt32Array &role_ids, const PackedInt32Array &faction_ids) {
    _mod_werewolf_role_ids.clear();
    _mod_werewolf_faction_ids.clear();

    for (int64_t i = 0; i < role_ids.size(); ++i) {
        if (role_ids[i] >= 0) {
            _mod_werewolf_role_ids.insert(static_cast<uint32_t>(role_ids[i]));
        }
    }
    for (int64_t i = 0; i < faction_ids.size(); ++i) {
        if (faction_ids[i] >= 0) {
            _mod_werewolf_faction_ids.insert(static_cast<uint32_t>(faction_ids[i]));
        }
    }
}

void FortuneTellerFTSkill::clear_werewolf_ids() {
    _mod_werewolf_role_ids.clear();
    _mod_werewolf_faction_ids.clear();
}

void FortuneTellerFTSkill::set_custom_side_key(const String &key, const String &side_key) {
    _custom_side_keys[key] = side_key;
}

void FortuneTellerFTSkill::clear_custom_side_keys() {
    _custom_side_keys.clear();
}

bool FortuneTellerFTSkill::is_werewolf_side_for_mod(uint32_t role_id, uint32_t faction_id) const {
    if (role_id == 1u) {
        return true;
    }
    if (_mod_werewolf_role_ids.find(role_id) != _mod_werewolf_role_ids.end()) {
        return true;
    }
    if (_mod_werewolf_faction_ids.find(faction_id) != _mod_werewolf_faction_ids.end()) {
        return true;
    }
    return false;
}

String FortuneTellerFTSkill::resolve_side_key_for_mod(
    uint32_t role_id,
    uint32_t faction_id,
    bool is_werewolf_side
) const {
    const String role_key = vformat("role_%d", static_cast<int64_t>(role_id));
    if (_custom_side_keys.has(role_key)) {
        return _custom_side_keys[role_key].operator String();
    }

    const String faction_key = vformat("faction_%d", static_cast<int64_t>(faction_id));
    if (_custom_side_keys.has(faction_key)) {
        return _custom_side_keys[faction_key].operator String();
    }

    return is_werewolf_side ? String("werewolf") : String("student");
}

String FortuneTellerFTSkill::resolve_side_label_for_mod(
    const String &side_key,
    uint32_t role_id,
    bool is_werewolf_side
) const {
    const String role_key = vformat("role_%d", static_cast<int64_t>(role_id));
    if (_custom_labels.has(role_key)) {
        return _custom_labels[role_key].operator String();
    }
    if (_custom_labels.has(side_key)) {
        return _custom_labels[side_key].operator String();
    }
    return is_werewolf_side ? _werewolf_label : _student_label;
}