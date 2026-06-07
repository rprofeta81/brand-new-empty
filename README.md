# STM32L476RG Tiny Machine Learning

An embedded systems C++ project that implements Tiny Machine Learning application on the **STMicroelectronics Nucleo-L476RG** development board using the native **STM32Cube Hardware Abstraction Layer (HAL)** framework.

## Project Overview

While many microcontrollers use the Arduino abstraction layer (`digitalWrite()`, `delay()`), this repository demonstrates how to interact directly with the hardware registers and timing systems using the official STMicroelectronics HAL. 

---

## Hardware Requirements

* **Development Board:** NUCLEO-L476RG (Cortex-M4)
* **Connection:** Mini-USB to USB Cable (connected to the onboard ST-LINK programmer)
* **Host Machine:** macOS / Windows / Linux

---

## Software Stack

* **IDE:** Visual Studio Code (VS Code)
* **Extension:** PlatformIO IDE
* **Framework:** `stm32cube` (Native Hardware Abstraction Layer)
* **Upload Protocol:** `stlink` via OpenOCD

---

## Configuration (`platformio.ini`)

The project is configured via PlatformIO to utilize the native toolchain rather than the Arduino subsystem. Below is the active configuration layout:

```ini
[env:nucleo_l476rg]
platform = ststm32
board = nucleo_l476rg
framework = stm32cube
upload_protocol = stlink
