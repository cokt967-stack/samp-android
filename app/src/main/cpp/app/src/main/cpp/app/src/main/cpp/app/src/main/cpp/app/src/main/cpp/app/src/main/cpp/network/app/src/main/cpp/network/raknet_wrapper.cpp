#include "raknet_wrapper.h"
#include <RakPeerInterface.h>
#include <MessageIdentifiers.h>
#include <BitStream.h>
#include <android/log.h>

#define LOG_TAG "RakNetWrapper"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

struct RakNetWrapper::Impl {
    RakNet::RakPeerInterface* peer = nullptr;
    RakNet::SystemAddress     serverAddress;
    PacketCallback            packetCb;
    ConnectionCallback        connectionCb;
    bool                      connected = false;
    std::string               serverIP;
    uint16_t                  serverPort = 0;
};

RakNetWrapper::RakNetWrapper() : pImpl(new Impl()) {
    pImpl->peer = RakNet::RakPeerInterface::GetInstance();
    RakNet::SocketDescriptor sd;
    pImpl->peer->Startup(1, &sd, 1);
    pImpl->peer->SetOccasionalPing(true);
}

RakNetWrapper::~RakNetWrapper() {
    disconnect();
    RakNet::RakPeerInterface::DestroyInstance(pImpl->peer);
    delete pImpl;
}

bool RakNetWrapper::connect(const std::string& host, uint16_t port, const std::string& password) {
    pImpl->serverIP   = host;
    pImpl->serverPort = port;
    RakNet::ConnectionAttemptResult result = pImpl->peer->Connect(
        host.c_str(), port,
        password.empty() ? nullptr : password.c_str(),
        password.empty() ? 0 : (int)password.size()
    );
    if (result != RakNet::CONNECTION_ATTEMPT_STARTED) {
        LOGE("Connect failed: %d", (int)result);
        return false;
    }
    LOGI("Connecting to %s:%d", host.c_str(), port);
    return true;
}

void RakNetWrapper::disconnect() {
    if (pImpl->peer && pImpl->connected) {
        pImpl->peer->Shutdown(300);
        pImpl->connected = false;
    }
}

bool RakNetWrapper::isConnected() const { return pImpl->connected; }

bool RakNetWrapper::sendPacket(const uint8_t* data, size_t length, bool reliable) {
    if (!pImpl->connected) return false;
    PacketReliability rel = reliable ? RELIABLE_ORDERED : UNRELIABLE;
    return pImpl->peer->Send(
        reinterpret_cast<const char*>(data), (int)length,
        HIGH_PRIORITY, rel, 0,
        pImpl->serverAddress, false
    ) > 0;
}

bool RakNetWrapper::sendPacket(const std::vector<uint8_t>& data, bool reliable) {
    return sendPacket(data.data(), data.size(), reliable);
}

void RakNetWrapper::setPacketCallback(PacketCallback cb)      { pImpl->packetCb = cb; }
void RakNetWrapper::setConnectionCallback(ConnectionCallback cb) { pImpl->connectionCb = cb; }

void RakNetWrapper::tick() {
    RakNet::Packet* packet;
    while ((packet = pImpl->peer->Receive()) != nullptr) {
        uint8_t pid = packet->data[0];
        switch (pid) {
            case ID_CONNECTION_REQUEST_ACCEPTED:
                pImpl->connected     = true;
                pImpl->serverAddress = packet->systemAddress;
                LOGI("Connected to server");
                if (pImpl->connectionCb) pImpl->connectionCb(true, "");
                break;
            case ID_CONNECTION_ATTEMPT_FAILED:
            case ID_NO_FREE_INCOMING_CONNECTIONS:
            case ID_CONNECTION_BANNED:
                pImpl->connected = false;
                LOGE("Connection failed: %d", (int)pid);
                if (pImpl->connectionCb) pImpl->connectionCb(false, "Connection failed");
                break;
            case ID_DISCONNECTION_NOTIFICATION:
            case ID_CONNECTION_LOST:
                pImpl->connected = false;
                LOGI("Disconnected");
                if (pImpl->connectionCb) pImpl->connectionCb(false, "Disconnected");
                break;
            default:
                if (pImpl->packetCb) {
                    IncomingPacket ip;
                    ip.id        = pid;
                    ip.data      = packet->data;
                    ip.length    = packet->length;
                    ip.timestamp = packet->receiveTime;
                    pImpl->packetCb(ip);
                }
                break;
        }
        pImpl->peer->DeallocatePacket(packet);
    }
}

std::string RakNetWrapper::getServerIP() const  { return pImpl->serverIP; }
uint16_t    RakNetWrapper::getServerPort() const { return pImpl->serverPort; }
uint32_t    RakNetWrapper::getPing() const {
    if (!pImpl->connected) return 9999;
    return pImpl->peer->GetAveragePing(pImpl->serverAddress);
}
