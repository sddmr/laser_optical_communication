#pragma once
#include "Interfaces.hpp"
#include "app.h"

namespace optical {
class Stm32Board final : public Board {
    uint32_t savedPrimask = 0;
public:
    uint32_t tick() override;
    bool readLight() override;
    bool readOutput() override;
    void writeLight(bool on) override;
    void setIndicator(bool on) override;
    void report(const char* text) override;
    void enterCritical() override;
    void leaveCritical() override;
};
}
