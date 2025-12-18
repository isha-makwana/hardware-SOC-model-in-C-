# Stage-1 SoC Simulator in C++

This repository contains a simple *System-on-Chip (SoC) simulator* implemented in C++, featuring a CPU, memory hierarchy, MMU, cache, bus interconnect, and memory-mapped peripherals. It’s designed for *educational purposes* to illustrate how a CPU interacts with memory and peripherals in a structured, object-oriented way.  

---

## Features

- *Memory Devices*  
  - ROM (read-only memory)  
  - Flash  
  - SRAM  
  - DDR  

- *Peripherals (Memory-Mapped I/O)*  
  - UART (prints transmitted characters)  
  - GPIO (prints updated state)  
  - ADC (returns a fixed sample)  
  - DAC (prints output value)  

- *CPU*  
  - Simple CPU interacting with memory via a functional cache  
  - Virtual → Physical address translation using a flat MMU  
  - Demonstrates cache write-back and read-through behavior  

- *Bus / Interconnect*  
  - Maps multiple memory and peripheral devices to unique address regions  
  - Decodes addresses to route CPU requests  

- *Functional Cache*  
  - Simple cache storing previously read values  
  - Supports read and write callbacks to underlying memory  

---

## How It Works

1. *Memory Initialization*: DDR, SRAM, Flash, and ROM are instantiated and attached to the bus.  
2. *Peripheral Setup*: UART, GPIO, ADC, and DAC are attached at specific memory-mapped addresses.  
3. *CPU Execution*:  
   - Maps virtual address 0x100 to DDR physical address 0x80000000.  
   - Writes 42 to DDR via the cache and reads it back.  
   - Exercises peripherals: sends characters via UART, updates GPIO state, reads ADC, and writes ADC sample to DAC.  
4. *Output*: Console logs indicate memory operations and peripheral interactions, validating correct behavior.  

Example runtime output:

CPU read DDR value = 42
UART TX: H
UART TX: i
GPIO state = 15
ADC sample read
DAC output = 1234
