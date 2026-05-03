#include "stm32f10x.h"

unsigned char symbols_1[100];
int count_1 = 0;

unsigned char symbols_2[100];
int count_2 = 0;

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

void USART2_Init () {
	
	RCC->APB1ENR |= RCC_APB1ENR_USART2EN; 
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; 
	
	// CNF2 = 10, MODE2 = 01
	GPIOA->CRL &= (~GPIO_CRL_CNF2_0); 
	GPIOA->CRL |= (GPIO_CRL_CNF2_1 | GPIO_CRL_MODE2);

	// CNF3 = 10, MODE3 = 00, ODR3 = 1
	GPIOA->CRL &= (~GPIO_CRL_CNF3_0);
	GPIOA->CRL |= GPIO_CRL_CNF3_1;
	GPIOA->CRL &= (~(GPIO_CRL_MODE3));
	GPIOA->BSRR |= GPIO_ODR_ODR3;

	//USARTDIV = SystemCoreClock / (16 * BAUD) = 72000000 / (16 * 9600) = 468,75

	USART2->BRR = 7500; 

	USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE ;
	USART2->CR2 = 0;
	USART2->CR3 = 0;

}

void USART2_Send (unsigned char symbol) {
		while ((USART2->SR & USART_SR_TXE) == 0) {}
		USART2->DR = symbol;
}

void USART2_Receive (unsigned char *data) {
		 while ((USART2->SR & USART_SR_RXNE) == 0) {}
		*data = (unsigned char)USART2->DR;
		 symbols_1[count_1] = *data;
		 count_1++;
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

void USART3_Send (unsigned char symbol) {
		while ((USART3->SR & USART_SR_TXE) == 0) {}
		USART3->DR = symbol;
}

void USART3_Receive (unsigned char *data) {
		 while ((USART3->SR & USART_SR_RXNE) == 0) {}
		*data = (unsigned char)USART3->DR;
		 symbols_2[count_2] = *data;
		 count_2++;
}

int main () {						
		SystemCoreClockConfigure();
		SystemCoreClockUpdate();
		
		USART2_Init();
		USART3_Init();
			
		unsigned char ch;
		while (1) {
				USART3_Receive(&ch);
				USART2_Send(ch);
		}
}