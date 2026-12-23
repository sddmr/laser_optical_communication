#ifndef APP_H
#define APP_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

extern UART_HandleTypeDef huart2;

// Lazer durumları
extern volatile GPIO_PinState laser_tx_state;
extern volatile GPIO_PinState laser_rx_state;

// Alınan optik veri
extern volatile uint8_t received_data;
extern volatile char received_char;
extern volatile char received_message[100];
extern volatile uint8_t rx_complete;

// UART üzerinden gelen veri
void App_UART_ReceiveByte(uint8_t data);

// Uygulama fonksiyonları
void App_Init(void);
void App_Run(void);

#ifdef __cplusplus
}
#endif

#endif
