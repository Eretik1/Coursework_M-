#include "stm32f10x.h"
#include "ADC_Regular.h"

#define VREF 3.3

volatile float u_reg,u_inj,temp_reg,temp_inj;
volatile uint16_t raw_data_reg, raw_data_inj; 
volatile uint32_t ADC_conversions = 0, temp_count_1 = 0,  temp_count_2 = 0, sec_count = 0;
volatile float temp_sum_1 = 0, temp_sum_2 = 0, temp_1, temp_2;
volatile uint32_t APB2_FREQ = 0, APB1_FREQ = 0;
volatile uint8_t led_state = 0;
unsigned char symbol = 0;
unsigned char symbols[100];
int count = 0;


volatile uint32_t msTicks;  

void SysTick_Handler(void) {
  msTicks++;
}

void DelayMicro (uint32_t dlyTicks) {
  uint32_t curTicks;

  curTicks = msTicks;
  while ((msTicks - curTicks) < dlyTicks) { __NOP(); }
}

void SystemCoreClockConfigure(void) {
		RCC->CR |= ((uint32_t)RCC_CR_HSEON);                    
		while ((RCC->CR & RCC_CR_HSERDY) == 0);                  

		RCC->CFGR = RCC_CFGR_SW_HSE;                             
		while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE);  
	
	  RCC->CFGR = RCC_CFGR_HPRE_DIV1;                          // HCLK = SYSCLK
		RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;                      // APB1 = HCLK/2 	
		RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;                        // APB2 = HCLK/2

		RCC->CR &= ~RCC_CR_PLLON;                                

		//  PLL configuration:  = HSE * 9 = 72 MHz
		RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL);
		RCC->CFGR |=  (RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMULL9);

		RCC->CR |= RCC_CR_PLLON;                                
		while((RCC->CR & RCC_CR_PLLRDY) == 0) __NOP();           

		RCC->CFGR &= ~RCC_CFGR_SW;                               
		RCC->CFGR |=  RCC_CFGR_SW_PLL;
		while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);  
}



uint32_t Get_APB1_FREQ () {																	 // Get APB1 clock frequency 
		uint32_t freq = 0; 
		uint32_t tmp = (RCC->CFGR & RCC_CFGR_PPRE1) >> 8;
  
		switch (tmp)
		{
			case 0x04:  
				freq = SystemCoreClock / 2;
				break;
			case 0x05:  
				freq = SystemCoreClock / 4;
				break;
			case 0x06:  
				freq = SystemCoreClock / 8;
			case 0x07:  
				freq = SystemCoreClock / 16;
			default:
				freq = SystemCoreClock;
				break;
		}
		return freq;
}

uint32_t Get_APB2_FREQ () { 																	// Get APB2 clock frequency 
		uint32_t freq = 0; 
		uint32_t tmp = (RCC->CFGR & RCC_CFGR_PPRE2) >> 11;
  
		switch (tmp)
		{
			case 0x04:  
				freq = SystemCoreClock / 2;
				break;
			case 0x05:  
				freq = SystemCoreClock / 4;
				break;
			case 0x06:  
				freq = SystemCoreClock / 8;
			case 0x07:  
				freq = SystemCoreClock / 16;
			default:
				freq = SystemCoreClock;
				break;
		}
		return freq;
}


void ADC_Convert_Regular () {
		ADC_conversions++;	
		ADC1->CR2 |= ADC_CR2_SWSTART; 								 		// Start ADC conversion
		while(!(ADC1->SR & ADC_SR_EOC)) ; 						 		// Wait while conversion finished

		raw_data_reg = (float)ADC1->DR;										// Get raw data from ADC channel 0
		u_reg = raw_data_reg * VREF / 4095 ; 					 		// Convert to voltage
		temp_reg = (u_reg - 0.5) / 0.01;									// Convert to temperature
}

void ADC_Convert_Injection () {
		ADC1->CR2 |= ADC_CR2_EXTSEL; 									 		// Software start is source for start of conversion
		ADC1->CR2 |= ADC_CR2_SWSTART; 								 		// Start ADC conversion
	
	  ADC1->CR2 |= ADC_CR2_JEXTSEL; 								 		// Software start is source for start of conversion
		ADC1->CR2 |= ADC_CR2_JSWSTART; 								 		// Start ADC conversion
		while(!(ADC1->SR & ADC_SR_EOC)) ; 						 		// Wait while conversion finished
		
}

void ADC1_2_IRQHandler() {														// ADC 1 interrupt handler																								
		raw_data_reg = (float)ADC1->DR;
		u_reg = raw_data_reg * VREF / 4095 ;  						// Convert to voltage
		temp_reg = (u_reg - 0.5) / 0.01;
		temp_sum_1 += temp_reg;
		temp_sum_2 += temp_reg;
		// Convert to temperature
	
		ADC1->SR=0;																				// Reset all SR flags
		ADC_conversions++;
		temp_count_1++;	
		temp_count_2++;// Conversion counter
}

void TIM4_Init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    TIM4->PSC = 7199;
    TIM4->ARR = 9999;

    TIM4->DIER |= TIM_DIER_UIE;

    TIM4->CR1 |= TIM_CR1_CEN;

    NVIC_EnableIRQ(TIM4_IRQn);
}

void USART3_Init () {
	
	RCC->APB1ENR |= RCC_APB1ENR_USART3EN; 
	RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; 
	
	// CNF2 = 10, MODE2 = 01
	GPIOB->CRH &= (~GPIO_CRH_CNF10_0); 
	GPIOB->CRH |= (GPIO_CRH_CNF10_1 | GPIO_CRH_MODE10);

	// CNF3 = 10, MODE3 = 00, ODR3 = 1
	GPIOB->CRH &= (~GPIO_CRH_CNF11_0);
	GPIOB->CRH |= GPIO_CRH_CNF11_1;
	GPIOB->CRH &= (~(GPIO_CRH_MODE11));
	GPIOB->BSRR |= GPIO_ODR_ODR11;

	//USARTDIV = SystemCoreClock / (16 * BAUD) = 72000000 / (16 * 9600) = 468,75

	USART3->BRR = 7500; 

	USART3->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE ;
	USART3->CR2 = 0;
	USART3->CR3 = 0;

}

void USART_Send (unsigned char symbol) {
		while ((USART3->SR & USART_SR_TXE) == 0) {}
		USART3->DR = symbol;
}

void USART_Receive (unsigned char *data) {
		 while ((USART3->SR & USART_SR_RXNE) == 0) {}
		*data = (unsigned char)USART3->DR;
		 symbols[count] = *data;
		 count++;
}


void TIM4_IRQHandler(void) {
    if (TIM4->SR & TIM_SR_UIF) {
        TIM4->SR &= ~TIM_SR_UIF;   
				temp_1 = temp_sum_1 / temp_count_1;
				temp_sum_1 = 0;
				temp_count_1 = 0;
				sec_count++; 
			
				char buffer[32];
				sprintf(buffer, "Sensor %d: %.2f\r\n", 1, temp_1);
				char *p = buffer;
				while (*p) USART_Send(*p++);
			
				if(sec_count == 2){
					temp_2 = temp_sum_2 / temp_count_2;
					temp_sum_2 = 0;
					temp_count_2 = 0;
					sec_count = 0;
					
					sprintf(buffer, "Sensor %d: %.2f\r\n", 2, temp_2);
					char *p = buffer;
					while (*p) USART_Send(*p++);
				}
    }
}
int main () {						
		SystemCoreClockConfigure();
		SystemCoreClockUpdate();
		SysTick_Config(SystemCoreClock / 1000000); 
	
		APB2_FREQ = Get_APB2_FREQ ();
		APB1_FREQ = Get_APB1_FREQ ();
	
		TIM3_Init();
		TIM4_Init();
		USART3_Init();
	
		ADC_Init_Regular(); 															// Init ADC registers for conversion with regular channels
		ADC_TIM3_Init ();																	// Configure TIM3 to work with ADC
		ADC_Convert_IT (); 																// ADC Convert with interrupt for reqular channels
			
		while (1) {			
		}
}