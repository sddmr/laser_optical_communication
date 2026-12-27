#include "optical/Receiver.hpp"

namespace optical {
Receiver::Receiver(Board& b, void (*callback)(void*, char*), void* ctx)
    : board(b), onFrame(callback), context(ctx) {}

uint8_t Receiver::data() const
{
    return value;
}

char Receiver::character() const
{
    return lastChar;
}

bool Receiver::light() const
{
    return lastLight;
}

void Receiver::disarm()
{
    armed = false;
}

void Receiver::run(uint32_t now, bool alignment)
{
    bool light = board.readLight();
    lastLight = light;
    if (alignment) { state = State::Idle; armed = false; }
    else if (state == State::Idle && light) armed = true;
    else if (state == State::Idle && armed && !light) {
        armed = false; state = State::Bits; bit = 0; value = 0;
        timer = now + BitTime + BitTime / 2;
    } else if (state == State::Bits && static_cast<int32_t>(now - timer) >= 0) {
        timer += BitTime;
        board.report(light ? "EV|RXBIT|1\n" : "EV|RXBIT|0\n");
        if (light) value |= static_cast<uint8_t>(1U << bit);
        if (++bit == 8) state = State::Stop;
    } else if (state == State::Stop && static_cast<int32_t>(now - timer) >= 0) {
        if (light) {
            char c = static_cast<char>(value);
            lastChar = c; board.setIndicator(true);
            if (c == '~') { inFrame = true; index = 0; }
            else if (inFrame && c == '\n') { frame[index] = 0; onFrame(context, frame); inFrame = false; }
            else if (inFrame && index < MessageSize - 1) frame[index++] = c;
            else if (inFrame) inFrame = false;
        }
        state = State::Idle;
    }
}
}
