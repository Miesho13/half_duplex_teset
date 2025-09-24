#include "stm32l476xx.h"
#include "stm32l4xx.h"
#include "system_stm32l4xx.h"
#include "uart.h"


void rcc_config_sysclk_80mhz(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    PWR->CR1 &= ~PWR_CR1_VOS_Msk;
    PWR->CR1 |= (1U << PWR_CR1_VOS_Pos);
    while ((PWR->SR2 & PWR_SR2_VOSF) != 0) { }

    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_Msk) | FLASH_ACR_LATENCY_4WS;

    RCC->CR |= RCC_CR_MSION;
    while ((RCC->CR & RCC_CR_MSIRDY) == 0) { }

    RCC->CR |= RCC_CR_MSIRGSEL; 
    RCC->CR = (RCC->CR & ~RCC_CR_MSIRANGE_Msk) |
              (6U << RCC_CR_MSIRANGE_Pos); // 6 => 4 MHz
    while ((RCC->CR & RCC_CR_MSIRDY) == 0) { }

    if (RCC->CR & RCC_CR_PLLON) {
        RCC->CR &= ~RCC_CR_PLLON;
        while (RCC->CR & RCC_CR_PLLRDY) { }
    }

    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_MSI     |   
                   (0U << RCC_PLLCFGR_PLLM_Pos) |
                   (40U << RCC_PLLCFGR_PLLN_Pos) | 
                   (0U << RCC_PLLCFGR_PLLR_Pos) |
                   RCC_PLLCFGR_PLLREN;          

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0) { }

    RCC->CFGR &= ~(RCC_CFGR_HPRE_Msk |
                   RCC_CFGR_PPRE1_Msk |
                   RCC_CFGR_PPRE2_Msk);

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_Msk) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_PLL) { }

    SystemCoreClock = 80000000U;
}

static inline uint32_t mco_presc_code_for(uint32_t sysclk_hz, uint32_t max_out_hz)
{
    if (max_out_hz == 0 || sysclk_hz <= max_out_hz) return 0; // /1
    uint32_t div = (sysclk_hz + max_out_hz - 1) / max_out_hz; // sufit(sys/max)
    if (div <= 2)  return 1;   // /2
    if (div <= 4)  return 2;   // /4
    if (div <= 8)  return 3;   // /8
    /* inaczej: /16 */
    return 4;
}

void config_mso_sysclk(uint32_t max_out_hz)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    (void)RCC->AHB2ENR;

    // PA8 -> AF0 (MCO)
    GPIOA->MODER   &= ~GPIO_MODER_MODE8_Msk;
    GPIOA->MODER   |=  (2U << GPIO_MODER_MODE8_Pos);
    GPIOA->AFR[1]  &= ~(0xFU << 0);  // AF0 = MCO
    GPIOA->OTYPER  &= ~GPIO_OTYPER_OT8;
    GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8_Msk;
    GPIOA->OSPEEDR |=  (3U << GPIO_OSPEEDR_OSPEED8_Pos);
    GPIOA->PUPDR   &= ~GPIO_PUPDR_PUPD8_Msk;

    uint32_t presc_code = mco_presc_code_for(SystemCoreClock, max_out_hz);

    RCC->CFGR &= ~(RCC_CFGR_MCOSEL_Msk | RCC_CFGR_MCOPRE_Msk);
    RCC->CFGR |=  (1U << RCC_CFGR_MCOSEL_Pos) | (presc_code << RCC_CFGR_MCOPRE_Pos);
    // 1U << MCOSEL_Pos => SYSCLK
}

int main() {
    SystemInit();
    rcc_config_sysclk_80mhz();
    SystemCoreClockUpdate();
    config_mso_sysclk(2000000U);

    uart_half_duplex_init();

    uint8_t msg[] = "test\n\r";
    while (1) {
        uart_write(msg, sizeof(msg));
        for (int i = 0; i < 10000000; i++) { }
    }
}
