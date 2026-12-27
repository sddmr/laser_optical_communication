#include "optical/HostInput.hpp"

namespace optical {
void HostInput::receive(uint8_t data)
{
    if (data == '\r') return;
    if (data == '\n') {
        if (index && !ready) { line[index] = 0; ready = true; }
        index = 0;
    } else if (!ready) {
        if (index < MessageSize - 1) line[index++] = static_cast<char>(data);
        else index = 0;
    }
}

bool HostInput::take(Board& board, char (&out)[MessageSize])
{
    board.enterCritical();
    bool available = ready;
    if (available) {
        for (unsigned i = 0; i < MessageSize; ++i) {
            out[i] = line[i];
            if (!out[i]) break;
        }
        ready = false;
    }
    board.leaveCritical();
    return available;
}
}
