#ifndef __GREENHOUSE_IO_H
#define __GREENHOUSE_IO_H

/* 继电器模块若为低电平有效，可把对应宏改为 0 */
#define GREENHOUSE_LIGHT_ON_LEVEL	1
#define GREENHOUSE_ALARM_ON_LEVEL	1
#define GREENHOUSE_PUMP_ON_LEVEL	1
#define GREENHOUSE_SHADE_ON_LEVEL	1
#define GREENHOUSE_FAN_ON_LEVEL		1

typedef enum
{
	GREENHOUSE_KEY_NONE = 0,
	GREENHOUSE_KEY_BACK,
	GREENHOUSE_KEY_LIGHT,
	GREENHOUSE_KEY_DOWN,
	GREENHOUSE_KEY_UP,
	GREENHOUSE_KEY_FAN,
	GREENHOUSE_KEY_OK,
	GREENHOUSE_KEY_SHADE,
	GREENHOUSE_KEY_PUMP
} GreenhouseKey_t;

void GreenhouseIO_Init(void);
GreenhouseKey_t GreenhouseKey_GetNum(void);

void Greenhouse_SetLight(uint8_t State);
void Greenhouse_SetAlarm(uint8_t State);
void Greenhouse_SetPump(uint8_t State);
void Greenhouse_SetShade(uint8_t State);
void Greenhouse_SetFan(uint8_t State);

uint8_t Greenhouse_GetLight(void);
uint8_t Greenhouse_GetAlarm(void);
uint8_t Greenhouse_GetPump(void);
uint8_t Greenhouse_GetShade(void);
uint8_t Greenhouse_GetFan(void);

#endif
