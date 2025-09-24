#include "uart.h"
#include "stm32l476xx.h"
#include "stm32l4xx.h"

#include <stdint.h>

void uart_init(void) {
    // Enable GPIOA and USART1 clocks
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    // PA9 = TX (AF7)
    GPIOA->MODER &= ~GPIO_MODER_MODE9_Msk;
    GPIOA->MODER |=  (2U << GPIO_MODER_MODE9_Pos);
    GPIOA->AFR[1] &= ~(0xFU << ((9U - 8U) * 4U));
    GPIOA->AFR[1] |=  (7U << ((9U - 8U) * 4U));
    GPIOA->OSPEEDR |= (3U << GPIO_OSPEEDR_OSPEED9_Pos);
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD9_Msk;

    // PA10 = RX (AF7)
    GPIOA->MODER &= ~GPIO_MODER_MODE10_Msk;
    GPIOA->MODER |=  (2U << GPIO_MODER_MODE10_Pos);
    GPIOA->AFR[1] &= ~(0xFU << ((10U - 8U) * 4U));
    GPIOA->AFR[1] |=  (7U << ((10U - 8U) * 4U));
    GPIOA->OSPEEDR |= (3U << GPIO_OSPEEDR_OSPEED10_Pos);
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD10_Msk;

    // Reset USART1
    RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST;

    // Configure USART1: 9600 baud, 8N1
    USART1->CR1 = 0;
    USART1->BRR = 80000000U / 9600U; // 0x208D
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_UE;
}

void uart_half_duplex_init() {
    // Enable GPIOA and USART1 clocks
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    // PA9 = TX/RX (AF7, single-wire)
    GPIOA->MODER &= ~GPIO_MODER_MODE9_Msk;
    GPIOA->MODER |=  (0b10 << GPIO_MODER_MODE9_Pos);
    GPIOA->AFR[1] &= ~(0xFU << ((9U - 8U) * 4U));
    GPIOA->AFR[1] |=  (0b0111 << ((9U - 8U) * 4U));
    GPIOA->OSPEEDR |= (0b11 << GPIO_OSPEEDR_OSPEED9_Pos);
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD9_Msk;
    GPIOA->PUPDR |=  (0b01 << GPIO_PUPDR_PUPD9_Pos); 

    // Reset USART1
    RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST;

    // Configure USART1: 9600 baud, 8N1, half-duplex
    USART1->CR1 = 0;
    USART1->BRR = 80000000U / 9600U;
    USART1->CR1 = USART_CR1_RE; // | USART_CR1_TE;
    USART1->CR3 = USART_CR3_HDSEL;
    USART1->CR1 |= USART_CR1_UE;
}


void uart_write_dm(uint8_t *buf, uint32_t len) {

}

void uart_write(uint8_t *buf, uint32_t len) {
    USART1->CR1 &= ~USART_CR1_RE; 
    USART1->CR1 |= USART_CR1_TE; 

    for (uint32_t i = 0; i < len; i++) {
        while ((USART1->ISR & USART_ISR_TXE) == 0) { }
        USART1->TDR = buf[i] & 0xFF;
    }

    while ((USART1->ISR & USART_ISR_TC) == 0) { }

    USART1->CR1 |= USART_CR1_RE; 
    USART1->CR1 &= ~USART_CR1_TE; 
}
