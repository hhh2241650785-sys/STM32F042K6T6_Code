#include "stm32f0xx.h"
#include "stm32f0xx_conf.h"
#include "stm32f0xx_rcc.h"
#include "stm32f0xx_gpio.h"

void My_Board_Led_GPIO_Init(void);
void My_ADC_Init(void);

int main(void)
{
	My_Board_Led_GPIO_Init();
	My_ADC_Init();
	
	while (1)
	{
			/* Main loop */
		ADC_ClearFlag(ADC1,ADC_FLAG_EOC);
		ADC_StartOfConversion(ADC1);
		while(ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC) == RESET);
		uint16_t num = ADC_GetConversionValue(ADC1);
		
		float voltage = (float)num * (3.3f/4095);
		
		if(voltage>1.5)
		{
			GPIO_WriteBit(GPIOB,GPIO_Pin_3,Bit_RESET);
		}
		else
		{
			GPIO_WriteBit(GPIOB,GPIO_Pin_3,Bit_SET);
		}			
	}
}

void My_Board_Led_GPIO_Init(void)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB,ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
	
	GPIO_Init(GPIOB,&GPIO_InitStruct);
}

void My_ADC_Init(void)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA,ENABLE);
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1,ENABLE);
	ADC_ClockModeConfig(ADC1,ADC_ClockMode_AsynClk);
	
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_Level_1;
	
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	ADC_InitTypeDef ADC_InitStruct = { 0 };
	
	ADC_InitStruct.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
	ADC_InitStruct.ADC_Resolution = ADC_Resolution_12b;
	ADC_InitStruct.ADC_ScanDirection = ADC_ScanDirection_Upward;
	
	ADC_Init(ADC1,&ADC_InitStruct);
	
	ADC_ChannelConfig(ADC1,ADC_Channel_0,ADC_SampleTime_13_5Cycles);
	
	ADC_GetCalibrationFactor(ADC1);
	
	ADC_Cmd(ADC1,ENABLE);
	
	while(ADC_GetFlagStatus(ADC1,ADC_FLAG_ADRDY) == RESET);
	
}
