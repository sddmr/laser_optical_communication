#include "optical/FrameCodec.hpp"
#include <string.h>

namespace optical {
uint8_t FrameCodec::crc8(const char* s) {
    uint8_t crc = 0;
    while (*s) {
        crc ^= static_cast<uint8_t>(*s++);
        for (unsigned i = 0; i < 8; ++i)
            crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x07) : static_cast<uint8_t>(crc << 1);
    }
    return crc;
}
int FrameCodec::hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
bool FrameCodec::encode(const char* body, char (&out)[MessageSize]) {
    size_t n = strlen(body);
    if (n + 6 >= MessageSize) return false;
    uint8_t crc = crc8(body);
    static const char hex[] = "0123456789ABCDEF";
    out[0] = '~';
    memcpy(out + 1, body, n);
    ++n;
    out[n++] = '|'; out[n++] = hex[crc >> 4]; out[n++] = hex[crc & 15];
    out[n++] = '\n'; out[n] = 0;
    return true;
}
bool FrameCodec::validate(char* frame) {
    char* last = strrchr(frame, '|');
    if (!last || strlen(last + 1) != 2) return false;
    int h = hexValue(last[1]), l = hexValue(last[2]);
    *last = 0;
    return h >= 0 && l >= 0 && crc8(frame) == ((h << 4) | l);
}
}
