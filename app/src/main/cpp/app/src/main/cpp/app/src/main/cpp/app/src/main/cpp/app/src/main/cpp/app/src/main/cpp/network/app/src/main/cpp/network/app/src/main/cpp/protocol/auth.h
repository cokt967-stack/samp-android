#pragma once
#include <string>
#include <functional>
#include "../network/raknet_wrapper.h"

using AuthResultCallback = std::function<void(bool success, const std::string& reason)>;

class SAMPAuth {
public:
    static void sendAuthPacket(RakNetWrapper& net,
                               const std::string& nickname,
                               const std::string& clientVer = "");
    static void handleAuthResponse(const IncomingPacket& packet,
                                   AuthResultCallback cb);
};
