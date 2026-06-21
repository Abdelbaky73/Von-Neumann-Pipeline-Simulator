# Von Neumann Pipeline Simulator

A 5-stage pipelined Von Neumann processor simulator written in C, originally built as a final project for Computer Systems Architecture (CSEN601).

## Features

- **5-Stage Pipeline:** Instruction Fetch (IF), Instruction Decode (ID), Execute (EX), Memory Access (MEM), and Write Back (WB).
- **Von Neumann Architecture:** Shared memory space for both instructions and data (2048 words × 32 bits).
- **Hazard Handling:** Full support for resolving structural and data hazards using Data Forwarding and Load-Use Stalling.
- **Instruction Set Architecture (ISA):** Simulates 12 operations across R, I, and J formats (e.g., `ADD`, `SUB`, `LW`, `SW`, `BNE`, `J`).
- **Web GUI Dashboard:** An interactive graphical interface that provides an assembly editor, cycle-by-cycle stepping, and live status of all 32 registers and memory addresses.

## Architecture & Timings

The simulator features a strict 5-stage pipeline running up to 4 instructions in parallel. 

- The **IF** and **MEM** stages use the shared memory bus and never operate in the same clock cycle.
- **ID** and **EX** stages take exactly 2 cycles to complete.
- Contains 31 general-purpose registers (R1-R31), a hardwired Zero Register (R0), and a Program Counter (PC).

## Running the Simulator

To compile and run the simulator from the command line:

```bash
# Compile the project
gcc main.c globals.c parser.c pipeline_simulator.c -o simulator.exe

# Run the executable
./simulator.exe
```

## Background
Originally developed by Team 08 ("Bobos") for Package 1: *Spicy Von Neumann Fillet with extra shifts*.
