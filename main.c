#include "main.h"
#include "cmsis_os.h"
#include <string.h>
#include <stdio.h>

ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;

UART_HandleTypeDef huart2;

osThreadId defaultTaskHandle;
osThreadId TemptaskHandle;
osThreadId PotHandle;
osThreadId logHandle;
osThreadId ledHandle;

QueueHandle_t xTempQ;

TimerHandle_t blinkTimer;

SemaphoreHandle_t xThresholdMtx;

int32_t temp_threshold = 20;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_ADC2_Init(void);
void StartDefaultTask(void const *argument);
void Startlm35(void const *argument);
void Startpot(void const *argument);
void Startlog(void const *argument);
void Startled(void const *argument);

void BlinkCallback(TimerHandle_t xTimer)
{
    (void)xTimer; 
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0);
}

static float LM35_ReadCelsius_Polling(float vdda)
{
    if (HAL_ADC_Start(&hadc1) != HAL_OK)
        return -1000.0f;

    if (HAL_ADC_PollForConversion(&hadc1, 20) != HAL_OK) {
        HAL_ADC_Stop(&hadc1);
        return -1001.0f;
    }

    uint16_t raw = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    float volts = (raw * vdda) / 4095.0f;
    float tempC = volts * 100.0f;
    return tempC;
}

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();
    MX_ADC2_Init();

    osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
    defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

    osThreadDef(Temptask, Startlm35, osPriorityNormal, 0, 128);
    TemptaskHandle = osThreadCreate(osThread(Temptask), NULL);

    osThreadDef(Pottask, Startpot, osPriorityNormal, 0, 256);
    PotHandle = osThreadCreate(osThread(Pottask), NULL);

    osThreadDef(logtask, Startlog, osPriorityNormal, 0, 256);
    logHandle = osThreadCreate(osThread(logtask), NULL);

    osThreadDef(ledtask, Startled, osPriorityNormal, 0, 256);
    ledHandle = osThreadCreate(osThread(ledtask), NULL);

    blinkTimer = xTimerCreate("Blink", pdMS_TO_TICKS(2000), pdTRUE, 0, BlinkCallback);

    xTempQ = xQueueCreate(1, sizeof(int32_t));
    xThresholdMtx = xSemaphoreCreateMutex();

    osKernelStart();

    while (1) {
        
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 180;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_10;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_ADC2_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc2.Instance = ADC2;
    hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc2.Init.Resolution = ADC_RESOLUTION_12B;
    hadc2.Init.ScanConvMode = DISABLE;
    hadc2.Init.ContinuousConvMode = DISABLE;
    hadc2.Init.DiscontinuousConvMode = DISABLE;
    hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc2.Init.NbrOfConversion = 1;
    hadc2.Init.DMAContinuousRequests = DISABLE;
    hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    if (HAL_ADC_Init(&hadc2) != HAL_OK) {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_11;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES; 
    if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART2_UART_Init(void)
{
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOH_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_5, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void StartDefaultTask(void const *argument)
{
    for (;;)
        osDelay(2000);
}

void Startlm35(void const *argument)
{
    const float vdda = 3.30f;

    for (;;)
    {
        float tC = LM35_ReadCelsius_Polling(vdda);
        int t_int = (int)(tC + (tC >= 0 ? 0.5f : -0.5f));

        xQueueOverwrite(xTempQ, &t_int);
        osDelay(4000);
    }
}

void Startlog(void const *argument)
{
    int t_int;
    char buf[32];

    for (;;)
    {
        if (xQueueReceive(xTempQ, &t_int, portMAX_DELAY) == pdPASS)
        {
            int n = snprintf(buf, sizeof(buf), "T=%d C\r\n", t_int);
            if (n > 0)
                HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)n, HAL_MAX_DELAY);
        }
    }
}

void Startled(void const *argument)
{
    (void)argument;

    for (;;)
    {
        int32_t tempC;

        if (xQueuePeek(xTempQ, &tempC, portMAX_DELAY) == pdPASS)
        {
            int32_t thr;

            xSemaphoreTake(xThresholdMtx, portMAX_DELAY);
            thr = temp_threshold;
            xSemaphoreGive(xThresholdMtx);

            if (tempC > thr)
            {
                if (xTimerIsTimerActive(blinkTimer) == pdFALSE)
                    (void)xTimerStart(blinkTimer, 0);
            }
            else
            {
                if (xTimerIsTimerActive(blinkTimer) != pdFALSE)
                    (void)xTimerStop(blinkTimer, 0);

                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void Startpot(void const *argument)
{
    (void)argument;
    char buf[64];

    for (;;)
    {
        if (HAL_ADC_Start(&hadc2) == HAL_OK)
        {
            if (HAL_ADC_PollForConversion(&hadc2, 10) == HAL_OK)
            {
                uint16_t raw = (uint16_t)HAL_ADC_GetValue(&hadc2);
                HAL_ADC_Stop(&hadc2);

                uint32_t pct = ((uint32_t)raw * 100u + 2047u) / 4095u;

                int32_t new_thr = 20 + ((pct * (35 - 20)) / 100);
                xSemaphoreTake(xThresholdMtx, portMAX_DELAY);
                temp_threshold = new_thr;
                xSemaphoreGive(xThresholdMtx);

                int n = snprintf(buf, sizeof(buf),
                                 "POT raw=%u, %lu%% -> Thr=%ld C\r\n",
                                 raw, (unsigned long)pct, (long)new_thr);
                HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)n, 100);
            }
            else
            {
                HAL_ADC_Stop(&hadc2);
                const char *e = "ADC poll timeout\r\n";
                HAL_UART_Transmit(&huart2, (uint8_t *)e, (uint16_t)strlen(e), 100);
            }
        }
        else
        {
            const char *e = "ADC start error\r\n";
            HAL_UART_Transmit(&huart2, (uint8_t *)e, (uint16_t)strlen(e), 100);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
        HAL_IncTick();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif
