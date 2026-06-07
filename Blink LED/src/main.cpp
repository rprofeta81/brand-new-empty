#include "stm32l4xx_hal.h"  // Include the core STM32L4 Hardware Abstraction Layer (HAL) library

// --- Hardware Mapping Definitions ---
#define LED_PIN           GPIO_PIN_5          // Define the target hardware pin as Pin 5
#define LED_GPIO_PORT     GPIOA               // Define the target peripheral hardware port as Port A
// Macro to enable the electronic clock gate for Port A (GPIOs cannot function without their clock enabled)
#define LED_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

// --- Function Prototypes ---
void SystemClock_Config(void);        // Prototype for setting up core processing speeds
static void MX_GPIO_Init(void);       // Prototype for configuring the physical LED pin

int main(void) {
    // 1. Reset all peripherals, initialize the Flash memory interface and the SysTick timer.
    // This establishes a baseline hardware state before running custom configurations.
    HAL_Init();

    // 2. Configure the system clock to run at 80 MHz using the internal oscillator (HSI)
    SystemClock_Config();

    // 3. Initialize the Port A Pin 5 hardware properties (Direction, speed, pull-up/down resistors)
    MX_GPIO_Init();

    // 4. Main execution loop (Runs infinitely)
    while (1) {
        // Invert the current logic state of PA5. If it is HIGH (3.3V), turn it LOW (0V); if LOW, turn it HIGH.
        HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_PIN);
        
        // Pause CPU execution for 500 milliseconds (0.5 seconds) using the internal SysTick counter
        HAL_Delay(500);
    }
}

// --- GPIO Configuration Function ---
static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0}; // Create an initialization structure filled with zeros

    // 1. Supply power/clock to GPIO Port A so it can process data
    LED_GPIO_CLK_ENABLE();

    // 2. Force the pin state to LOW (0 Volts) initially so the LED is strictly OFF upon boot
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, GPIO_PIN_RESET);

    // 3. Set up the specific parameters for Pin 5
    GPIO_InitStruct.Pin = LED_PIN;               // Specify that we are configuring Pin 5
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;  // Set pin to Output Push-Pull mode (can actively drive High or Low)
    GPIO_InitStruct.Pull = GPIO_NOPULL;          // Disengage internal pull-up or pull-down resistors
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // Keep frequency low to minimize electrical noise and power draw

    // 4. Write these configurations directly into the physical microcontroller hardware registers
    HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
}

// --- System Clock Configuration Function (Sets CPU speed to 80MHz) ---
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0}; // Structure to configure internal/external oscillators
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0}; // Structure to configure bus routers and pre-scalers

    // 1. Power up the power controller module to allow adjustment of internal voltage scaling
    __HAL_RCC_PWR_CLK_ENABLE();
    
    // Set internal core voltage scaling to Scale 1 (required for running the CPU at high speeds up to 80MHz)
    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) {
        while(1); // Trap the CPU in an infinite loop if voltage scaling fails (safety guard)
    }

    // 2. Configure the High-Speed Internal (HSI) Clock source
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI; // Select the internal 16 MHz RC oscillator
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;                  // Turn the HSI oscillator ON
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT; // Use default factory trimming calibration
    
    // 3. Set up the Phase-Locked Loop (PLL) multiplier to scale up our 16 MHz base clock
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;         // Turn the PLL circuit ON
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI; // Feed the 16 MHz HSI clock directly into the PLL input
    RCC_OscInitStruct.PLL.PLLM = 1;                      // Division factor M = 1 (16 MHz / 1 = 16 MHz)
    RCC_OscInitStruct.PLL.PLLN = 10;                     // Multiplication factor N = 10 (16 MHz * 10 = 160 MHz Voltage Controlled Oscillator)
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;          // Divide VCO by 7 for PLLSAI3 clock output (unused here)
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;          // Divide VCO by 2 for USB/OTG clock outputs (unused here)
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;          // Divide VCO by 2 for System Clock (160 MHz / 2 = 80 MHz Core Clock)
    
    // Apply the oscillator and PLL configurations to the hardware
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        while(1); // Trap the CPU if the clock system fails to stabilize/lock onto the frequency
    }

    // 4. Route the newly generated 80 MHz clock to the CPU Core and Internal Buses (AHB, APB1, APB2)
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2; // Target Core, Advanced High-performance, and Advanced Peripheral Buses
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK; // Select the PLL output (80 MHz) as the primary System Clock source
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;       // Do not divide Core clock; AHB bus runs at full 80 MHz
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;        // Do not divide AHB clock; APB1 Low-Speed peripheral bus runs at 80 MHz
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;        // Do not divide AHB clock; APB2 High-Speed peripheral bus runs at 80 MHz

    // Apply the bus clock configurations. FLASH_LATENCY_4 sets a 4-cycle wait-state delay because 
    // the flash memory hardware physically cannot keep up with reading data instructions at speeds as fast as 80 MHz.
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        while(1); // Trap the CPU if bus synchronization fails
    }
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