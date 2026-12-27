#include "optical/Stm32Board.hpp"
#include "optical/Application.hpp"

volatile GPIO_PinState laser_tx_state = GPIO_PIN_RESET;
volatile GPIO_PinState laser_rx_state = GPIO_PIN_RESET;
volatile uint8_t received_data = 0;
volatile char received_char = 0;
volatile char received_message[optical::MessageSize] = {};
volatile uint8_t rx_complete = 0;

namespace {
optical::Stm32Board board;
optical::Application application(board);
}

extern "C" void App_UART_ReceiveByte(uint8_t data)
{
    application.receiveByte(data);
}

extern "C" void App_Init(void)
{
    application.init();
}

extern "C" void App_Run(void)
{
    application.run();
    const optical::Receiver& rx = application.receiver();
    laser_rx_state = rx.light() ? GPIO_PIN_SET : GPIO_PIN_RESET;
    laser_tx_state = board.readOutput() ? GPIO_PIN_SET : GPIO_PIN_RESET;
    received_data = rx.data();
    received_char = rx.character();
    if (application.takeReceivedMessage()) {
        const char* message = application.receivedMessage();
        for (unsigned i = 0; i < optical::MessageSize; ++i) received_message[i] = message[i];
        rx_complete = 1;
    }
}
