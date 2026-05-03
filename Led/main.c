#include "stm32f10x.h"

volatile uint32_t systick_counter = 0;

void SysTick_Init(void) {

    if (SysTick_Config(SystemCoreClock / 1000)) {
        while (1);
    }
    NVIC_SetPriority(SysTick_IRQn, 0);
}

void SysTick_Handler(void) {
    if (systick_counter > 0) {
        systick_counter--;
    }
}

void delay_ms(uint32_t ms) {
    systick_counter = ms;
    while (systick_counter != 0);
}

int main(void) {

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    GPIOA->CRL &= ~(0x0F << (5 * 4));
    GPIOA->CRL |= (0b0010 << (5 * 4));

    SysTick_Init();

    while (1) {
        GPIOA->BSRR = (1 << 5);   
        delay_ms(500);
        GPIOA->BRR  = (1 << 5);  
        delay_ms(500);
    }
}