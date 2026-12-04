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
            bool is_game_started = false;
            int min_players = 2;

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
            void start_game() { is_game_started = true; }
            
            void set_min_players(int p_min) { min_players = p_min; }
            int get_min_players() const { return min_players; }

            Dictionary get_all_players_status() const { return players_status; }
            
            void set_all_players_status(const Dictionary& p_status) { players_status = p_status; }
    };
}