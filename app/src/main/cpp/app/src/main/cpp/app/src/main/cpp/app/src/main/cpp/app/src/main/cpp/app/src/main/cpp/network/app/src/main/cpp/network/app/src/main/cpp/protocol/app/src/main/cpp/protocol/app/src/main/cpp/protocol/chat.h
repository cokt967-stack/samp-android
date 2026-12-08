#pragma once
#include <string>
#include <cstdint>
#include "../network/raknet_wrapper.h"

struct ChatMessage {
    bool        valid     = false;
    uint16_t    player_id = 0xFFFF;
    uint32_t    color     = 0xFFFFFFFF;
    std::string text;
};

class SAMPChat {
public:
    static void        sendMessage(RakNetWrapper& net, const std::string& message);
    static ChatMessage parseServerMessage(const IncomingPacket& packet);
    static ChatMessage parsePlayerChat(const IncomingPacket& packet);
};
