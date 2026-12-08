#pragma once
#include <string>
#include <functional>
#include <vector>
#include <cstdint>

struct IncomingPacket {
    uint8_t  id;
    uint8_t* data;
    size_t   length;
    uint64_t timestamp;
};

using PacketCallback = std::function<void(const IncomingPacket&)>;
using ConnectionCallback = std::function<void(bool connected, const std::string& reason)>;

class RakNetWrapper {
public:
    RakNetWrapper();
    ~RakNetWrapper();

    bool connect(const std::string& host, uint16_t port, const std::string& password);
    void disconnect();
    bool isConnected() const;

    bool sendPacket(const uint8_t* data, size_t length, bool reliable = true);
    bool sendPacket(const std::vector<uint8_t>& data, bool reliable = true);

    void setPacketCallback(PacketCallback cb);
    void setConnectionCallback(ConnectionCallback cb);

    void tick();

    std::string getServerIP() const;
    uint16_t getServerPort() const;
    uint32_t getPing() const;

private:
    struct Impl;
    Impl* pImpl;
};
