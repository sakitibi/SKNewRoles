#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {
    class VictoryManager : public Node {
        GDCLASS(VictoryManager, Node);

        private:
            Dictionary players_status;
            bool is_game_ended;
            bool is_host = false;

        protected:
            static void _bind_methods();

        public:
            VictoryManager();
            ~VictoryManager() = default;

            void _ready() override;

            void update_player_status(const String& player_id, uint32_t role, uint32_t faction, bool is_alive);
            
            void set_player_dead(const String& player_id);
            void remove_player(const String& player_id);

            void check_win_condition();

            void set_is_host(bool host) { is_host = host; }
            Dictionary get_all_players_status() const { return players_status; }
    };
}