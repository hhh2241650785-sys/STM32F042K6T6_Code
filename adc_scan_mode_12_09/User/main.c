#include "stm32f0xx.h"
#include "stm32f0xx_conf.h"
#include "stm32f0xx_rcc.h"
#include "stm32f0xx_gpio.h"

void My_USART_Init(void);
void My_GPIO_Init(void);
void App_ADC_Init(void);
void App_TIM_Init(void);
void App_DMA_Init(void);


int main(void)
{
	My_USART_Init();
	App_DMA_Init();
	App_ADC_Init();
	App_TIM_Init();
	
	while (1)
	{
			/* Main loop */
		while(ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC) == RESET);
		
		uint16_t num1 = ADC_GetConversionValue(ADC1);
		
		float voltage1 = num1 * 3.3f / 4095;
		
		while(ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC) == RESET);
		
		uint16_t num2 = ADC_GetConversionValue(ADC1);
		
		float voltage2 = num2 * 3.3f / 4095;
		
		My_USART_Printf(USART2,"%.3f,%.3f\n",voltage1,voltage2);
	}
}

void App_DMA_Init(void)
{
	
}	

void App_TIM_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct = { 0 };
	
	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct.TIM_Period = 999;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 7;
	TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;
	
	TIM_TimeBaseInit(TIM1,&TIM_TimeBaseInitStruct);
	
	TIM_SelectOutputTrigger(TIM1,TIM_TRGOSource_Update);
	
	TIM_Cmd(TIM1,ENABLE);
}

void My_USART_Init(void)
{	
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA,ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct .GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_15;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;

	GPIO_Init(GPIOA,&GPIO_InitStruct);

	GPIO_PinAFConfig(GPIOA,GPIO_PinSource15,GPIO_AF_1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_1);
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);   

	USART_InitTypeDef USART_InitStruct = { 0 };
	
	USART_InitStruct.USART_BaudRate = 115200;
	USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStruct.USART_Parity = USART_Parity_No;
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	
	USART_Init(USART2,&USART_InitStruct); 
	
	USART_Cmd(USART2,ENABLE);
}

void App_ADC_Init(void)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_0;
	
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1,ENABLE);
	
	ADC_ClockModeConfig(ADC1,ADC_ClockMode_AsynClk);
	
	ADC_InitTypeDef ADC_InitStruct = { 0 };
	
	ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_Rising;
	ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_TRGO;
	ADC_InitStruct.ADC_Resolution = ADC_Resolution_12b;
	ADC_InitStruct.ADC_ScanDirection = ADC_ScanDirection_Upward;
	
	ADC_Init(ADC1,&ADC_InitStruct);
	
	ADC_ChannelConfig(ADC1,ADC_Channel_0 ,ADC_SampleTime_13_5Cycles);
	ADC_ChannelConfig(ADC1,ADC_Channel_1 ,ADC_SampleTime_13_5Cycles);
	
	ADC_GetCalibrationFactor(ADC1);
	
	ADC_Cmd(ADC1,ENABLE);
	
	while(ADC_GetFlagStatus(ADC1,ADC_FLAG_ADRDY) == RESET);
	
	ADC_StartOfConversion(ADC1);
}
