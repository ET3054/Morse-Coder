/* Host-Simulation: minimale HAL-Nachbildung */
#ifndef MAIN_H
#define MAIN_H
#include <stdint.h>
#include <stddef.h>
typedef enum { HAL_OK = 0, HAL_ERROR = 1 } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1 } GPIO_PinState;
typedef struct { int id; } GPIO_TypeDef;
extern GPIO_TypeDef sim_gpioa, sim_gpiob;
#define GPIOA (&sim_gpioa)
#define GPIOB (&sim_gpiob)
#define GPIO_PIN_0 0x0001u
#define GPIO_PIN_1 0x0002u
#define GPIO_PIN_5 0x0020u
#define GPIO_PIN_6 0x0040u
#define GPIO_PIN_7 0x0080u
typedef struct { uint32_t Pin, Mode, Pull, Speed; } GPIO_InitTypeDef;
#define GPIO_MODE_INPUT 0
#define GPIO_MODE_ANALOG 1
#define GPIO_MODE_OUTPUT_PP 2
#define GPIO_NOPULL 0
#define GPIO_PULLUP 1
#define GPIO_SPEED_FREQ_LOW 0
#define __HAL_RCC_GPIOA_CLK_ENABLE() do{}while(0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() do{}while(0)
void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *g);
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin);
typedef struct { int dummy; } I2C_HandleTypeDef;
typedef struct { int dummy; } ADC_HandleTypeDef;
typedef struct { uint32_t Channel, Rank, SamplingTime; } ADC_ChannelConfTypeDef;
#define ADC_CHANNEL_6 6u
#define ADC_CHANNEL_7 7u
#define ADC_REGULAR_RANK_1 1u
#define ADC_SAMPLETIME_55CYCLES_5 5u
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *h, ADC_ChannelConfTypeDef *c);
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *h);
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *h, uint32_t t);
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *h);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *h);
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *h);
typedef struct { int dummy; } USART_TypeDef;
extern USART_TypeDef sim_usart1;
#define USART1 (&sim_usart1)
#define HAL_UART_STATE_READY 0x20u
typedef struct { USART_TypeDef *Instance; volatile uint32_t RxState; } UART_HandleTypeDef;
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *h, uint8_t *d, uint16_t n, uint32_t t);
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *d, uint16_t n);
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t ms);
typedef struct { volatile uint32_t VAL; } SysTick_Type;
extern SysTick_Type sim_systick;
#define SysTick (&sim_systick)
#endif
