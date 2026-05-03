#include "ADC_Regular.h"


uint32_t TIM3_interrupts = 0;
uint32_t test = 0;

void ADC_Init_Regular () {																		// ADC init for regular channel
		RCC->APB2ENR |= RCC_APB2ENR_IOPAEN ;							// Port A clock enable
		GPIOA->CRL &= ~ (GPIO_CRL_MODE0 | GPIO_CRL_CNF0);
	// PA0 - analog input, ADC channel 0
		RCC->APB2ENR |= RCC_APB2ENR_ADC1EN; 							// ADC clock enable
		
		RCC->CFGR &= ~RCC_CFGR_ADCPRE;									
		RCC->CFGR |=  RCC_CFGR_ADCPRE_1;									// ADC prescaler = 6 (10b in ADCPRE field of CFGR) fot 72/6 = 12 MHz ADC
	
		ADC1->CR1 = 0x0;																	// Clear CR1 register
		ADC1->CR2 = 0x0; 																	// Clear CR2 register
			
		ADC1->SMPR2 |= ADC_SMPR2_SMP0_0 | ADC_SMPR2_SMP0_1 ; // Sample time is 28,5 cycles (~2.3 mcs with 12 MHz) for channel 0
	
		ADC1->SQR1 = 0; 															 // One regular channel 0 
		ADC1->SQR3 = 0; 															 // First conversion on channel 0
		
	  ADC1->CR2 |= ADC_CR2_EXTSEL; 									 // Software start is source for start of conversion
		ADC1->CR2 |= ADC_CR2_EXTTRIG;									 // External start enable
	
		ADC1->CR2 &= ~ADC_CR2_CONT;										 // One conversion, disable sequence conversion 
		ADC1->CR1 &= ~ADC_CR1_SCAN;										 // Disable channels scan, use only one channel 
	
		ADC1->CR2 |= ADC_CR2_ADON; 										 // ADC ON
		
		ADC1->CR2 |= ADC_CR2_CAL; 										 // Start calibration 
		while ((ADC1->CR2 & ADC_CR2_CAL) != 0) ;			 // Check if calibration is finished
}

void TIM3_Init () {																 // TIM3 using for start conversion
	  RCC -> APB1ENR |= RCC_APB1ENR_TIM3EN; 				 // TIM 3 clock enable
		TIM3 -> CR1 = TIM_CR1_CEN;										 // TIM3 counter enable
		
		TIM3->CR2 &= ~(TIM_CR2_MMS_0 | TIM_CR2_MMS_2); 
		TIM3->CR2 |= TIM_CR2_MMS_1;										 // Enable TRGO (trigger output signal)	
		
		TIM3->DIER |= TIM_DIER_UIE;										 // Enable TIM3 interrupt
		NVIC_EnableIRQ (TIM3_IRQn);										 // Enable TIM3 interrupt	in interrupt controller
}

void ADC_TIM3_Init () {
		ADC1->CR2 &= ~ADC_CR2_ADON;  									 // ADC OFF
	
		ADC1->CR2 &= ~ADC_CR2_EXTSEL; 								 // Disable software start
		ADC1->CR2 |= ADC_CR2_EXTSEL_2;								 // Set start from TIM3 TRGO
	
		ADC1->CR2 &= ~ADC_CR2_CONT; 									 // Disable sequence conversion 
		ADC1->CR2 |= ADC_CR2_ADON; 										 // ADC ON
}


void ADC_Convert_SQ () {
	  ADC1->CR2 |= ADC_CR2_CONT;										 // Enable sequence conversion 
		ADC1->CR2 |= ADC_CR2_SWSTART; 								 // Start ADC conversion
}

void ADC_Convert_IT () {
		NVIC_EnableIRQ (ADC1_2_IRQn);									 // Enable ADC interrupt in interrupt controller
		ADC1->CR1 |= ADC_CR1_EOCIE;										 // Enable interrupt when conversion is finished
}

void ADC_Start () {
		ADC1->CR2 |= ADC_CR2_SWSTART; 								 // Start ADC conversion
}

void TIM3_IRQHandler () {													 // TIM3 interruprt handler
		TIM3_interrupts++;														 // TIM3 interrupts counter
}
