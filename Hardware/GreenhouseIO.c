#include "stm32f10x.h"
#include "Delay.h"
#include "GreenhouseIO.h"

static uint8_t LightState;
static uint8_t AlarmState;
static uint8_t PumpState;
static uint8_t ShadeState;
static uint8_t FanState;
static uint8_t KeyLastState[8] = {1, 1, 1, 1, 1, 1, 1, 1};

static void Greenhouse_WriteOutput(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t State, uint8_t OnLevel)
{
	if (State)
	{
		GPIO_WriteBit(GPIOx, GPIO_Pin, (BitAction)OnLevel);
	}
	else
	{
		GPIO_WriteBit(GPIOx, GPIO_Pin, (BitAction)!OnLevel);
	}
}

static uint8_t Greenhouse_ReadKey(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t KeyIndex)
{
	uint8_t NowState = GPIO_ReadInputDataBit(GPIOx, GPIO_Pin);
	uint8_t KeyPressed = 0;
	
	if ((KeyLastState[KeyIndex] == 1) && (NowState == 0))
	{
		Delay_ms(10);
		if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == 0)
		{
			KeyPressed = 1;
		}
	}
	
	KeyLastState[KeyIndex] = NowState;
	return KeyPressed;
}

void GreenhouseIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	/* 按键低电平有效，使用上拉输入 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_10 |
								  GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	Greenhouse_SetLight(0);
	Greenhouse_SetAlarm(0);
	Greenhouse_SetPump(0);
	Greenhouse_SetShade(0);
	Greenhouse_SetFan(0);
}

GreenhouseKey_t GreenhouseKey_GetNum(void)
{
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_0, 0)) { return GREENHOUSE_KEY_BACK; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_1, 1)) { return GREENHOUSE_KEY_LIGHT; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_10, 2)) { return GREENHOUSE_KEY_DOWN; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_12, 3)) { return GREENHOUSE_KEY_UP; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_13, 4)) { return GREENHOUSE_KEY_FAN; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_14, 5)) { return GREENHOUSE_KEY_OK; }
	if (Greenhouse_ReadKey(GPIOB, GPIO_Pin_15, 6)) { return GREENHOUSE_KEY_SHADE; }
	if (Greenhouse_ReadKey(GPIOA, GPIO_Pin_2, 7)) { return GREENHOUSE_KEY_PUMP; }
	
	return GREENHOUSE_KEY_NONE;
}

void Greenhouse_SetLight(uint8_t State)
{
	LightState = State;
	Greenhouse_WriteOutput(GPIOB, GPIO_Pin_6, State, GREENHOUSE_LIGHT_ON_LEVEL);
}

void Greenhouse_SetAlarm(uint8_t State)
{
	AlarmState = State;
	Greenhouse_WriteOutput(GPIOB, GPIO_Pin_7, State, GREENHOUSE_ALARM_ON_LEVEL);
}

void Greenhouse_SetPump(uint8_t State)
{
	PumpState = State;
	Greenhouse_WriteOutput(GPIOA, GPIO_Pin_7, State, GREENHOUSE_PUMP_ON_LEVEL);
}

void Greenhouse_SetShade(uint8_t State)
{
	ShadeState = State;
	Greenhouse_WriteOutput(GPIOA, GPIO_Pin_5, State, GREENHOUSE_SHADE_ON_LEVEL);
}

void Greenhouse_SetFan(uint8_t State)
{
	FanState = State;
	Greenhouse_WriteOutput(GPIOA, GPIO_Pin_6, State, GREENHOUSE_FAN_ON_LEVEL);
}

uint8_t Greenhouse_GetLight(void) { return LightState; }
uint8_t Greenhouse_GetAlarm(void) { return AlarmState; }
uint8_t Greenhouse_GetPump(void) { return PumpState; }
uint8_t Greenhouse_GetShade(void) { return ShadeState; }
uint8_t Greenhouse_GetFan(void) { return FanState; }
