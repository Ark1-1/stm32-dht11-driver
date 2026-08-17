#include "main.h"
#include <stdio.h>

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
void DWT_Init(void);
void delay_us(uint32_t us);
void DHT11_Start(void);
uint8_t DHT11_Check_Response(void);
uint8_t DHT11_Read(void);
void Error_Handler(void);

int __io_putchar(int ch)
{
    ITM_SendChar(ch);
    return ch;
}

void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void delay_us(uint32_t us)
{
    uint32_t startTicks = DWT->CYCCNT;
    uint32_t targetTicks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - startTicks) < targetTicks);
}

void DHT11_Start(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_RESET);
    HAL_Delay(18); // Needs interrupts enabled to run
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_10, GPIO_PIN_SET);
    delay_us(30);

    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

uint8_t DHT11_Check_Response(void)
{
    uint8_t response = 0;
    delay_us(40);

    if (!HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10))
    {
        delay_us(80);
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10)) response = 1;
    }

    uint32_t timeout = 10000;
    while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10))
    {
        if (--timeout == 0) return 0;
    }

    return response;
}

uint8_t DHT11_Read(void)
{
    uint8_t i, value = 0;
    for (i = 0; i < 8; i++)
    {
        uint32_t timeout = 10000;
        while (!HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10))
        {
            if (--timeout == 0) return 0;
        }

        delay_us(40);
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10))
        {
            value |= (1 << (7 - i));
        }

        timeout = 10000;
        while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10))
        {
            if (--timeout == 0) break;
        }
    }
    return value;
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    DWT_Init();

    uint8_t Rh_byte1, Rh_byte2, Temp_byte1, Temp_byte2, CheckSum;

    while (1)
    {
        DHT11_Start();

        __disable_irq(); // Turn off interrupts AFTER DHT11_Start

        if (DHT11_Check_Response())
        {
            Rh_byte1   = DHT11_Read();
            Rh_byte2   = DHT11_Read();
            Temp_byte1 = DHT11_Read();
            Temp_byte2 = DHT11_Read();
            CheckSum   = DHT11_Read();

            __enable_irq();

            if (Rh_byte1 == 0 && Temp_byte1 == 0 && CheckSum == 0)
            {
                printf("Read Timeout / Bad Data\r\n");
            }
            else if ((uint8_t)(Rh_byte1 + Rh_byte2 + Temp_byte1 + Temp_byte2) == CheckSum)
            {
                printf("Temp: %d C | Humidity: %d %%\r\n", Temp_byte1, Rh_byte1);
            }
            else
            {
                printf("Checksum Error!\r\n");
            }
        }
        else
        {
            __enable_irq();
            printf("No Response!\r\n");
        }

        HAL_Delay(2000);
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
