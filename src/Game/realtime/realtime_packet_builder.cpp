#include "realtime_packet_builder.h"
#include <sstream>
#include <cstdio>

std::string RealtimePacketBuilder::escape_json_string(const std::string& input) {
    std::ostringstream escaped;
    for (unsigned char c : input) {
        switch (c) {
            case '\"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b";  break;
            case '\f': escaped << "\\f";  break;
            case '\n': escaped << "\\n";  break;
            case '\r': escaped << "\\r";  break;
            case '\t': escaped << "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    escaped << buf;
                } else {
                    escaped << static_cast<char>(c);
                }
                break;
        }
    }
    return escaped.str();
}

std::string RealtimePacketBuilder::build_transform_payload(const std::string& topic, const std::string& player_id, float px, float py, float pz, float rx, float ry, float rz, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;
    
    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"transform_all\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"px\":" << px << ",\"py\":" << py << ",\"pz\":" << pz << ","
       << "\"rx\":" << rx << ",\"ry\":" << ry << ",\"rz\":" << rz
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_role_payload(const std::string& topic, const std::string& target_player_id, uint32_t role, uint32_t faction, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"assign_role\","
       << "\"target_player_id\":\"" << target_player_id << "\","
       << "\"role\":" << role << ","
       << "\"faction\":" << faction
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_hp_payload(const std::string& topic, const std::string& player_id, uint32_t current_hp, uint32_t max_hp, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"player_hp\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"current_hp\":" << current_hp << ","
       << "\"max_hp\":" << max_hp
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_hunger_payload(const std::string& topic, const std::string& player_id, uint32_t current_hunger, uint32_t max_hunger, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"player_hunger\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"current_hunger\":" << current_hunger << ","
       << "\"max_hunger\":" << max_hunger
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_hotbar_slot_payload(const std::string& topic, const std::string& player_id, int32_t slot_index, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"hotbar_slot\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"slot_index\":" << slot_index
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_hotbar_item_payload(const std::string& topic, const std::string& player_id, int32_t slot_index, const std::string& item_id, uint16_t count, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"hotbar_item\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"slot_index\":" << slot_index << ","
       << "\"item_id\":\"" << item_id << "\","
       << "\"count\":" << count
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_attack_payload(const std::string& topic, const std::string& attacker_id, const std::string& target_id, uint32_t damage, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"player_attack\","
       << "\"attacker_id\":\"" << attacker_id << "\","
       << "\"target_id\":\"" << target_id << "\","
       << "\"damage\":" << damage
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_player_leave_payload(const std::string& topic, const std::string& player_id, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"player_leave\","
       << "\"player_id\":\"" << player_id << "\""
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_join_payload(const std::string& topic, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"phx_join\","
       << "\"payload\":{"
       << "\"config\":{"
       << "\"broadcast\":{\"self\":false}"
       << "}"
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
       
    return ss.str();
}

std::string RealtimePacketBuilder::build_skin_payload(const std::string& topic, const std::string& player_id, const std::string& skin_json_str, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"player_skin\","
       << "\"player_id\":\"" << player_id << "\","
       << "\"skins\":" << skin_json_str
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_game_over_payload(const std::string& topic, uint32_t winning_faction, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"game_over\","
       << "\"winning_faction\":" << winning_faction
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_init_complete_payload(const std::string& topic, const std::string& player_id, const std::string& p_ref) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << safe_topic << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"init_complete\","
       << "\"player_id\":\"" << player_id << "\""
       << "},"
       << "\"ref\":\"" << ref_str << "\""
       << "}";
    return ss.str();
}

std::string RealtimePacketBuilder::build_chat_payload(
    const std::string& topic,
    const std::string& sender_id,
    const std::string& sender_name,
    const std::string& message,
    const std::string& channel,
    const std::string& p_ref
) {
    std::ostringstream ss;
    std::string safe_topic = topic.empty() ? "realtime:public:lobbies" : topic;
    std::string safe_channel = channel.empty() ? "all" : channel;
    std::string ref_str = p_ref.empty() ? "1" : p_ref;

    ss << "{"
       << "\"topic\":\"" << escape_json_string(safe_topic) << "\","
       << "\"event\":\"broadcast\","
       << "\"payload\":{"
       << "\"type\":\"chat_message\","
       << "\"sender_id\":\"" << escape_json_string(sender_id) << "\","
       << "\"sender_name\":\"" << escape_json_string(sender_name) << "\","
       << "\"message\":\"" << escape_json_string(message) << "\","
       << "\"channel\":\"" << escape_json_string(safe_channel) << "\""
       << "},"
       << "\"ref\":\"" << escape_json_string(ref_str) << "\""
       << "}";
    return ss.str();
}