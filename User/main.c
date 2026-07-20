#include "stm32f10x.h"
#include "Delay.h"
#include "AD.h"
#include "DHT11.h"
#include "GreenhouseIO.h"
#include "OLED.h"
#include "Serial.h"

#define LOOP_PERIOD_MS			20
#define DISPLAY_PERIOD_MS		100
#define DHT11_PERIOD_MS		200
#define REPORT_PERIOD_MS		1000

typedef enum
{
	MODE_AUTO = 0,
	MODE_MANUAL,
	MODE_SET
} SystemMode_t;

typedef enum
{
	SCREEN_MENU = 0,
	SCREEN_AUTO,
	SCREEN_MANUAL,
	SCREEN_SET
} Screen_t;

typedef enum
{
	SET_TEMP_HIGH = 0,
	SET_TEMP_LOW,
	SET_HUMI_HIGH,
	SET_HUMI_LOW,
	SET_SOIL_LOW,
	SET_CO2_HIGH,
	SET_LIGHT_LOW,
	SET_LIGHT_HIGH,
	SET_EXIT
} SetItem_t;

typedef enum
{
	CN_MO = 0, CN_SHI, CN_ZI, CN_DONG, CN_SHOU, CN_SHE, CN_ZHI,
	CN_WEN, CN_SHI_DU, CN_BAO, CN_TU, CN_GUANG, CN_TAN,
	CN_FENG, CN_SHAN, CN_SHUI, CN_BENG, CN_BU, CN_DENG,
	CN_ZHE, CN_YANG, CN_JING, CN_KAI, CN_GUAN, CN_GAO, CN_DI,
	CN_TUI, CN_CHU
} ChineseWord_t;

typedef struct
{
	uint8_t TempLow;
	uint8_t TempHigh;
	uint8_t HumiLow;
	uint8_t HumiHigh;
	uint8_t SoilLow;
	uint8_t SoilRecover;
	uint16_t CO2High;
	uint16_t CO2Recover;
	uint8_t LightLow;
	uint8_t LightHigh;
	uint8_t LightRecoverLow;
	uint8_t LightRecoverHigh;
} Threshold_t;

static Threshold_t Threshold = {20, 30, 40, 80, 35, 50, 1000, 800, 35, 85, 45, 75};

static SystemMode_t SystemMode = MODE_AUTO;
static SystemMode_t LastWorkMode = MODE_AUTO;
static Screen_t Screen = SCREEN_MENU;
static SetItem_t SetItem = SET_TEMP_HIGH;
static uint8_t MenuIndex;

static uint8_t Temperature = 25;
static uint8_t Humidity = 50;
static uint8_t DHT11Valid;
static uint8_t SoilPercent;
static uint16_t CO2PPM;
static uint8_t LightPercent;

static uint8_t FanState;
static uint8_t PumpState;
static uint8_t LightState;
static uint8_t ShadeState;
static uint8_t AlarmState;
static uint8_t DisplayPage;

static char *ModeText(void)
{
	if (SystemMode == MODE_SET)
	{
		return "设置";
	}
	else if (SystemMode == MODE_MANUAL)
	{
		return "手动";
	}
	
	return "自动";
}

static char *OnOffText(uint8_t State)
{
	return State ? "开" : "关";
}

static void OLED_ShowModeChinese(uint8_t Line, uint8_t Column)
{
	if (SystemMode == MODE_SET)
	{
		OLED_ShowChinese(Line, Column, CN_SHE);
		OLED_ShowChinese(Line, Column + 2, CN_ZHI);
	}
	else if (SystemMode == MODE_MANUAL)
	{
		OLED_ShowChinese(Line, Column, CN_SHOU);
		OLED_ShowChinese(Line, Column + 2, CN_DONG);
	}
	else
	{
		OLED_ShowChinese(Line, Column, CN_ZI);
		OLED_ShowChinese(Line, Column + 2, CN_DONG);
	}
}

static void OLED_ShowOnOffChinese(uint8_t Line, uint8_t Column, uint8_t State)
{
	OLED_ShowChinese(Line, Column, State ? CN_KAI : CN_GUAN);
}

static char *SetItemText(void)
{
	switch (SetItem)
	{
		case SET_TEMP_HIGH:	return "Temp High";
		case SET_TEMP_LOW:	return "Temp Low ";
		case SET_HUMI_HIGH:	return "Humi High";
		case SET_HUMI_LOW:	return "Humi Low ";
		case SET_SOIL_LOW:	return "Soil Low ";
		case SET_CO2_HIGH:	return "CO2 High ";
		case SET_LIGHT_LOW:	return "Light Low";
		case SET_LIGHT_HIGH:return "LightHigh";
		default:			return "Exit Set ";
	}
}

static uint16_t SetItemValue(void)
{
	switch (SetItem)
	{
		case SET_TEMP_HIGH:	return Threshold.TempHigh;
		case SET_TEMP_LOW:	return Threshold.TempLow;
		case SET_HUMI_HIGH:	return Threshold.HumiHigh;
		case SET_HUMI_LOW:	return Threshold.HumiLow;
		case SET_SOIL_LOW:	return Threshold.SoilLow;
		case SET_CO2_HIGH:	return Threshold.CO2High;
		case SET_LIGHT_LOW:	return Threshold.LightLow;
		case SET_LIGHT_HIGH:return Threshold.LightHigh;
		default:			return 0;
	}
}

static uint8_t LimitU8(int16_t Value, uint8_t Min, uint8_t Max)
{
	if (Value < Min) { return Min; }
	if (Value > Max) { return Max; }
	return (uint8_t)Value;
}

static uint16_t LimitU16(int32_t Value, uint16_t Min, uint16_t Max)
{
	if (Value < Min) { return Min; }
	if (Value > Max) { return Max; }
	return (uint16_t)Value;
}

static void System_Init(void)
{
	GreenhouseIO_Init();
	AD_Init();
	DHT11_Init();
	Serial_Init();
	OLED_Init();
	OLED_Clear();
}

static void Sensors_Update(uint8_t ReadDHT11)
{
	LightPercent = AD_GetPercent(AD_LIGHT_SENSOR);
	CO2PPM = AD_GetCO2PPM();
	SoilPercent = AD_GetPercent(AD_SOIL_SENSOR);
	
	if (ReadDHT11)
	{
		DHT11Valid = DHT11_ReadData(&Temperature, &Humidity);
	}
}

static uint8_t Alarm_Check(void)
{
	if (!DHT11Valid) { return 1; }
	if (Temperature < Threshold.TempLow) { return 1; }
	if (Temperature > Threshold.TempHigh) { return 1; }
	if (Humidity < Threshold.HumiLow) { return 1; }
	if (Humidity > Threshold.HumiHigh) { return 1; }
	if (SoilPercent < Threshold.SoilLow) { return 1; }
	if (CO2PPM > Threshold.CO2High) { return 1; }
	if (LightPercent < Threshold.LightLow) { return 1; }
	if (LightPercent > Threshold.LightHigh) { return 1; }
	return 0;
}

static void AutoControl_Update(void)
{
	if (FanState == 0)
	{
		if ((Temperature > Threshold.TempHigh) ||
			(Humidity > Threshold.HumiHigh) ||
			(CO2PPM > Threshold.CO2High))
		{
			FanState = 1;
		}
	}
	else
	{
		if ((Temperature < Threshold.TempHigh - 2) &&
			(Humidity < Threshold.HumiHigh - 5) &&
			(CO2PPM < Threshold.CO2Recover))
		{
			FanState = 0;
		}
	}
	
	if (SoilPercent < Threshold.SoilLow)
	{
		PumpState = 1;
	}
	else if (SoilPercent > Threshold.SoilRecover)
	{
		PumpState = 0;
	}
	
	if (LightPercent < Threshold.LightLow)
	{
		LightState = 1;
		ShadeState = 0;
	}
	else if (LightPercent > Threshold.LightHigh)
	{
		ShadeState = 1;
		LightState = 0;
	}
	else
	{
		if (LightState && LightPercent > Threshold.LightRecoverLow)
		{
			LightState = 0;
		}
		if (ShadeState && LightPercent < Threshold.LightRecoverHigh)
		{
			ShadeState = 0;
		}
	}
}

static void Output_Update(void)
{
	AlarmState = Alarm_Check();
	Greenhouse_SetFan(FanState);
	Greenhouse_SetPump(PumpState);
	Greenhouse_SetLight(LightState);
	Greenhouse_SetShade(ShadeState);
	Greenhouse_SetAlarm(AlarmState);
}

static void SetValue_Change(int8_t Step)
{
	switch (SetItem)
	{
		case SET_TEMP_HIGH:
			Threshold.TempHigh = LimitU8(Threshold.TempHigh + Step, 0, 60);
			break;
		case SET_TEMP_LOW:
			Threshold.TempLow = LimitU8(Threshold.TempLow + Step, 0, 60);
			break;
		case SET_HUMI_HIGH:
			Threshold.HumiHigh = LimitU8(Threshold.HumiHigh + Step, 0, 100);
			break;
		case SET_HUMI_LOW:
			Threshold.HumiLow = LimitU8(Threshold.HumiLow + Step, 0, 100);
			break;
		case SET_SOIL_LOW:
			Threshold.SoilLow = LimitU8(Threshold.SoilLow + Step, 0, 100);
			break;
		case SET_CO2_HIGH:
			Threshold.CO2High = LimitU16((int32_t)Threshold.CO2High + Step * 10, 0, 2000);
			Threshold.CO2Recover = LimitU16(Threshold.CO2High - 200, 0, 2000);
			break;
		case SET_LIGHT_LOW:
			Threshold.LightLow = LimitU8(Threshold.LightLow + Step, 0, 100);
			Threshold.LightRecoverLow = LimitU8(Threshold.LightLow + 10, 0, 100);
			break;
		case SET_LIGHT_HIGH:
			Threshold.LightHigh = LimitU8(Threshold.LightHigh + Step, 0, 100);
			Threshold.LightRecoverHigh = LimitU8(Threshold.LightHigh - 10, 0, 100);
			break;
		default:
			break;
	}
}

static void Key_Process(GreenhouseKey_t KeyNum)
{
	if (KeyNum == GREENHOUSE_KEY_NONE)
	{
		return;
	}
	
	if (Screen == SCREEN_MENU)
	{
		if (KeyNum == GREENHOUSE_KEY_UP)
		{
			if (MenuIndex == 0) { MenuIndex = 2; }
			else { MenuIndex --; }
		}
		else if (KeyNum == GREENHOUSE_KEY_DOWN)
		{
			MenuIndex ++;
			if (MenuIndex >= 3) { MenuIndex = 0; }
		}
		else if (KeyNum == GREENHOUSE_KEY_OK)
		{
			if (MenuIndex == 0)
			{
				Screen = SCREEN_AUTO;
				SystemMode = MODE_AUTO;
				LastWorkMode = MODE_AUTO;
				DisplayPage = 0;
			}
			else if (MenuIndex == 1)
			{
				Screen = SCREEN_MANUAL;
				SystemMode = MODE_MANUAL;
				LastWorkMode = MODE_MANUAL;
				DisplayPage = 1;
			}
			else
			{
				Screen = SCREEN_SET;
				LastWorkMode = SystemMode;
				SystemMode = MODE_SET;
				SetItem = SET_TEMP_HIGH;
			}
		}
		return;
	}
	
	if (KeyNum == GREENHOUSE_KEY_BACK)
	{
		if (Screen == SCREEN_SET)
		{
			SystemMode = LastWorkMode;
		}
		Screen = SCREEN_MENU;
		return;
	}
	
	if (Screen == SCREEN_SET)
	{
		if (KeyNum == GREENHOUSE_KEY_OK)
		{
			SetItem ++;
			if (SetItem >= SET_EXIT)
			{
				Screen = SCREEN_MENU;
				SetItem = SET_TEMP_HIGH;
				SystemMode = LastWorkMode;
			}
		}
		else if (KeyNum == GREENHOUSE_KEY_UP)
		{
			SetValue_Change(1);
		}
		else if (KeyNum == GREENHOUSE_KEY_DOWN)
		{
			SetValue_Change(-1);
		}
		return;
	}
	
	if (Screen == SCREEN_MANUAL)
	{
		if (KeyNum == GREENHOUSE_KEY_FAN)
		{
			FanState = !FanState;
		}
		else if (KeyNum == GREENHOUSE_KEY_PUMP)
		{
			PumpState = !PumpState;
		}
		else if (KeyNum == GREENHOUSE_KEY_LIGHT)
		{
			LightState = !LightState;
			if (LightState) { ShadeState = 0; }
		}
		else if (KeyNum == GREENHOUSE_KEY_SHADE)
		{
			ShadeState = !ShadeState;
			if (ShadeState) { LightState = 0; }
		}
	}
}

static void OLED_ShowData(void)
{
	if (DisplayPage == 0)
	{
		OLED_ShowChinese(1, 1, CN_MO);
		OLED_ShowChinese(1, 3, CN_SHI);
		OLED_ShowString(1, 5, ":");
		OLED_ShowModeChinese(1, 7);
		
		OLED_ShowChinese(2, 1, CN_WEN);
		OLED_ShowString(2, 3, ":");
		if (DHT11Valid) { OLED_ShowNum(2, 4, Temperature, 2); }
		else { OLED_ShowString(2, 4, "--"); }
		OLED_ShowChinese(2, 7, CN_SHI_DU);
		OLED_ShowString(2, 9, ":");
		if (DHT11Valid) { OLED_ShowNum(2, 10, Humidity, 2); }
		else { OLED_ShowString(2, 10, "--"); }
		OLED_ShowChinese(2, 13, CN_BAO);
		OLED_ShowString(2, 15, ":");
		OLED_ShowChar(2, 16, AlarmState ? '1' : '0');
		
		OLED_ShowChinese(3, 1, CN_TU);
		OLED_ShowString(3, 3, ":");
		OLED_ShowNum(3, 4, SoilPercent, 3);
		OLED_ShowChinese(3, 9, CN_GUANG);
		OLED_ShowString(3, 11, ":");
		OLED_ShowNum(3, 12, LightPercent, 3);
		
		OLED_ShowChinese(4, 1, CN_TAN);
		OLED_ShowString(4, 3, ":");
		OLED_ShowNum(4, 4, CO2PPM, 4);
		OLED_ShowString(4, 8, "ppm");
	}
	else
	{
		OLED_ShowChinese(1, 1, CN_FENG);
		OLED_ShowChinese(1, 3, CN_SHAN);
		OLED_ShowString(1, 5, ":");
		OLED_ShowOnOffChinese(1, 6, FanState);
		OLED_ShowChinese(1, 9, CN_SHUI);
		OLED_ShowChinese(1, 11, CN_BENG);
		OLED_ShowString(1, 13, ":");
		OLED_ShowOnOffChinese(1, 14, PumpState);
		
		OLED_ShowChinese(2, 1, CN_BU);
		OLED_ShowChinese(2, 3, CN_DENG);
		OLED_ShowString(2, 5, ":");
		OLED_ShowOnOffChinese(2, 6, LightState);
		OLED_ShowChinese(2, 9, CN_ZHE);
		OLED_ShowChinese(2, 11, CN_YANG);
		OLED_ShowString(2, 13, ":");
		OLED_ShowOnOffChinese(2, 14, ShadeState);
		
		OLED_ShowChinese(3, 1, CN_BAO);
		OLED_ShowChinese(3, 3, CN_JING);
		OLED_ShowString(3, 5, ":");
		OLED_ShowOnOffChinese(3, 6, AlarmState);
		OLED_ShowString(3, 9, "DHT:");
		OLED_ShowString(3, 13, DHT11Valid ? "OK" : "ER");
		
		OLED_ShowChinese(4, 1, CN_MO);
		OLED_ShowChinese(4, 3, CN_SHI);
		OLED_ShowString(4, 5, ":");
		OLED_ShowModeChinese(4, 7);
	}
}

static void OLED_ShowMenu(void)
{
	OLED_ShowChinese(1, 3, CN_ZI);
	OLED_ShowChinese(1, 5, CN_DONG);
	OLED_ShowChinese(2, 3, CN_SHOU);
	OLED_ShowChinese(2, 5, CN_DONG);
	OLED_ShowChinese(3, 3, CN_SHE);
	OLED_ShowChinese(3, 5, CN_ZHI);
	OLED_ShowString(4, 1, "OK:");
	OLED_ShowChinese(4, 4, CN_KAI);
	OLED_ShowString(4, 7, "Back:");
	OLED_ShowChinese(4, 13, CN_TUI);
	
	OLED_ShowChar(1, 1, MenuIndex == 0 ? '>' : ' ');
	OLED_ShowChar(2, 1, MenuIndex == 1 ? '>' : ' ');
	OLED_ShowChar(3, 1, MenuIndex == 2 ? '>' : ' ');
}

static void OLED_ShowMenuCursor(void)
{
	OLED_ShowChar(1, 1, MenuIndex == 0 ? '>' : ' ');
	OLED_ShowChar(2, 1, MenuIndex == 1 ? '>' : ' ');
	OLED_ShowChar(3, 1, MenuIndex == 2 ? '>' : ' ');
}

static void OLED_ShowSet(void)
{
	OLED_ShowChinese(1, 1, CN_SHE);
	OLED_ShowChinese(1, 3, CN_ZHI);
	OLED_ShowString(1, 6, SetItemText());
	if (SetItem == SET_TEMP_HIGH || SetItem == SET_TEMP_LOW) { OLED_ShowChinese(2, 1, CN_WEN); }
	else if (SetItem == SET_HUMI_HIGH || SetItem == SET_HUMI_LOW) { OLED_ShowChinese(2, 1, CN_SHI_DU); }
	else if (SetItem == SET_SOIL_LOW) { OLED_ShowChinese(2, 1, CN_TU); }
	else if (SetItem == SET_CO2_HIGH) { OLED_ShowChinese(2, 1, CN_TAN); }
	else { OLED_ShowChinese(2, 1, CN_GUANG); }
	if (SetItem == SET_EXIT)
	{
		OLED_ShowChinese(2, 1, CN_TUI);
		OLED_ShowChinese(2, 3, CN_CHU);
	}
	else
	{
		OLED_ShowChinese(2, 3, (SetItem == SET_TEMP_LOW || SetItem == SET_HUMI_LOW ||
								SetItem == SET_SOIL_LOW || SetItem == SET_LIGHT_LOW) ? CN_DI : CN_GAO);
		OLED_ShowString(2, 5, ":");
		OLED_ShowNum(2, 6, SetItemValue(), 4);
	}
	OLED_ShowString(3, 1, "T:");
	OLED_ShowNum(3, 3, Threshold.TempLow, 2);
	OLED_ShowChar(3, 5, '-');
	OLED_ShowNum(3, 6, Threshold.TempHigh, 2);
	OLED_ShowString(3, 10, "H:");
	OLED_ShowNum(3, 12, Threshold.HumiLow, 2);
	OLED_ShowChar(3, 14, '-');
	OLED_ShowNum(3, 15, Threshold.HumiHigh, 2);
	OLED_ShowString(4, 1, "S:");
	OLED_ShowNum(4, 3, Threshold.SoilLow, 2);
	OLED_ShowString(4, 6, "C:");
	OLED_ShowNum(4, 8, Threshold.CO2High, 4);
	OLED_ShowString(4, 13, "L:");
	OLED_ShowNum(4, 15, Threshold.LightLow, 2);
}

static void OLED_Update(void)
{
	static SystemMode_t LastMode = (SystemMode_t)0xFF;
	static Screen_t LastScreen = (Screen_t)0xFF;
	static SetItem_t LastSetItem = (SetItem_t)0xFF;
	static uint8_t LastDisplayPage = 0xFF;
	static uint8_t LastMenuIndex = 0xFF;
	uint8_t NeedClear = 0;
	
	if (Screen == SCREEN_AUTO)
	{
		DisplayPage = 0;
	}
	else if (Screen == SCREEN_MANUAL)
	{
		DisplayPage = 1;
	}
	
	if (Screen != LastScreen)
	{
		NeedClear = 1;
		LastScreen = Screen;
		LastMode = SystemMode;
		LastDisplayPage = DisplayPage;
		LastSetItem = SetItem;
		LastMenuIndex = MenuIndex;
	}
	else if (SystemMode != LastMode)
	{
		NeedClear = 1;
		LastMode = SystemMode;
	}
	else if (((Screen == SCREEN_AUTO) || (Screen == SCREEN_MANUAL)) && (DisplayPage != LastDisplayPage))
	{
		NeedClear = 1;
		LastDisplayPage = DisplayPage;
	}
	else if ((Screen == SCREEN_SET) && (SetItem != LastSetItem))
	{
		NeedClear = 1;
		LastSetItem = SetItem;
	}
	else if ((Screen == SCREEN_MENU) && (MenuIndex != LastMenuIndex))
	{
		LastMenuIndex = MenuIndex;
		OLED_ShowMenuCursor();
		return;
	}
	
	if (NeedClear)
	{
		OLED_Clear();
	}
	
	if (Screen == SCREEN_MENU)
	{
		OLED_ShowMenu();
	}
	else if (Screen == SCREEN_SET)
	{
		OLED_ShowSet();
	}
	else
	{
		OLED_ShowData();
	}
}

static void Serial_Report(void)
{
	printf("{\"模式\":\"%s\",\"温度\":%u,\"空气湿度\":%u,\"土壤湿度\":%u,\"CO2\":%u,\"光照\":%u,\"风扇\":\"%s\",\"水泵\":\"%s\",\"补光灯\":\"%s\",\"遮阳\":\"%s\",\"报警\":\"%s\"}\r\n",
		   ModeText(), Temperature, Humidity, SoilPercent, CO2PPM, LightPercent,
		   OnOffText(FanState), OnOffText(PumpState), OnOffText(LightState),
		   OnOffText(ShadeState), OnOffText(AlarmState));
}

int main(void)
{
	uint16_t DisplayCount = DISPLAY_PERIOD_MS;
	uint16_t DHT11Count = DHT11_PERIOD_MS;
	uint16_t ReportCount = REPORT_PERIOD_MS;
	uint8_t DHT11Now;
	uint8_t ReportNow;
	GreenhouseKey_t KeyNum;
	
	System_Init();
	
	while (1)
	{
		DHT11Now = DHT11Count >= DHT11_PERIOD_MS;
		ReportNow = ReportCount >= REPORT_PERIOD_MS;
		
		KeyNum = GreenhouseKey_GetNum();
		Key_Process(KeyNum);
		Sensors_Update(DHT11Now);
		
		if (SystemMode == MODE_AUTO)
		{
			AutoControl_Update();
		}
		Output_Update();
		
		if (DisplayCount >= DISPLAY_PERIOD_MS)
		{
			DisplayCount = 0;
			OLED_Update();
		}
		
		if (DHT11Now)
		{
			DHT11Count = 0;
		}
		
		if (ReportNow)
		{
			ReportCount = 0;
			Serial_Report();
		}
		
		Delay_ms(LOOP_PERIOD_MS);
		DisplayCount += LOOP_PERIOD_MS;
		DHT11Count += LOOP_PERIOD_MS;
		ReportCount += LOOP_PERIOD_MS;
	}
}
