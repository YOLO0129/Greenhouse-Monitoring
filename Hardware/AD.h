#ifndef __AD_H
#define __AD_H

#define AD_LIGHT_SENSOR		0
#define AD_CO2_SENSOR		1
#define AD_SOIL_SENSOR		2

void AD_Init(void);
uint16_t AD_GetValue(uint8_t Sensor);
uint8_t AD_GetPercent(uint8_t Sensor);
uint16_t AD_GetCO2PPM(void);

#endif
