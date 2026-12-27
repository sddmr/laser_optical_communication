#pragma once
#include "Interfaces.hpp"

namespace optical {
class HostInput {
    volatile char line[MessageSize] = {};
    volatile uint8_t index = 0;
    volatile bool ready = false;
public:
    void receive(uint8_t data);
    bool take(Board& board, char (&out)[MessageSize]);
};
}
