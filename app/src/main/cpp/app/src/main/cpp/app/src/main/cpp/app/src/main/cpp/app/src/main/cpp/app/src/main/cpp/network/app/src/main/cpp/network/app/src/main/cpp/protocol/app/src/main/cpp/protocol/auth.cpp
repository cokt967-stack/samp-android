#include "auth.h"
#include "../network/raknet_wrapper.h"
#include "../protocol/samp_packets.h"
#include <cstring>
#include <vector>
#include <android/log.h>

#define LOG_TAG "SAMPAuth"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

void SAMPAuth::sendAuthPacket(RakNetWrapper& net,
                               const std::string& nickname,
                               const std::string& clientVer) {
    std::vector<uint8_t> buf;
    buf.push_back(ID_AUTH_KEY);

    uint32_t cookie = SAMP_VERSION_COOKIE;
    buf.push_back(cookie & 0xFF);
    buf.push_back((cookie >> 8) & 0xFF);
    buf.push_back((cookie >> 16) & 0xFF);
    buf.push_back((cookie >> 24) & 0xFF);

    buf.push_back(0);

    uint8_t nickLen = (uint8_t)std::min(nickname.size(), (size_t)24);
    buf.push_back(nickLen);
    buf.insert(buf.end(), nickname.begin(), nickname.begin() + nickLen);

    std::string ver = clientVer.empty() ? SAMP_VERSION_STRING : clientVer;
    uint8_t verLen  = (uint8_t)ver.size();
    buf.push_back(verLen);
    buf.insert(buf.end(), ver.begin(), ver.end());

    LOGI("Sending auth: nick=%s ver=%s", nickname.c_str(), ver.c_str());
    net.sendPacket(buf, true);
}

void SAMPAuth::handleAuthResponse(const IncomingPacket& packet, AuthResultCallback cb) {
    if (packet.id == ID_CONNECTION_REJECTED) {
        uint8_t reason = packet.length > 1 ? packet.data[1] : 0;
        std::string msg;
        switch (reason) {
            case 0:  msg = "Server full";     break;
            case 1:  msg = "Invalid version"; break;
            case 2:  msg = "Banned";          break;
            case 3:  msg = "Bad nickname";    break;
            default: msg = "Rejected (" + std::to_string(reason) + ")"; break;
        }
        if (cb) cb(false, msg);
        return;
    }
    if (packet.id == ID_CLIENT_JOIN) {
        if (cb) cb(true, "");
    }
}
