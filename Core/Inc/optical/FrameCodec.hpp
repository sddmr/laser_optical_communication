#pragma once
#include "Interfaces.hpp"

namespace optical {
class FrameCodec {
    static int hexValue(char c);
public:
    static uint8_t crc8(const char* s);
    static bool encode(const char* body, char (&out)[MessageSize]);
    static bool validate(char* frame);
};
}
