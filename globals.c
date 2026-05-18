/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include "globals.h"

// I allocate a 2048-word array to represent our processor's main memory.
// Words 0-1023 are for instructions, and 1024-2047 are for data.
int32_t memory[MEM_SIZE];

// Here I define the 32 general-purpose registers (R0-R31) for the MIPS-like architecture.
// Remember that R0 will always be hardwired to 0 during execution!
int32_t registers[NUM_REGISTERS];

// This tracks the Program Counter (PC), pointing to the current instruction address.
int32_t PC = 0;

// I use this to keep track of the global clock cycle of the simulator.
int clock_cycle = 1;

// Stores the total number of instructions loaded from the assembly file.
int instruction_count = 0;

// A boolean flag I use to signal when the program has finished fetching all instructions.
int program_done = 0;

// These represent the pipeline stage registers. 
// They hold the instruction and its context as it travels through the 5 stages.
InstructionContext IF_Stage;
InstructionContext ID_Stage;
InstructionContext EX_Stage;
InstructionContext MEM_Stage;
InstructionContext WB_Stage;

// Helper function I wrote to generate a clean, empty pipeline context.
// I use this to initialize stages or when flushing instructions during a hazard.
InstructionContext empty_context(void) {
    InstructionContext ctx;
    memset(&ctx, 0, sizeof(InstructionContext)); // Zero out all fields
    ctx.is_active = 0;                           // Mark it as an empty bubble
    ctx.cycles_remaining = 0;
    ctx.branch_taken = 0;
    return ctx;
}

// A mapping function I created to convert raw opcodes back to their string mnemonics.
// This makes my debug logs and timeline printing much easier to read.
const char *opcode_to_string(int opcode) {
    switch (opcode) {
        case OP_ADD:  return "ADD";
        case OP_SUB:  return "SUB";
        case OP_MULI: return "MULI";
        case OP_ADDI: return "ADDI";
        case OP_BNE:  return "BNE";
        case OP_ANDI: return "ANDI";
        case OP_XORI: return "XORI";
        case OP_J:    return "J";
        case OP_SLL:  return "SLL";
        case OP_SRL:  return "SRL";
        case OP_LW:   return "LW";
        case OP_SW:   return "SW";
        default:      return "???";
    }
    return "???";
}

// I use this function to determine the instruction format (R, I, or J) based on the opcode.
// It's essential for knowing how to decode the raw 32-bit instruction properly.
int get_format(int opcode) {
    switch (opcode) {
        case OP_ADD:
        case OP_SUB:
        case OP_SLL:
        case OP_SRL:
            return FORMAT_R; // R-Type instructions
        case OP_MULI:
        case OP_ADDI:
        case OP_BNE:
        case OP_ANDI:
        case OP_XORI:
        case OP_LW:
        case OP_SW:
            return FORMAT_I; // I-Type instructions
        case OP_J:
            return FORMAT_J; // J-Type instruction
        default:
            return -1;
    }
}
