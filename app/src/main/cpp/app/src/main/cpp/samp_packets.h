#pragma once
#include <cstdint>

#define ID_SAMP_INIT                0xA8
#define ID_AUTH_KEY                 0x11
#define ID_CLIENT_JOIN              0x19
#define ID_PLAYER_SYNC              0xA1
#define ID_VEHICLE_SYNC             0xA5
#define ID_CHAT_MESSAGE             0x65
#define ID_SERVER_MESSAGE           0x64
#define ID_CONNECTION_REJECTED      0x6
#define ID_PLAYER_DIALOG            0x93
#define ID_SHOW_PLAYER_DIALOG       0x9A
#define ID_PLAYER_LIST              0x9B
#define ID_PLAYER_DISCONNECTED      0x9C
#define ID_PLAYER_CONNECTED         0x9D
#define ID_KICK_PLAYER              0x17

#define SAMP_VERSION_COOKIE         0x5F4F4D61
#define SAMP_VERSION_STRING         "0.3.7"
#define SAMP_MAX_PLAYERS            1000
#define SAMP_MAX_MESSAGE_LEN        144

#pragma pack(push, 1)

struct SAMPAuthPacket {
    uint8_t  packet_id;
    uint32_t version_cookie;
    uint8_t  mod;
    uint8_t  nickname_len;
    char     nickname[25];
    uint8_t  client_ver_len;
    char     client_ver[9];
};

struct SAMPChatPacket {
    uint8_t  packet_id;
    uint8_t  message_len;
    char     message[SAMP_MAX_MESSAGE_LEN];
};

struct SAMPServerMessage {
    uint8_t  packet_id;
    uint32_t color;
    uint8_t  message_len;
    char     message[SAMP_MAX_MESSAGE_LEN];
};

struct SAMPPlayerInfo {
    uint16_t player_id;
    uint8_t  nickname_len;
    char     nickname[25];
    uint32_t color;
    uint8_t  score_bytes[4];
};

struct SAMPDialogPacket {
    uint8_t  packet_id;
    uint16_t dialog_id;
    uint8_t  dialog_style;
    uint8_t  title_len;
    char     title[64];
    uint8_t  button1_len;
    char     button1[32];
    uint8_t  button2_len;
    char     button2[32];
    uint16_t info_len;
    char     info[4096];
};

#pragma pack(pop)
