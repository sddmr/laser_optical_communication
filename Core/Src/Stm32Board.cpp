#include "optical/Stm32Board.hpp"
#include <string.h>

namespace optical {
uint32_t Stm32Board::tick() { return HAL_GetTick(); }
bool Stm32Board::readLight() { return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET; }
bool Stm32Board::readOutput() { return HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET; }
void Stm32Board::writeLight(bool on) { HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, on ? GPIO_PIN_SET : GPIO_PIN_RESET); }
void Stm32Board::setIndicator(bool on) { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, on ? GPIO_PIN_SET : GPIO_PIN_RESET); }
void Stm32Board::report(const char* text) {
    HAL_UART_Transmit(&huart2, reinterpret_cast<uint8_t*>(const_cast<char*>(text)),
                      static_cast<uint16_t>(strlen(text)), 100);
}
void Stm32Board::enterCritical() { savedPrimask = __get_PRIMASK(); __disable_irq(); }
void Stm32Board::leaveCritical() { __set_PRIMASK(savedPrimask); }
}
