#pragma once
#include <stdint.h>

namespace optical {
constexpr unsigned MessageSize = 100;
constexpr uint32_t BitTime = 100;
constexpr uint32_t CharGap = 300;

class Board {
public:
    virtual uint32_t tick() = 0;
    virtual bool readLight() = 0;
    virtual bool readOutput() = 0;
    virtual void writeLight(bool on) = 0;
    virtual void setIndicator(bool on) = 0;
    virtual void report(const char* text) = 0;
    virtual void enterCritical() = 0;
    virtual void leaveCritical() = 0;
protected:
    ~Board() = default;
};
}
