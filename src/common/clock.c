#include "clock.h"


    // HSI16 / PLLM = 16 MHz / 1  = 16 MHz
    // PLLN = 16 * 10 = 160 MHz
    // PLLR = 160 / 2 = 80 MHz
    // SYSCLK = 80 MHz
    // AHB prescaler = 1 -> HCLK = 80 MHz
    // APB1 prescaler = 1 -> PCLK1 = 80 MHz
    // APB2 prescaler = 1 -> PCLK2 = 80 MHz

#define PLL_M_DIV 1U
#define PLL_N_MUL 10U
#define PLL_R_DIV 2U

void clock_init_80mhz(void)
{
    //HSI16
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U) { }

    //PLL_M_N_R off for configuration
    RCC->CR &= ~RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) != 0U) { }

    //PLL configuration: PLLSRC = HSI, PLLM = 1, PLLN = 10, PLLR = 2, PLLREN = 1
    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSI 
        | ((PLL_M_DIV - 1U) << RCC_PLLCFGR_PLLM_Pos) //00 = 1
        | (PLL_N_MUL << RCC_PLLCFGR_PLLN_Pos) 
        | ((PLL_R_DIV - 2U) << RCC_PLLCFGR_PLLR_Pos) //00 = 2
        | RCC_PLLCFGR_PLLREN;

    // Flash: 4 wait states for 80 MHz (Range 1) + prefetch, I-cache, D-cache.
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) 
        | FLASH_ACR_LATENCY_4WS
        | FLASH_ACR_PRFTEN 
        | FLASH_ACR_ICEN 
        | FLASH_ACR_DCEN;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_4WS) { }

    //PLL_M_N_R on after configuration
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) { }

    //rest prescalers = 1 and switch to PLL as system clock
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }

    // Update SystemCoreClock variable
    SystemCoreClockUpdate();
}

