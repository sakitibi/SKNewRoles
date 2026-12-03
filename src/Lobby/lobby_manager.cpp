#include "lobby_manager.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/array.hpp>

using namespace godot;

LobbyManager* LobbyManager::singleton = nullptr;
HashMap<String, String> LobbyManager::remote_player_usernames;

void LobbyManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_other_player_prefab"), &LobbyManager::get_other_player_prefab);
    ClassDB::bind_method(D_METHOD("set_other_player_prefab", "prefab"), &LobbyManager::set_other_player_prefab);
    ClassDB::bind_method(D_METHOD("update_other_player_position", "player_id", "x", "y"), &LobbyManager::update_other_player_position);
    
    ClassDB::bind_method(D_METHOD("update_remote_player_skin", "player_id", "skin_presets"), &LobbyManager::update_remote_player_skin);
    ClassDB::bind_method(D_METHOD("update_remote_player_username", "player_id", "username"), &LobbyManager::update_remote_player_username);
    ClassDB::bind_method(D_METHOD("remove_remote_player", "player_id"), &LobbyManager::remove_remote_player);
    ClassDB::bind_method(D_METHOD("clear_remote_player_usernames"), &LobbyManager::clear_remote_player_usernames);

    ClassDB::bind_method(D_METHOD("get_remote_player_usernames"), &LobbyManager::get_remote_player_usernames);
    ClassDB::bind_method(D_METHOD("get_remote_player_skins"), &LobbyManager::get_remote_player_skins);
    ClassDB::bind_method(D_METHOD("get_connected_player_ids"), &LobbyManager::get_connected_player_ids);

    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "other_player_prefab", PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"), "set_other_player_prefab", "get_other_player_prefab");
}

LobbyManager::LobbyManager() {
    singleton = this;
}

LobbyManager::~LobbyManager() {
    if (singleton == this) {
        singleton = nullptr;
    }
}

LobbyManager* LobbyManager::get_singleton() {
    return singleton;
}

void LobbyManager::_exit_tree() {
    if (singleton == this) {
        singleton = nullptr;
    }
}

Dictionary LobbyManager::get_remote_player_usernames() const {
    Dictionary dict;
    for (const KeyValue<String, String>& E : remote_player_usernames) {
        dict[E.key] = E.value;
    }
    return dict;
}

Dictionary LobbyManager::get_remote_player_skins() const {
    Dictionary dict;
    for (const KeyValue<String, Dictionary>& E : remote_player_skins) {
        dict[E.key] = E.value;
    }
    return dict;
}

Array LobbyManager::get_connected_player_ids() const {
    Array arr;
    for (const KeyValue<String, Node2D*>& E : other_players) {
        arr.push_back(E.key);
    }
    return arr;
}

void LobbyManager::set_other_player_prefab(const Ref<PackedScene> &p_prefab) {
    other_player_prefab = p_prefab;
}

Ref<PackedScene> LobbyManager::get_other_player_prefab() const {
    return other_player_prefab;
}

void LobbyManager::update_other_player_position(const String &player_id, float x, float y) {
    if (other_players.has(player_id)) {
        Node2D* player_node = other_players[player_id];
        if (player_node) {
            player_node->set_position(Vector2(x, y));
        }
    } else {
        if (other_player_prefab.is_null()) return;

        // C++ 側で高速にインスタンス化
        Node* instance = other_player_prefab->instantiate();
        Node2D* new_player = Object::cast_to<Node2D>(instance);
        if (new_player) {
            new_player->set_position(Vector2(x, y));
            new_player->set_name(String("Player_") + player_id);
            add_child(new_player);
            other_players[player_id] = new_player;

            // スキンの適用
            if (remote_player_skins.has(player_id)) {
                if (new_player->has_method("apply_skin_presets")) {
                    new_player->call("apply_skin_presets", remote_player_skins[player_id]);
                }
            }

            if (remote_player_usernames.has(player_id)) {
                if (new_player->has_method("apply_username")) {
                    new_player->call("apply_username", remote_player_usernames[player_id]);
                }
            }
        }
    }
}

void LobbyManager::update_remote_player_skin(const String &player_id, const Dictionary &skin_presets) {
    remote_player_skins[player_id] = skin_presets;

    if (other_players.has(player_id)) {
        Node2D* player_node = other_players[player_id];
        if (player_node && player_node->has_method("apply_skin_presets")) {
            player_node->call("apply_skin_presets", skin_presets);
        }
    }
}

void LobbyManager::update_remote_player_username(const String &player_id, const String &username) {
    remote_player_usernames[player_id] = username;
    UtilityFunctions::print(String("[LobbyManager] Username cached: ") + player_id + String(" -> ") + username);

    if (other_players.has(player_id)) {
        Node2D* player_node = other_players[player_id];
        if (player_node && player_node->has_method("apply_username")) {
            player_node->call("apply_username", username);
        }
    }
}

void LobbyManager::remove_remote_player(const String &player_id) {
    if (other_players.has(player_id)) {
        Node2D* player_node = other_players[player_id];
        if (player_node && Object::cast_to<Node>(player_node)) {
            player_node->queue_free();
        }
        other_players.erase(player_id);
    }

    remote_player_skins.erase(player_id);
    remote_player_usernames.erase(player_id);

    UtilityFunctions::print(String("[LobbyManager] Remote players have been completely removed.: ") + player_id);
}

void LobbyManager::clear_remote_player_usernames() {
    remote_player_usernames.clear();
    UtilityFunctions::print(String("[LobbyManager] Cleared all cached usernames."));
}