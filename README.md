# ARM Cortex-M3 (NXP LPC1768) Embedded Firmware & Peripherals

<div align="center">

![MCU](https://img.shields.io/badge/MCU-NXP_LPC1768-00599C?style=for-the-badge&logo=nxp&logoColor=white)
![Core](https://img.shields.io/badge/Core-ARM_Cortex--M3-0091BD?style=for-the-badge&logo=arm&logoColor=white)
![IDE](https://img.shields.io/badge/Toolchain-Keil_µVision-002B49?style=for-the-badge&logoColor=white)
![Language](https://img.shields.io/badge/Language-C_%26_ARM_Assembly-A8B9CC?style=for-the-badge&logo=c&logoColor=black)

</div>

Bare-metal firmware development, peripheral interfacing, and low-level driver programming on the **NXP LPC1768** microcontroller (ARM Cortex-M3 core, 32-bit RISC architecture up to 100 MHz).

Developed as part of the **Digital Electronic Systems (SED)** engineering curriculum at **Escuela Politécnica Superior (Universidad de Alcalá)**.

---

## 🎯 Engineering Highlights & Implemented Features

* **Direct Register Manipulation (Bare-Metal):** Configuration of Memory-Mapped I/O registers (`LPC_PINCON`, `LPC_GPIO`, `LPC_SC`, `LPC_TIM`, `LPC_DAC`) without third-party abstraction layers.
* **NVIC Interrupt Vectoring & Priority Grouping:** Multi-source external and timer interrupt service routines (`EINT0`–`EINT2`, `TIMER0`, `TIMER1`, `SysTick`) with programmable edge polarity, software debouncing, and priority arbitration via the Nested Vectored Interrupt Controller.
* **Real-Time Periodic Scheduling & Multiplexing (SysTick):** Interrupt-driven digital clock, stopwatch, and 6-digit 7-segment display multiplexing with finite state machine (FSM) control.
* **Hardware Timers & Dual-Match PWM:** 32-bit Timer0/Timer1/Timer2 prescaler math, multi-Match (`MR0`–`MR3`) state transitions, dual Match Register (`MR0`/`MR1`) PWM synthesis with GPIO duty-cycle selection, and low-power `__WFI()` idling.
* **10-Bit Analog Waveform Synthesis (DAC):** Timer-paced Digital-to-Analog conversion (`P0.26`) generating sine, square, and sawtooth waveforms with real-time frequency and shape switching.
* **Fast GPIO & Pin Multiplexing:** Bidirectional bitwise LED sequencers, pull-up/pull-down resistor control (`PINMODE`), and J-Link debug routines.

---

## 📁 Repository Structure

```text
arm-cortex-embedded-systems/
├── 01-assembly-fundamentals/
│   ├── addressing_modes.s       # Direct, register-indirect, and pre/post-indexed addressing
│   └── memory_and_stack.s       # Stack pointer manipulation, memory blocks, and register initialization
├── 02-gpio-and-pinmux/
│   ├── gpio_sequencer.c         # Fast GPIO bitwise shifter and bidirectional LED sequencer
│   ├── jlink_gpio_debug.c       # Pin multiplexing (PINSEL/PINMODE) and Segger J-Link debugging
│   ├── delay.c                  # Calibrated busy-wait millisecond delay driver
│   └── delay.h                  # Delay function prototypes
├── 03-external-interrupts-nvic/
│   └── eint_priority_handlers.c # Dual EINT0/EINT1 with edge triggers, NVIC priority, and GPIO handshake
├── 04-systick-timer/
│   └── systick_digital_clock.c  # Core SysTick periodic timer maintaining digital clock with EINT0 reset
├── 05-hardware-timers/
│   ├── timer_match_interrupt.c  # 32-bit Timer1 prescaler, Match Register 0, and interrupt routines
│   └── timer1_pwm_controller.c  # Dual-Match (MR0/MR1) hardware PWM with GPIO duty-cycle selection
├── 06-dac-signal-generator/
│   ├── dac_sawtooth_ramp.c      # 10-bit DAC sawtooth ramp generator on P0.26
│   └── dac_waveform_synthesizer.c # Timer0 + EINT1/EINT2 multi-waveform DAC synthesizer
├── 07-7seg-display-fsm/
│   └── systick_7seg_fsm.c       # 6-digit 7-segment multiplexed display, debouncing, and 2-state FSM
└── 08-traffic-light-fsm/
    └── pc2_traffic_controller.c # 6-state traffic & pedestrian intersection FSM with Timer1/Timer2 & EINT2/3
```

---

## 🔬 Hardware & Peripheral Architecture

### 1. Low-Level Assembly (`01-assembly-fundamentals`)
- Execution on ARMv7-M Thumb-2 instruction set.
- Vector Table initialization and Stack Pointer setup (`STACK_TOP = 0x10000200`).
- Demonstration of load/store multiple (`LDM`/`STM`) and stack frame mechanics (`PUSH`/`POP`).

### 2. General Purpose Input/Output & Pinmux (`02-gpio-and-pinmux`)
- Pin Function Select (`PINSEL0` to `PINSEL7`) to assign physical pins to GPIO or dedicated hardware controllers.
- Pin Mode configuration (`PINMODE`) for tri-state, pull-up, and pull-down configurations.
- Bidirectional circular bit-shifting on port `P0.[0..3]` with register-level port masking (`FIODIR`, `FIOCLR`, `FIOPIN`).
- Hardware verification with Segger J-Link logic probes.

### 3. Nested Vectored Interrupt Controller & EINT (`03-external-interrupts-nvic`)
- Hardware pin mapping: `P2.10` $\rightarrow$ `EINT0` and `P2.11` $\rightarrow$ `EINT1`.
- Edge detection logic via `EXTMODE` and polarity selection via `EXTPOLAR` (e.g., falling edge on `EINT1`, rising edge on `EINT0`).
- Priority arbitration using `NVIC_SetPriorityGrouping(4)` and sub-priority assignment (`NVIC_SetPriority`).
- Interrupt flag acknowledgment and clearing in `EXTINT` and pending IRQs in `NVIC_ClearPendingIRQ`.

### 4. SysTick Core Timer (`04-systick-timer`)
- 24-bit core system timer configured at 100 MHz clock frequency (`SysTick->LOAD`, `SysTick->CTRL = 0x7`).
- Implemented real-time clock tracking `segundos` and `minutos` non-blocking state machine.
- Asynchronous reset capability tied to external push-button interrupt (`EINT0_IRQHandler`).

### 5. 32-Bit Hardware Timers & Dual-Match PWM (`05-hardware-timers`)
- Peripheral power control via System Control register (`LPC_SC->PCONP`).
- Peripheral Clock selection (`PCLKSEL0`) to clock Timer1 at $CCLK / 2$ (50 MHz).
- Prescaler (`PR`) and dual Match Registers (`MR0`/`MR1`) for accurate frequency synthesis, interrupt-driven PWM duty-cycle control on `P1.29`, and selection via `P2.10`–`P2.11`.

### 6. 10-Bit DAC Signal Generator (`06-dac-signal-generator`)
- Pin function routing for `P0.26` (`AOUT` via `PINSEL1`) and `LPC_DAC->DACR` biasing (`DAC_BIAS`).
- Lookup-table generation (50 samples) for sine, square, and sawtooth waveforms driven by `TIMER0_IRQHandler`.
- Dynamic waveform selection (`EINT1` on `P2.11`) and hardware frequency scaling from 4-bit GPIO input (`P1.21`–`P1.24` via `EINT2` on `P2.12`) with NVIC preemption priorities (`TIMER0 > EINT1 > EINT2`).

### 7. Multiplexed 7-Segment Display & FSM (`07-7seg-display-fsm`)
- `SysTick` timebase at 0.25 ms (`4 kHz`) driving 6 common-anode 7-segment displays (`P0.4`–`P0.9` digit enable, `P2.0`–`P2.7` segment bus).
- Software switch debouncing (`200` ticks) inside `EINT1`/`EINT2` handlers and 2-state finite state machine toggling between multiplexed text (`-PrEc-`) and countdown operation.

### 8. Intelligent Intersection & Pedestrian Traffic Controller (`08-traffic-light-fsm`)
- 6-state finite state machine (`ESTADO0`–`ESTADO3`, `ESTADO0b`, `ESTADO2b`) orchestrating 6 traffic/pedestrian signals across Ports 0 and 1.
- `TIMER1` configured with all four Match Registers (`MR0`–`MR3`) for state transition timing, dynamically extending cycles on pedestrian crossings.
- `TIMER2` (`1 ms` tick) driving 6-digit 7-segment multiplexing (`E0-XX.X` countdown) and amber/green pedestrian blinking.
- Preemptive NVIC prioritization (`TIMER1 > TIMER2 > EINT2 > EINT3`) for asynchronous pedestrian requests (`P2.12`–`P2.13`) with CPU sleep mode (`__WFI()`).

---

## 🛠️ Toolchain & Development Environment

1. **IDE:** [Keil µVision 5](https://www.keil.com/) (MDK-ARM).
2. **Device Family Pack:** NXP LPC1700 Series Device Support (`LPC17xx_DFP`).
3. **Hardware / Simulator:** NXP LPC1768 board (Cortex-M3) / Keil µVision Simulator & Segger J-Link over SWD.

---

## 👤 Author

**Jesús Gay Canelada**  
Telematics Engineering Student @ Universidad de Alcalá (UAH)  
- LinkedIn: [linkedin.com/in/jesus-gay](https://www.linkedin.com/in/jesus-gay)  
- GitHub: [@JesusGC03](https://github.com/JesusGC03)  
- Email: [jgaycanelada@gmail.com](mailto:jgaycanelada@gmail.com)
