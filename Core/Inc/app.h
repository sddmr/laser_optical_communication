#ifndef APP_H
#define APP_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif




extern volatile GPIO_PinState laser_tx_state;

extern volatile GPIO_PinState laser_rx_state;

extern volatile uint8_t received_data;

extern volatile char received_char;

extern volatile char received_message[30];

extern volatile uint8_t rx_complete;

void App_Init(void);
void App_Run(void);

#ifdef __cplusplus
}
#endif

#endif
