#include "optical/Transmitter.hpp"

namespace optical {
void Transmitter::light(bool on)
{
    board.writeLight(on);
    board.report(on ? "EV|TXBIT|1\n" : "EV|TXBIT|0\n");
}

Transmitter::Transmitter(Board& b) : board(b)
{}

bool Transmitter::busy() const
{
    return state != State::Idle;
}

bool Transmitter::start(const char* body)
{
    if (busy() || !FrameCodec::encode(body, frame)) return false;
    character = bit = 0;
    light(true);
    timer = board.tick(); state = State::Bits;
    return true;
}

void Transmitter::run(uint32_t now)
{
    if (state == State::Bits && now - timer >= BitTime) {
        timer = now;
        if (bit < 8) {
            light((static_cast<uint8_t>(frame[character]) >> bit) & 1);
            ++bit;
        } else { light(true); state = State::Gap; }
    } else if (state == State::Gap && now - timer >= CharGap) {
        ++character; bit = 0;
        if (!frame[character]) {
            state = State::Idle; light(false); board.report("EV|TX_DONE\n");
        } else { light(false); timer = now; state = State::Bits; }
    }
}
}
