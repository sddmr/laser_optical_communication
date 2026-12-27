#pragma once
#include "Interfaces.hpp"

namespace optical {
class Receiver {
    enum class State { Idle, Bits, Stop };
    Board& board;
    State state = State::Idle;
    bool armed = false, inFrame = false;
    unsigned bit = 0, index = 0;
    uint8_t value = 0;
    char lastChar = 0;
    bool lastLight = false;
    uint32_t timer = 0;
    char frame[MessageSize] = {};
    void (*onFrame)(void*, char*);
    void* context;
public:
    Receiver(Board& b, void (*callback)(void*, char*), void* ctx);
    uint8_t data() const;
    char character() const;
    bool light() const;
    void disarm();
    void run(uint32_t now, bool alignment);
};
}
