// Include STM32L4 HAL library
#include "stm32l4xx_hal.h"  

#define LED_PIN           GPIO_PIN_5          
#define LED_GPIO_PORT     GPIOA               
// Enable GPIOA clock
#define LED_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

void SystemClock_Config(void);        // sets up core processing speeds
static void GPIO_Init(void);       // configures the physical LED pin

int main(void) {
    // reset all peripherals, initialize the Flash memory interface and the SysTick timer.
    HAL_Init();

    // configure the system clock to run at 80 MHz using the internal oscillator (HSI)
    SystemClock_Config();

    // initialize the Port A Pin 5 
    GPIO_Init();

    // main loop
    while (1) {
        // Invert the current logic state of PA5. If it is HIGH (3.3V), turn it LOW (0V); if LOW, turn it HIGH.
        HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_PIN);
        
        // Pause for 500 milliseconds
        HAL_Delay(500);
    }
}

static void GPIO_Init(void) {
    // Enable the GPIOA clock 
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    // set Pin 5 to General Purpose Output Mode
    GPIOA->MODER &= ~(0x3 << 10);   // clear
    GPIOA->MODER |= (0x1 << 10);    // set to 0x1 (General purpose output mode)

    // configure the Output Type to Push-Pull (0x0)
    GPIOA->OTYPER &= ~(0x1 << 5);     // clear 2 bits for push-pull (0x0)

    // configure No Pull-up and No Pull-down resistors (0x0)
    GPIOA->PUPDR &= ~(0x3 << 10);      // clear 2 bits for no pull-up/pull-down (0x0)

    // configure Output Speed to Low Speed
    GPIOA->OSPEEDR &= ~(0x3 << 10); // clear 2 bits for low speed (0x0)

    // set initial state of the pin to LOW so the LED starts turned OFF
    GPIOA->BRR = (0x1 << 5);     // write a 1 to BRR clears PA5 cleanly
}

void SystemClock_Config(void) {
    // enable clock 
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_VOS) | PWR_CR1_VOS_0;

    // turn on HSI (16 MHz) and wait
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    // configure PLL: HSI (16 MHz) / M(1) * N(10) / R(2) = 80 MHz
    RCC->PLLCFGR &= ~(RCC_PLLCFGR_PLLSRC | RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN | RCC_PLLCFGR_PLLR);
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLSRC_HSI;  
    RCC->PLLCFGR |= (0 << RCC_PLLCFGR_PLLM_Pos); 
    RCC->PLLCFGR |= (10 << RCC_PLLCFGR_PLLN_Pos); 
    RCC->PLLCFGR |= (0 << RCC_PLLCFGR_PLLR_Pos); 
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN; 

    // turn on PLL and wait
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // configure prescalers
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);

    // flash Latency: 4 wait states for 80 MHz
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | FLASH_ACR_LATENCY_4WS;

    // switch System Clock over to the PLL
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    SystemCoreClock = 80000000;             // Update bare-metal clock variable
    
    uint32_t hclkFreq = HAL_RCC_GetHCLKFreq(); // Fetch current HCLK frequency from registers
    HAL_InitTick(TICK_INT_PRIORITY);        // Re-initialize SysTick timer with the new 80MHz baseline
}

extern "C" {
    /**
      * @brief This function handles System tick timer interrupts.
      * PlatformIO requires this to increment the HAL millisecond counter.
      */
    void SysTick_Handler(void) {
        HAL_IncTick(); 
    }
}