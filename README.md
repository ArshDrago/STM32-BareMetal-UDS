# Bare-Metal UDS Diagnostic Server on STM32

## Overview
This project implements an ISO-14229 Unified Diagnostic Services (UDS) server on an STM32F446RE microcontroller using **Bare-Metal Embedded C** (no HAL/Standard Peripheral Libraries). It demonstrates a complete hardware-in-the-loop diagnostic system verified by a custom Raspberry Pi Pico CAN Sniffer.

## Features
- **Bare-Metal Drivers:** Custom drivers for CAN, UART, GPIO, and RCC written from scratch using register maps.
- **UDS Protocol Stack:** Implemented ISO-14229 services:
  - `0x10` Diagnostic Session Control
  - `0x22` Read Data By Identifier (VIN Reading)
- **Physical Layer Validation:** Verified signal integrity using a custom-built logic analyzer (Pico + PIO).

## Hardware Setup
- **ECU:** STM32 Nucleo-F446RE
- **Transceiver:** TJA1050 (5V)
- **Tool:** Raspberry Pi Pico (with Voltage Divider Level Shifter)

## Project Structure
- `firmware/stm32_ecu`: The main C source code (STM32CubeIDE project).
- `firmware/pico_tool`: The MicroPython sniffer script for validation.
- `docs/`: Technical report and architecture diagrams.

## Roadmap
- [x] **Phase 1:** Driver Development & UDS Stack (Completed)
- [x] **Phase 2:** Hardware Validation Tool (Completed)
- [ ] **Phase 3:** Secure Bootloader over CAN (In Progress)