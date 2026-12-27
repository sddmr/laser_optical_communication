#pragma once
#include "FrameCodec.hpp"

namespace optical {
class Transmitter {
    enum class State { Idle, Bits, Gap };
    Board& board;
    State state = State::Idle;
    char frame[MessageSize] = {};
    unsigned character = 0, bit = 0;
    uint32_t timer = 0;
    void light(bool on);
public:
    explicit Transmitter(Board& b);
    bool busy() const;
    bool start(const char* body);
    void run(uint32_t now);
};
}
