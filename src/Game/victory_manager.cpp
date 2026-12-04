#include "victory_manager.h"
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void VictoryManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("update_player_status", "player_id", "role", "faction", "is_alive"), &VictoryManager::update_player_status);
    ClassDB::bind_method(D_METHOD("set_player_dead", "player_id"), &VictoryManager::set_player_dead);
    ClassDB::bind_method(D_METHOD("remove_player", "player_id"), &VictoryManager::remove_player);
    ClassDB::bind_method(D_METHOD("check_win_condition"), &VictoryManager::check_win_condition);
    ClassDB::bind_method(D_METHOD("set_is_host", "host"), &VictoryManager::set_is_host);
    ClassDB::bind_method(D_METHOD("start_game"), &VictoryManager::start_game);
    ClassDB::bind_method(D_METHOD("set_min_players", "min_players"), &VictoryManager::set_min_players);
    ClassDB::bind_method(D_METHOD("get_min_players"), &VictoryManager::get_min_players);
    ClassDB::bind_method(D_METHOD("get_all_players_status"), &VictoryManager::get_all_players_status);
    ClassDB::bind_method(D_METHOD("set_all_players_status", "p_status"), &VictoryManager::set_all_players_status);

    ADD_SIGNAL(MethodInfo("game_over", PropertyInfo(Variant::INT, "winning_faction")));
}

VictoryManager::VictoryManager() {
    is_game_ended = false;
    is_game_started = false;
    min_players = 2;
}

void VictoryManager::_ready() {
    UtilityFunctions::print("[VictoryManager] The victory condition manager has been initialized.");
}

void VictoryManager::update_player_status(const String& player_id, uint32_t role, uint32_t faction, bool is_alive) {
    if (is_game_ended) return;

    Dictionary p_data;
    p_data["role"] = role;
    p_data["faction"] = faction;
    p_data["is_alive"] = is_alive;
    players_status[player_id] = p_data;

    check_win_condition();
}

void VictoryManager::set_player_dead(const String& player_id) {
    if (is_game_ended) return;
    if (players_status.has(player_id)) {
        Dictionary p_data = players_status[player_id];
        p_data["is_alive"] = false;
        players_status[player_id] = p_data;

        UtilityFunctions::print(vformat("[VictoryManager] The player has died: %s", player_id));
        check_win_condition();
    }
}

void VictoryManager::remove_player(const String& player_id) {
    if (is_game_ended) return;
    if (players_status.has(player_id)) {
        players_status.erase(player_id);

        UtilityFunctions::print(vformat("[VictoryManager] A player has left: %s", player_id));
        check_win_condition();
    }
}

void VictoryManager::check_win_condition() {
    if (is_game_ended) return;
    if (!is_host) {
        UtilityFunctions::print("[VictoryManager] Not host, skipping win check.");
        return;
    }
    if (!is_game_started) {
        UtilityFunctions::print("[VictoryManager] Game not started yet, skipping win check.");
        return;
    }

    Array keys = players_status.keys();

    // プレイヤー数が最低人数に達していない場合は判定をスキップ
    if (keys.size() < min_players) {
        UtilityFunctions::print(vformat("[VictoryManager] Too few players (%d / min: %d), skipping win check.", keys.size(), min_players));
        return;
    }

    Array alive_factions;

    UtilityFunctions::print(vformat("[VictoryManager] --- Start win check (Total players: %d) ---", keys.size()));

    for (int i = 0; i < keys.size(); i++) {
        String p_id = keys[i];
        Dictionary p_data = players_status[p_id];
        
        bool is_alive = p_data["is_alive"];
        uint32_t faction = p_data["faction"];
        UtilityFunctions::print(vformat("[VictoryManager] PlayerID: %s, Faction: %d, IsAlive: %s", p_id, faction, is_alive ? "true" : "false"));

        if (is_alive) {
            if (!alive_factions.has(faction)) {
                alive_factions.append(faction);
            }
        }
    }

    UtilityFunctions::print(vformat("[VictoryManager] Alive factions count: %d", alive_factions.size()));

    if (alive_factions.size() == 1) {
        is_game_ended = true;
        int64_t winning_faction = alive_factions[0];
        UtilityFunctions::print(vformat("[VictoryManager] Game over! Winning faction ID: %d", winning_faction));
        emit_signal("game_over", winning_faction);
    }
    else if (alive_factions.size() == 0 && keys.size() > 0) {
        is_game_ended = true;
        UtilityFunctions::print("[VictoryManager] Game over! It's a draw.");
        emit_signal("game_over", (int64_t)-1);
    }
}