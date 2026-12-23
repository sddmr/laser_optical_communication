#include "app.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

#define MESSAGE_SIZE 100
#define BIT_TIME 100
#define CHAR_GAP 300

volatile GPIO_PinState laser_tx_state, laser_rx_state;
volatile uint8_t received_data = 0;
volatile char received_char = 0;
volatile char received_message[MESSAGE_SIZE] = {0};
volatile uint8_t rx_complete = 0;

static volatile char host_line[MESSAGE_SIZE] = {0};
static volatile uint8_t host_index = 0, host_ready = 0;
static char tx_frame[MESSAGE_SIZE] = {0};
static uint8_t tx_char = 0, tx_bit = 0, tx_state = 0;
static uint32_t tx_timer = 0;
static uint8_t rx_bit = 0, rx_state = 0, frame_index = 0, in_frame = 0;
static uint8_t rx_armed = 0;
static uint32_t rx_timer = 0;
static char rx_frame[MESSAGE_SIZE] = {0};
static char deferred_ack[24] = {0};
static uint8_t alignment_mode = 0;
static uint8_t ack_waiting = 0;
static uint32_t ack_due = 0;

static uint8_t crc8(const char *s)
{
    uint8_t crc = 0;
    while (*s) {
        crc ^= (uint8_t)*s++;
        for (uint8_t i = 0; i < 8; ++i) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
    }
    return crc;
}

static void uart_text(const char *s)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 100);
}

static void laser_write(GPIO_PinState level, uint8_t report)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, level);
    if (report) uart_text(level == GPIO_PIN_SET ? "EV|TXBIT|1\n" : "EV|TXBIT|0\n");
}

static uint8_t queue_frame(const char *body)
{
    if (tx_state != 0 || alignment_mode) return 0;
    uint8_t n = (uint8_t)strlen(body);
    uint8_t crc = crc8(body);
    if (n + 6 >= MESSAGE_SIZE) return 0;
    tx_frame[0] = '~';
    memcpy(tx_frame + 1, body, n);
    n++;
    static const char hex[] = "0123456789ABCDEF";
    tx_frame[n++] = '|'; tx_frame[n++] = hex[crc >> 4]; tx_frame[n++] = hex[crc & 15];
    tx_frame[n++] = '\n'; tx_frame[n] = '\0';
    tx_char = tx_bit = 0;
    laser_write(GPIO_PIN_SET, 1); /* short light mark; next low edge is the start bit */
    tx_timer = HAL_GetTick(); tx_state = 1;
    return 1;
}

static int from_hex(char c) { if (c >= '0' && c <= '9') return c - '0'; if (c >= 'A' && c <= 'F') return c - 'A' + 10; return -1; }

static void handle_frame(char *f)
{
    char *last = strrchr(f, '|');
    if (!last || strlen(last + 1) != 2) { uart_text("EV|BAD_FRAME\n"); return; }
    int h = from_hex(last[1]), l = from_hex(last[2]);
    *last = '\0';
    if (h < 0 || l < 0 || crc8(f) != (uint8_t)((h << 4) | l)) { uart_text("EV|BAD_FRAME\n"); return; }
    if (strncmp(f, "D|", 2) == 0) {
        char *split = strchr(f + 2, '|');
        if (!split) { uart_text("EV|BAD_FRAME\n"); return; }
        *split = '\0';
        uart_text("RX|D|"); uart_text(f + 2); uart_text("|"); uart_text(split + 1); uart_text("\n");
        strncpy((char *)received_message, split + 1, MESSAGE_SIZE - 1); rx_complete = 1;
        char ack[24]; snprintf(ack, sizeof(ack), "K|%s", f + 2);
        strncpy(deferred_ack, ack, sizeof(deferred_ack) - 1); ack_waiting = 1; ack_due = HAL_GetTick() + 2000;
    } else if (strncmp(f, "T|", 2) == 0) {
        uart_text("EV|TEST_RX|"); uart_text(f + 2); uart_text("\n");
        char a[24]; snprintf(a, sizeof(a), "A|%s", f + 2);
        strncpy(deferred_ack, a, sizeof(deferred_ack) - 1); ack_waiting = 1; ack_due = HAL_GetTick() + 2000;
    } else if (strncmp(f, "A|", 2) == 0) {
        uart_text("EV|TEST_ACK|"); uart_text(f + 2); uart_text("\n");
    } else if (strncmp(f, "K|", 2) == 0) {
        uart_text("EV|DATA_ACK|"); uart_text(f + 2); uart_text("\n");
    }
}

void App_UART_ReceiveByte(uint8_t data)
{
    if (data == '\r') return;
    if (data == '\n') { if (host_index && !host_ready) { host_line[host_index] = 0; host_ready = 1; } host_index = 0; }
    else if (host_index < MESSAGE_SIZE - 1) host_line[host_index++] = (char)data;
    else host_index = 0;
}

void App_Init(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    tx_state = rx_state = 0; tx_timer = HAL_GetTick();
}

void App_Run(void)
{
    uint32_t now = HAL_GetTick();
    if (host_ready && tx_state == 0) {
        char command[MESSAGE_SIZE]; __disable_irq(); strncpy(command, (const char *)host_line, MESSAGE_SIZE); host_ready = 0; __enable_irq();
        if (command[0] == 'A' && command[1] == '|') {
            if (command[2] == '1') { alignment_mode = 1; laser_write(GPIO_PIN_SET, 0); uart_text("EV|ALIGN|1\n"); }
            else { alignment_mode = 0; rx_armed = 0; laser_write(GPIO_PIN_RESET, 0); uart_text("EV|ALIGN|0\n"); }
        }
        else if (command[0] == 'D' && command[1] == '|') { if (!queue_frame(command)) uart_text(alignment_mode ? "EV|ALIGN_ACTIVE\n" : "EV|BUSY\n"); }
        else if (command[0] == 'T' && command[1] == '|') { char b[MESSAGE_SIZE]; snprintf(b, sizeof(b), "T|%s", command + 2); if (!queue_frame(b)) uart_text(alignment_mode ? "EV|ALIGN_ACTIVE\n" : "EV|BUSY\n"); }
        else uart_text("EV|BAD_COMMAND\n");
    }
    if (tx_state == 1 && now - tx_timer >= BIT_TIME) {
        tx_timer = now;
        if (tx_bit < 8) { uint8_t v = ((uint8_t)tx_frame[tx_char] >> tx_bit) & 1; laser_write(v ? GPIO_PIN_SET : GPIO_PIN_RESET, 1); ++tx_bit; }
        else { laser_write(GPIO_PIN_SET, 1); tx_state = 2; }
    } else if (tx_state == 2 && now - tx_timer >= CHAR_GAP) {
        ++tx_char; tx_bit = 0;
        if (!tx_frame[tx_char]) { tx_state = 0; laser_write(GPIO_PIN_RESET, 1); uart_text("EV|TX_DONE\n"); }
        else { laser_write(GPIO_PIN_RESET, 1); tx_timer = now; tx_state = 1; }
    }
    if (tx_state == 0 && ack_waiting && !alignment_mode && (int32_t)(now - ack_due) >= 0) {
        char a[24]; strncpy(a, deferred_ack, sizeof(a)); deferred_ack[0] = 0; ack_waiting = 0; queue_frame(a);
    }
    laser_rx_state = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6);
    if (alignment_mode) { rx_state = 0; rx_armed = 0; }
    else if (rx_state == 0 && laser_rx_state == GPIO_PIN_SET) rx_armed = 1;
    else if (rx_state == 0 && rx_armed && laser_rx_state == GPIO_PIN_RESET) { rx_armed = 0; rx_state = 1; rx_bit = 0; received_data = 0; rx_timer = now + BIT_TIME + BIT_TIME / 2; }
    else if (rx_state == 1 && (int32_t)(now - rx_timer) >= 0) { rx_timer += BIT_TIME; uart_text(laser_rx_state == GPIO_PIN_SET ? "EV|RXBIT|1\n" : "EV|RXBIT|0\n"); if (laser_rx_state == GPIO_PIN_SET) received_data |= (uint8_t)(1U << rx_bit); if (++rx_bit == 8) rx_state = 2; }
    else if (rx_state == 2 && (int32_t)(now - rx_timer) >= 0) {
        if (laser_rx_state == GPIO_PIN_SET) {
            char c = (char)received_data; received_char = c; HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
            if (c == '~') { in_frame = 1; frame_index = 0; }
            else if (in_frame && c == '\n') { rx_frame[frame_index] = 0; handle_frame(rx_frame); in_frame = 0; }
            else if (in_frame && frame_index < MESSAGE_SIZE - 1) rx_frame[frame_index++] = c;
            else if (in_frame) in_frame = 0;
        }
        rx_state = 0;
    }
    laser_tx_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
}
