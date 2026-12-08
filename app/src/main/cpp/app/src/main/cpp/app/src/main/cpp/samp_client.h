#pragma once
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <unordered_map>
#include "network/raknet_wrapper.h"
#include "protocol/samp_packets.h"

struct ChatEntry {
    uint32_t    color;
    std::string text;
    uint16_t    player_id;
};

struct PlayerEntry {
    uint16_t    id;
    std::string name;
    uint32_t    color;
    int32_t     score;
    bool        active;
};

struct DialogData {
    uint16_t    id;
    uint8_t     style;
    std::string title;
    std::string button1;
    std::string button2;
    std::string info;
    bool        active;
};

class SAMPClient {
public:
    SAMPClient();
    ~SAMPClient();

    bool connect(const std::string& host, uint16_t port,
                 const std::string& nickname, const std::string& password);
    void disconnect();
    void tick();

    void sendChat(const std::string& message);
    void sendDialogResponse(uint16_t dialogId, uint8_t button, uint16_t listItem, const std::string& input);

    std::string getPendingMessagesJson();
    std::string getPlayerListJson();
    std::string getPendingDialogJson();
    uint32_t    getPing();
    bool        isConnected();

private:
    void onPacket(const IncomingPacket& pkt);
    void onConnectionResult(bool connected, const std::string& reason);

    void handleServerMessage(const IncomingPacket& pkt);
    void handlePlayerChat(const IncomingPacket& pkt);
    void handlePlayerList(const IncomingPacket& pkt);
    void handlePlayerConnected(const IncomingPacket& pkt);
    void handlePlayerDisconnected(const IncomingPacket& pkt);
    void handleDialog(const IncomingPacket& pkt);
    void handleInitGame(const IncomingPacket& pkt);

    void sendAuth();
    std::string escapeJson(const std::string& s);

    RakNetWrapper               net_;
    std::string                 nickname_;
    std::string                 password_;

    std::queue<ChatEntry>       pendingMessages_;
    std::mutex                  chatMutex_;

    std::unordered_map<uint16_t, PlayerEntry> players_;
    std::mutex                  playerMutex_;

    DialogData                  currentDialog_;
    std::mutex                  dialogMutex_;

    bool                        connected_    = false;
    bool                        authSent_     = false;
    uint16_t                    myPlayerId_   = 0xFFFF;
};
