#include "app.h"
#include "main.h"
#include <stdint.h>
#include <cstring>

char text[] = "merhaba";

void App_Init(void)
{

}

void App_Run(void)
{

    for (size_t text_index = 0; text_index < strlen(text); text_index++)
    {
        uint8_t char_text = text[text_index];

        for (int next = 7; next >= 0; next--)
        {
            uint8_t bit = (char_text >> next) & 1;

            if (bit == 1)
            {
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
            }
            else
            {
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
            }

            HAL_Delay(100);
        }
    }

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_Delay(1000);
}
