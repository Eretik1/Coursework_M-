#include "stm32f10x.h"
#include <string.h>

#define BUFFER_SIZE 14000

static uint8_t rx_buffer[BUFFER_SIZE];
static uint32_t file_size = 0;

void send_string(const char *str);
uint32_t receive_data(void);

void SystemCoreClockConfigure(void) {
    RCC->CR |= ((uint32_t)RCC_CR_HSEON);
    while ((RCC->CR & RCC_CR_HSERDY) == 0);

    RCC->CFGR = RCC_CFGR_SW_HSE;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE);

    RCC->CFGR = RCC_CFGR_HPRE_DIV1;      
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;    
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;    

    RCC->CR &= ~RCC_CR_PLLON;

    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL);
    RCC->CFGR |= (RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMULL9);

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0) __NOP();

    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms * 8000; i++) {
        __NOP();
    }
}

void USART2_Init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    GPIOA->CRL &= ~GPIO_CRL_CNF2_0;
    GPIOA->CRL |= (GPIO_CRL_CNF2_1 | GPIO_CRL_MODE2);

    GPIOA->CRL &= ~GPIO_CRL_CNF3_0;
    GPIOA->CRL |= GPIO_CRL_CNF3_1;
    GPIOA->CRL &= ~GPIO_CRL_MODE3;
    GPIOA->BSRR |= GPIO_ODR_ODR3;

    uint32_t apb1_clock = 72000000 / 2;  
    uint32_t baudrate = 9600;
    uint32_t tmp = apb1_clock / (16 * baudrate);
    uint32_t frac = (apb1_clock % (16 * baudrate)) / baudrate;
    USART2->BRR = (tmp << 4) | frac;

    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
    USART2->CR2 = 0;
    USART2->CR3 = 0;
}

void USART2_SendByte(uint8_t data) {
    while ((USART2->SR & USART_SR_TXE) == 0);
    USART2->DR = data;
		delay_ms(1);
}

void USART2_SendString(const char *str) {
    while (*str) {
        USART2_SendByte((uint8_t)*str++);
    }
}

uint8_t USART2_ReceiveByte(void) {
    while ((USART2->SR & USART_SR_RXNE) == 0);
    return (uint8_t)USART2->DR;
}

void USART1_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN;

    // ????????? ????? PA9 (TX) ? PA10 (RX) – ??? ? ???
    GPIOA->CRH &= ~(GPIO_CRH_CNF9 | GPIO_CRH_MODE9);
    GPIOA->CRH |= (GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9);   // AF PP, 50 MHz

    GPIOA->CRH &= ~(GPIO_CRH_CNF10 | GPIO_CRH_MODE10);
    GPIOA->CRH |= GPIO_CRH_CNF10_1;                     // Input with pull-up
    GPIOA->BSRR |= GPIO_BSRR_BS10;                     // Pull-up

    // ?????? BRR ??? 72 ???, 9600 ???
    uint32_t apb2_clock = 72000000;
    uint32_t baudrate = 9600;
    uint32_t tmp = apb2_clock / (16 * baudrate);       // 468
    uint32_t frac = (apb2_clock % (16 * baudrate)) / baudrate; // 12
    USART1->BRR = (tmp << 4) | frac;                  // 7500

    // ????? ?????????
    USART1->CR1 = 0;
    USART1->CR2 = 0;
    USART1->CR3 = 0;

    // 8 ??? ??????, ???????? (even), 1 ????-???, ?????/????????, ????????? USART
    USART1->CR1 |= USART_CR1_M | USART_CR1_PCE | USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void USART3_SendByte(uint8_t data) {
    while ((USART1->SR & USART_SR_TXE) == 0);
    USART1->DR = data;
}

uint8_t USART3_ReceiveByte(void) {
    while ((USART1->SR & USART_SR_RXNE) == 0);
    return USART1->DR;
}


void receive_file_from_pc(void) {
    uint32_t expected_size;
    uint32_t i;

    expected_size  = (uint32_t)USART2_ReceiveByte();
    expected_size |= (uint32_t)USART2_ReceiveByte() << 8;
    expected_size |= (uint32_t)USART2_ReceiveByte() << 16;
    expected_size |= (uint32_t)USART2_ReceiveByte() << 24;

    if (expected_size > BUFFER_SIZE) {
        USART2_SendString("ERROR: File too big\r\n");
        return;
    }

    for (i = 0; i < expected_size; i++) {
        rx_buffer[i] = USART2_ReceiveByte();
    }

    USART2_SendString("OK: File received successfully\r\n");

    file_size = expected_size;
		
}


#define PIN_BOOT0   (1 << 0)
#define PIN_RESET   (1 << 1)

void Target_Control_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;   

    GPIOB->CRL &= ~(0x0F << (0*4));       
    GPIOB->CRL |=  (0b0010 << (0*4));      

    GPIOB->CRL &= ~(0x0F << (1*4));
    GPIOB->CRL |=  (0b0010 << (1*4));

    GPIOB->BRR  = (1 << 0);
    GPIOB->BSRR = (1 << 1);
}

uint8_t Bootloader_Sync(void) {
    while (USART3->SR & USART_SR_RXNE) {
        (void)USART3->DR;
    }
		USART2_SendString("b_0\r\n");
		
    USART3_SendByte(0x7F);

		USART2_SendString("Waiting for ACK...\r\n");
		uint32_t timeout = 500000;
		while (!(USART3->SR & USART_SR_RXNE)) {
				if (--timeout == 0) {
						USART2_SendString("Timeout\r\n");
						return 0;
				}
		}
		USART2_SendString("ACK received\r\n");
    uint8_t ack = USART3->DR;
    return (ack == 0x79);
}

void Target_EnterBootloader(void) {
    GPIOB->BSRR = (1 << 0);   // PB0 = 1 (BOOT0)
    GPIOB->BRR  = (1 << 1);   // PB1 = 0 (RESET)
    USART2_SendString("a_0\r\n");
		delay_ms(10);
    GPIOB->BSRR = (1 << 1);   
		USART2_SendString("a_1\r\n");
    delay_ms(200);
    
    if (Bootloader_Sync()) {
        USART2_SendString("Bootloader sync OK\r\n");
    } else {
        USART2_SendString("Bootloader sync FAILED\r\n");
    }
}

void Target_ExitBootloader(void) {
    GPIOB->BRR = PIN_BOOT0;    
    GPIOB->BRR = PIN_RESET;    
    delay_ms(10);
    GPIOB->BSRR = PIN_RESET;   
    delay_ms(50);
}


uint8_t Bootloader_SendCommand(uint8_t cmd) {
    USART3_SendByte(cmd);
    USART3_SendByte(~cmd);          
    uint8_t ack = USART3_ReceiveByte();
    return (ack == 0x79);           
}

uint8_t Bootloader_EraseMass(void) {
    if (!Bootloader_SendCommand(0x43)) return 0; 
		USART2_SendString("c_0\r\n");
    USART3_SendByte(0xFF);
    USART3_SendByte(0x00);
		USART2_SendString("c_1\r\n");
    uint8_t ack = USART3_ReceiveByte(); 
		return 1;
}

void Bootloader_WriteMemory(uint32_t address, uint8_t* data, uint16_t len) {
    if (!Bootloader_SendCommand(0x31)) return; 
		uint8_t addr_bytes[4];
    addr_bytes[0] = (address >> 24) & 0xFF; 
    addr_bytes[1] = (address >> 16) & 0xFF;
    addr_bytes[2] = (address >> 8) & 0xFF;
    addr_bytes[3] = (address & 0xFF);  
		uint8_t addr_checksum = addr_bytes[0] ^ addr_bytes[1] ^ addr_bytes[2] ^ addr_bytes[3];
			
    USART3_SendByte(addr_bytes[0]);
    USART3_SendByte(addr_bytes[1]);
    USART3_SendByte(addr_bytes[2]);
    USART3_SendByte(addr_bytes[3]);
    USART3_SendByte(addr_checksum);
	
    uint8_t ack = USART3_ReceiveByte();
    if (ack != 0x79) return;

    USART3_SendByte(len - 1);

		uint8_t data_checksum = (len - 1);
    for (uint16_t i = 0; i < len; i++) {
        USART3_SendByte(data[i]);
        data_checksum ^= data[i];
    }
    
    USART3_SendByte(data_checksum);
		
		
    ack = USART3_ReceiveByte(); 
}


void Bootloader_Go(uint32_t address) {
    if (!Bootloader_SendCommand(0x21)) return;
    USART3_SendByte((address >> 24) & 0xFF);
    USART3_SendByte((address >> 16) & 0xFF);
    USART3_SendByte((address >> 8) & 0xFF);
    USART3_SendByte(address & 0xFF);

}

void Program_Target(void) {
    if (file_size == 0) {
        USART2_SendString("No firmware\r\n");
        return;
    }
    USART2_SendString("Programming...\r\n");

    Target_EnterBootloader();
    delay_ms(100);  
		
		Bootloader_EraseMass();



    uint32_t addr = 0x08000000;
    uint32_t remaining = file_size;
    uint32_t offset = 0;
    while (remaining > 0) {
        uint16_t block = (remaining > 256) ? 256 : remaining;
        Bootloader_WriteMemory(addr + offset, &rx_buffer[offset], block);
        offset += block;
        remaining -= block;
        USART2_SendString(".");
    }
    USART2_SendString("\r\nWrite completed\r\n");

    Bootloader_Go(addr);
    Target_ExitBootloader();
    USART2_SendString("Target started\r\n");
    file_size = 0;
}

int main(void) {
    SystemCoreClockConfigure();
    USART2_Init();
    USART1_Init();
    Target_Control_Init();

    USART2_SendString("Ready to receive firmware file\r\n");

    while (1) {
        receive_file_from_pc();  
				USART2_SendString("Size: ");
				char buf[10];
				snprintf(buf, 10, "%lu\r\n", file_size);
				USART2_SendString(buf);
        Program_Target();          
        USART2_SendString("Ready for next firmware\r\n");
    }
}