#include "stm32f10x.h"
#include "Delay.h"
#include "DHT11.h"

static void DHT11_OutputMode(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

static void DHT11_InputMode(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

static uint8_t DHT11_WaitLevel(uint8_t Level)
{
	uint16_t Timeout = 0;
	
	while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == Level)
	{
		Delay_us(1);
		Timeout ++;
		if (Timeout > 300)
		{
			return 0;
		}
	}
	
	return 1;
}

static uint8_t DHT11_ReadFailed(void)
{
	DHT11_OutputMode();
	GPIO_SetBits(GPIOB, GPIO_Pin_11);
	return 0;
}

void DHT11_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	DHT11_OutputMode();
	GPIO_SetBits(GPIOB, GPIO_Pin_11);
}

uint8_t DHT11_ReadData(uint8_t *Temperature, uint8_t *Humidity)
{
	uint8_t i;
	uint8_t j;
	uint8_t Data[5] = {0, 0, 0, 0, 0};
	
	DHT11_OutputMode();
	GPIO_ResetBits(GPIOB, GPIO_Pin_11);
	Delay_ms(20);
	GPIO_SetBits(GPIOB, GPIO_Pin_11);
	Delay_us(30);
	DHT11_InputMode();
	
	if (!DHT11_WaitLevel(1) || !DHT11_WaitLevel(0) || !DHT11_WaitLevel(1))
	{
		return DHT11_ReadFailed();
	}
	
	for (i = 0; i < 5; i ++)
	{
		for (j = 0; j < 8; j ++)
		{
			Data[i] <<= 1;
			if (!DHT11_WaitLevel(0))
			{
				return DHT11_ReadFailed();
			}
			Delay_us(40);
			if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 1)
			{
				Data[i] |= 0x01;
				if (!DHT11_WaitLevel(1))
				{
					return DHT11_ReadFailed();
				}
			}
		}
	}
	
	DHT11_OutputMode();
	GPIO_SetBits(GPIOB, GPIO_Pin_11);
	
	if ((uint8_t)(Data[0] + Data[1] + Data[2] + Data[3]) != Data[4])
	{
		return 0;
	}
	
	*Humidity = Data[0];
	*Temperature = Data[2];
	return 1;
}
