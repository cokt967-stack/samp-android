#include "samp_client.h"
#include "protocol/auth.h"
#include "protocol/chat.h"
#include "protocol/samp_packets.h"
#include <android/log.h>
#include <sstream>
#include <iomanip>

#define LOG_TAG "SAMPClient"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

SAMPClient::SAMPClient() {
    net_.setPacketCallback([this](const IncomingPacket& p){ onPacket(p); });
    net_.setConnectionCallback([this](bool ok, const std::string& r){ onConnectionResult(ok, r); });
}

SAMPClient::~SAMPClient() { disconnect(); }

bool SAMPClient::connect(const std::string& host, uint16_t port,
                          const std::string& nickname, const std::string& password) {
    nickname_ = nickname;
    password_ = password;
    authSent_ = false;
    return net_.connect(host, port, password);
}

void SAMPClient::disconnect() {
    net_.disconnect();
    connected_ = false;
    authSent_  = false;
}

void SAMPClient::tick() { net_.tick(); }
bool SAMPClient::isConnected() { return connected_; }
uint32_t SAMPClient::getPing() { return net_.getPing(); }

void SAMPClient::onConnectionResult(bool connected, const std::string& reason) {
    if (connected) {
        LOGI("RakNet connected — sending auth");
        sendAuth();
    } else {
        LOGE("Connection lost: %s", reason.c_str());
        connected_ = false;
        std::lock_guard<std::mutex> lock(chatMutex_);
        pendingMessages_.push({0xFF0000FF, "[SAMP] Disconnected: " + reason, 0xFFFF});
    }
}

void SAMPClient::sendAuth() {
    SAMPAuth::sendAuthPacket(net_, nickname_, SAMP_VERSION_STRING);
    authSent_ = true;
}

void SAMPClient::onPacket(const IncomingPacket& pkt) {
    switch (pkt.id) {
        case ID_SAMP_INIT:           handleInitGame(pkt);          break;
        case ID_SERVER_MESSAGE:      handleServerMessage(pkt);     break;
        case ID_CHAT_MESSAGE:        handlePlayerChat(pkt);        break;
        case ID_PLAYER_LIST:         handlePlayerList(pkt);        break;
        case ID_PLAYER_CONNECTED:    handlePlayerConnected(pkt);   break;
        case ID_PLAYER_DISCONNECTED: handlePlayerDisconnected(pkt);break;
        case ID_SHOW_PLAYER_DIALOG:  handleDialog(pkt);            break;
        default: break;
    }
}

void SAMPClient::handleInitGame(const IncomingPacket& pkt) {
    if (pkt.length < 3) return;
    myPlayerId_ = (pkt.data[1] << 8) | pkt.data[2];
    connected_  = true;
    LOGI("SAMP init — player id: %d", myPlayerId_);
    std::lock_guard<std::mutex> lock(chatMutex_);
    pendingMessages_.push({0x00FF00FF, "[SAMP] Connected. Player ID: " + std::to_string(myPlayerId_), 0xFFFF});
}

void SAMPClient::handleServerMessage(const IncomingPacket& pkt) {
    auto msg = SAMPChat::parseServerMessage(pkt);
    if (!msg.valid) return;
    std::lock_guard<std::mutex> lock(chatMutex_);
    pendingMessages_.push({msg.color, msg.text, 0xFFFF});
}

void SAMPClient::handlePlayerChat(const IncomingPacket& pkt) {
    auto msg = SAMPChat::parsePlayerChat(pkt);
    if (!msg.valid) return;
    std::string name;
    {
        std::lock_guard<std::mutex> lock(playerMutex_);
        auto it = players_.find(msg.player_id);
        if (it != players_.end()) name = it->second.name;
        else name = "Player_" + std::to_string(msg.player_id);
    }
    std::lock_guard<std::mutex> lock(chatMutex_);
    pendingMessages_.push({msg.color, name + ": " + msg.text, msg.player_id});
}

void SAMPClient::handlePlayerList(const IncomingPacket& pkt) {
    const uint8_t* d = pkt.data;
    size_t offset = 1;
    while (offset + 3 < pkt.length) {
        uint16_t pid = (d[offset] << 8) | d[offset+1]; offset += 2;
        uint8_t nameLen = d[offset++];
        if (offset + nameLen > pkt.length) break;
        std::string name(reinterpret_cast<const char*>(d + offset), nameLen);
        offset += nameLen;
        uint32_t color = 0; int32_t score = 0;
        if (offset + 4 <= pkt.length) { color = (d[offset]<<24)|(d[offset+1]<<16)|(d[offset+2]<<8)|d[offset+3]; offset += 4; }
        if (offset + 4 <= pkt.length) { score = (d[offset]<<24)|(d[offset+1]<<16)|(d[offset+2]<<8)|d[offset+3]; offset += 4; }
        std::lock_guard<std::mutex> lock(playerMutex_);
        players_[pid] = {pid, name, color, score, true};
    }
}

void SAMPClient::handlePlayerConnected(const IncomingPacket& pkt) {
    if (pkt.length < 4) return;
    const uint8_t* d = pkt.data;
    uint16_t pid = (d[1] << 8) | d[2];
    uint8_t nameLen = d[3];
    if (pkt.length < (size_t)(4 + nameLen)) return;
    std::string name(reinterpret_cast<const char*>(d + 4), nameLen);
    { std::lock_guard<std::mutex> lock(playerMutex_); players_[pid] = {pid, name, 0xFFFFFFFF, 0, true}; }
    std::lock_guard<std::mutex> lock(chatMutex_);
    pendingMessages_.push({0xFFFF00FF, name + " joined the server.", 0xFFFF});
}

void SAMPClient::handlePlayerDisconnected(const IncomingPacket& pkt) {
    if (pkt.length < 3) return;
    uint16_t pid = (pkt.data[1] << 8) | pkt.data[2];
    std::string name;
    {
        std::lock_guard<std::mutex> lock(playerMutex_);
        auto it = players_.find(pid);
        if (it != players_.end()) { name = it->second.name; players_.erase(it); }
    }
    if (name.empty()) name = "Player_" + std::to_string(pid);
    std::lock_guard<std::mutex> lock(chatMutex_);
    pendingMessages_.push({0xFF8C00FF, name + " left the server.", 0xFFFF});
}

void SAMPClient::handleDialog(const IncomingPacket& pkt) {
    const uint8_t* d = pkt.data;
    size_t offset = 1;
    if (pkt.length < 5) return;
    DialogData dlg;
    dlg.id = (d[offset] << 8) | d[offset+1]; offset += 2;
    dlg.style = d[offset++];
    dlg.active = true;
    auto readStr = [&](std::string& out, size_t maxLen) -> bool {
        if (offset >= pkt.length) return false;
        uint8_t len = d[offset++];
        if (offset + len > pkt.length || len > maxLen) return false;
        out = std::string(reinterpret_cast<const char*>(d + offset), len);
        offset += len; return true;
    };
    readStr(dlg.title, 63); readStr(dlg.button1, 31); readStr(dlg.button2, 31);
    if (offset + 2 <= pkt.length) {
        uint16_t infoLen = (d[offset] << 8) | d[offset+1]; offset += 2;
        if (offset + infoLen <= pkt.length)
            dlg.info = std::string(reinterpret_cast<const char*>(d + offset), infoLen);
    }
    std::lock_guard<std::mutex> lock(dialogMutex_);
    currentDialog_ = dlg;
}

void SAMPClient::sendChat(const std::string& message) {
    SAMPChat::sendMessage(net_, message);
}

void SAMPClient::sendDialogResponse(uint16_t dialogId, uint8_t button,
                                     uint16_t listItem, const std::string& input) {
    std::vector<uint8_t> buf;
    buf.push_back(0x94);
    buf.push_back((dialogId >> 8) & 0xFF);
    buf.push_back(dialogId & 0xFF);
    buf.push_back(button);
    buf.push_back((listItem >> 8) & 0xFF);
    buf.push_back(listItem & 0xFF);
    uint8_t inputLen = (uint8_t)std::min(input.size(), (size_t)127);
    buf.push_back(inputLen);
    buf.insert(buf.end(), input.begin(), input.begin() + inputLen);
    net_.sendPacket(buf, true);
}

std::string SAMPClient::escapeJson(const std::string& s) {
    std::ostringstream o;
    for (unsigned char c : s) {
        switch (c) {
            case '"':  o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\n': o << "\\n";  break;
            case '\r': o << "\\r";  break;
            case '\t': o << "\\t";  break;
            default:
                if (c < 0x20) o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << (int)c;
                else o << c;
        }
    }
    return o.str();
}

std::string SAMPClient::getPendingMessagesJson() {
    std::lock_guard<std::mutex> lock(chatMutex_);
    std::ostringstream ss;
    ss << "[";
    bool first = true;
    while (!pendingMessages_.empty()) {
        auto& e = pendingMessages_.front();
        if (!first) ss << ",";
        ss << "{\"color\":" << e.color << ",\"text\":\"" << escapeJson(e.text) << "\",\"pid\":" << e.player_id << "}";
        pendingMessages_.pop();
        first = false;
    }
    ss << "]";
    return ss.str();
}

std::string SAMPClient::getPlayerListJson() {
    std::lock_guard<std::mutex> lock(playerMutex_);
    std::ostringstream ss;
    ss << "[";
    bool first = true;
    for (auto& [id, p] : players_) {
        if (!p.active) continue;
        if (!first) ss << ",";
        ss << "{\"id\":" << p.id << ",\"name\":\"" << escapeJson(p.name) << "\",\"score\":" << p.score << ",\"color\":" << p.color << "}";
        first = false;
    }
    ss << "]";
    return ss.str();
}

std::string SAMPClient::getPendingDialogJson() {
    std::lock_guard<std::mutex> lock(dialogMutex_);
    if (!currentDialog_.active) return "null";
    std::ostringstream ss;
    ss << "{\"id\":" << currentDialog_.id
       << ",\"style\":" << (int)currentDialog_.style
       << ",\"title\":\"" << escapeJson(currentDialog_.title) << "\""
       << ",\"btn1\":\"" << escapeJson(currentDialog_.button1) << "\""
       << ",\"btn2\":\"" << escapeJson(currentDialog_.button2) << "\""
       << ",\"info\":\"" << escapeJson(currentDialog_.info) << "\"}";
    currentDialog_.active = false;
    return ss.str();
}
