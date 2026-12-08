#include "chat.h"
#include "../protocol/samp_packets.h"
#include <cstring>
#include <vector>

void SAMPChat::sendMessage(RakNetWrapper& net, const std::string& message) {
    if (message.empty() || message.size() > SAMP_MAX_MESSAGE_LEN) return;
    std::vector<uint8_t> buf;
    buf.push_back(ID_CHAT_MESSAGE);
    uint8_t len = (uint8_t)message.size();
    buf.push_back(len);
    buf.insert(buf.end(), message.begin(), message.end());
    net.sendPacket(buf, true);
}

ChatMessage SAMPChat::parseServerMessage(const IncomingPacket& packet) {
    ChatMessage msg;
    msg.valid = false;
    if (packet.length < 7) return msg;
    const uint8_t* d = packet.data;
    size_t offset = 1;
    msg.color  = (d[offset]<<24)|(d[offset+1]<<16)|(d[offset+2]<<8)|d[offset+3];
    offset    += 4;
    uint8_t msgLen = d[offset++];
    if (offset + msgLen > packet.length) return msg;
    msg.text  = std::string(reinterpret_cast<const char*>(d + offset), msgLen);
    msg.valid = true;
    return msg;
}

ChatMessage SAMPChat::parsePlayerChat(const IncomingPacket& packet) {
    ChatMessage msg;
    msg.valid = false;
    if (packet.length < 4) return msg;
    const uint8_t* d = packet.data;
    size_t offset = 1;
    msg.player_id = (d[offset] << 8) | d[offset+1];
    offset       += 2;
    uint8_t msgLen = d[offset++];
    if (offset + msgLen > packet.length) return msg;
    msg.text  = std::string(reinterpret_cast<const char*>(d + offset), msgLen);
    msg.valid = true;
    msg.color = 0xFFFFFFFF;
    return msg;
}
