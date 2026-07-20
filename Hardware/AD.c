#include "stm32f10x.h"
#include "AD.h"

void AD_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);
	
	/* PA0:光照  PA1:CO2  PA4:土壤湿度 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_NbrOfChannel = 1;
	ADC_Init(ADC1, &ADC_InitStructure);
	
	ADC_Cmd(ADC1, ENABLE);
	ADC_ResetCalibration(ADC1);
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);
	ADC_StartCalibration(ADC1);
	while (ADC_GetCalibrationStatus(ADC1) == SET);
}

uint16_t AD_GetValue(uint8_t Sensor)
{
	uint8_t Channel;
	
	if (Sensor == AD_CO2_SENSOR)
	{
		Channel = ADC_Channel_1;
	}
	else if (Sensor == AD_SOIL_SENSOR)
	{
		Channel = ADC_Channel_4;
	}
	else
	{
		Channel = ADC_Channel_0;
	}
	
	ADC_RegularChannelConfig(ADC1, Channel, 1, ADC_SampleTime_55Cycles5);
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
	
	return ADC_GetConversionValue(ADC1);
}

uint8_t AD_GetPercent(uint8_t Sensor)
{
	return (uint8_t)((uint32_t)AD_GetValue(Sensor) * 100 / 4095);
}

uint16_t AD_GetCO2PPM(void)
{
	return (uint16_t)((uint32_t)AD_GetValue(AD_CO2_SENSOR) * 2000 / 4095);
}
