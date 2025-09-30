


# STM32 FreeRTOS Temperature Monitor

This project runs on an **STM32 Nucleo-F446RE** board and demonstrates how to use **FreeRTOS** with multiple tasks, a queue, a mutex, and a software timer.

The system reads temperature from an **LM35 sensor**, compares it with a threshold set by a **potentiometer**, and controls an LED accordingly. It also logs the values to UART for monitoring.

---

## Features

- **LM35 Task**: Reads temperature via ADC1 and writes the value into a FreeRTOS queue.  
- **Logger Task**: Reads the latest temperature from the queue and prints it to USART2 (115200 baud).  
- **LED Control Task**: Compares the temperature against the shared threshold (protected by a mutex).  
  - If above threshold → starts a **software timer** that blinks the LED.  
  - If below threshold → stops blinking and forces LED OFF.  
- **Potentiometer Task**: Reads ADC2 input, maps it to a temperature threshold, and updates the shared variable using a mutex.  

---

## Block Diagram

![System Diagram](diagram.svg)

---

## Hardware Setup

- **STM32 Nucleo-F446RE**  
- **LM35** temperature sensor → ADC1 (PC0 / Channel 10)  
- **Potentiometer (B20k)** → ADC2 (PC1 / Channel 11)  
- **LED** on PA0 (external) or onboard LED on PA5  
- **UART2** (TX/RX via USB ST-Link) at 115200 baud  

---

## FreeRTOS Resources

- **Queue**: `xTempQ` → holds latest temperature reading  
- **Mutex**: `xThresholdMtx` → protects threshold variable  
- **Software Timer**: `blinkTimer` → toggles LED every 2s  

---

## Build & Run

1. Open project in **STM32CubeIDE**.  
2. Generate code with CubeMX (if needed).  
3. Flash to the Nucleo board.  
4. Open a serial terminal (115200 baud, 8N1) to see the log output.  

---

## Example UART Output

```

T=24 C
POT raw=2500, 61% -> Thr=29 C

```

---


