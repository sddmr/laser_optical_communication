#include "app.h"
#include "main.h"

// DURUM DEĞİŞKENLERİ
volatile GPIO_PinState laser_tx_state;
volatile GPIO_PinState laser_rx_state;

volatile uint8_t received_data = 0;
volatile char received_char = 0;
volatile char received_message[30] = {0};
volatile uint8_t rx_complete = 0;

// GÖNDERİLECEK MESAJ
char tx_message[] = "gokdnz";

// TRANSMITTER
uint8_t tx_char_index = 0;
uint8_t tx_bit_index = 0;
uint8_t tx_state = 0;
uint32_t tx_timer = 0;

// RECEIVER
uint8_t rx_bit_index = 0;
uint8_t rx_state = 0;
uint8_t message_index = 0;
uint32_t rx_timer = 0;

#define BIT_TIME 100
#define CHAR_GAP 300

void App_Init(void)
{
    // Başlangıç durumları
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);

    tx_timer = HAL_GetTick();
}

void App_Run(void)
{
    uint32_t now = HAL_GetTick();

    // =================================
    // TRANSMITTER
    // =================================

    if (tx_state == 0)
    {
        if (tx_message[tx_char_index] == '\0')
        {
            tx_char_index = 0;
        }

        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

        tx_bit_index = 0;
        tx_timer = now;
        tx_state = 1;
    }

    else if (tx_state == 1 && now - tx_timer >= BIT_TIME)
    {
        tx_timer = now;

        if (tx_bit_index < 8)
        {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0,
                (tx_message[tx_char_index] & (1 << tx_bit_index))
                ? GPIO_PIN_SET : GPIO_PIN_RESET);

            tx_bit_index++;
        }
        else
        {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);

            tx_timer = now;
            tx_state = 2;
        }
    }

    else if (tx_state == 2 && now - tx_timer >= CHAR_GAP)
    {
        tx_char_index++;
        tx_state = 0;
    }

    // =================================
    // RECEIVER
    // =================================

    laser_rx_state = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6);

    // Start bit
    if (rx_state == 0 && laser_rx_state == GPIO_PIN_RESET)
    {
        rx_state = 1;
        rx_bit_index = 0;
        received_data = 0;

        rx_timer = now + BIT_TIME + BIT_TIME / 2;
    }

    // Data bits
    else if (rx_state == 1 && (int32_t)(now - rx_timer) >= 0)
    {
        rx_timer += BIT_TIME;

        if (laser_rx_state == GPIO_PIN_SET)
        {
            received_data |= (1 << rx_bit_index);
        }

        rx_bit_index++;

        if (rx_bit_index == 8)
        {
            rx_state = 2;
        }
    }

    // Stop bit
    else if (rx_state == 2 && (int32_t)(now - rx_timer) >= 0)
    {
        if (laser_rx_state == GPIO_PIN_SET)
        {
            received_char = (char)received_data;

            if (message_index < 29)
            {
                received_message[message_index++] = received_char;
                received_message[message_index] = '\0';
            }

            rx_complete = 1;
        }

        rx_state = 0;
    }

    // =================================
    // LED KONTROLÜ
    // =================================

    laser_tx_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2,
        laser_tx_state == GPIO_PIN_SET ? GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3,
        laser_rx_state == GPIO_PIN_SET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
