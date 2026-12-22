# Fault-Tolerant Bare-Metal MSP430G2553 Smart Room Controller & 45° EMI PCB

**Direct Register-Level Embedded C · Hardware EMI / Ground-Bounce I2C Bus Auto-Recovery (`UCSWRST`) · 45° EMI-Mitigated Custom KiCad PCB**

*Bartu Çakır — Electronics & Communication Engineering, Kocaeli University*

---

## 1. Engineering Problem & Hardware Architecture

Mixed-signal embedded boards sharing power rails between digital buses (`I2C`), wireless modules (`HC-05 Bluetooth`), and switching loads (`PWM LED`, `16×2 LCD backlight`) frequently suffer from transient **EMI and ground-bounce induced I2C bus deadlocks**.

This project implements an industrial-style **fault-tolerant, zero-DriverLib bare-metal C** controller on a **Texas Instruments MSP430G2553** running on a custom in-house etched KiCad PCB:

- **Clock System:** Factory-calibrated `1 MHz` DCO (`CALBC1_1MHZ` / `CALDCO_1MHZ`) driving `MCLK` and `SMCLK`.
- **Hardware I2C (`USCI_B0`, 100 kHz) with Auto-Recovery:** Every flag poll (`UCTXSTP`, `UCB0TXIFG`) is guarded by a non-blocking **10,000-cycle countdown timeout**. Upon EMI/ACK stall, `I2C_Write()` executes a hardware `UCSWRST` reset (`UCB0CTL1 |= UCSWRST`), drains bus parasitics, sets `i2c_error_flag`, cleanly aborts upper 4-bit PCF8574 LCD transactions, and re-initializes the bus + display on the next deterministic main-loop cycle without locking the CPU.
- **Interrupt-Driven UART (`USCI_A0`, 9600 baud):** Asynchronous RX ISR (`USCIAB0RX_VECTOR`, `UCA0BR0 = 104`, `UCBRS0`) guarantees Bluetooth mode overrides (`'1'` manual ON, `'0'` manual OFF, `'A'` auto) are never missed.
- **Analog & Actuator Peripherals:** `10-bit SAR ADC10` (`P1.0/A0`, digital buffer disabled via `ADC10AE0` to eliminate leakage) for LDR lux threshold, rising-edge-triggered `HC-SR501` PIR motion logic (`P2.0`), and `Timer_A1` `1 kHz` hardware PWM (`OUTMOD_7` on `P2.1`).

<p align="center">
  <img src="figures/system_block_diagram.png" width="32%" alt="MSP430 system block diagram" />
  <img src="figures/kicad_schematic.png" width="64%" alt="MSP430 KiCad schematic" />
</p>

---

## 2. EMI-Mitigated Custom KiCad PCB Design

- Routed high-frequency `I2C` lines (`P1.6 SCL`, `P1.7 SDA`) away from switching power traces.
- Applied **45° trace corner routing** across signal paths to minimize impedance discontinuities and radiated EMI.
- Local `AMS1117-3.3` linear voltage regulation with `10 µF / 100 nF` decoupling networks and `47 kΩ` reset pull-up stabilization.
- Fabricated and verified via toner-transfer copper etching and multimeter hardware fault isolation.

<p align="center">
  <img src="figures/kicad_45deg_emi_pcb_layout.png" width="54%" alt="KiCad 45-degree EMI routed PCB layout" />
</p>

---

## 3. Repository Structure

```text
├── firmware/
│   └── main.c              # Complete 327-line direct register-level MSP430G2553 C firmware
├── kicad/
│   ├── msp.kicad_pro       # KiCad project file
│   ├── msp.kicad_sch       # Full schematic
│   └── msp.kicad_pcb       # Custom 45° EMI-routed PCB layout
└── figures/                # Block diagram, schematic & PCB routing visuals
```
