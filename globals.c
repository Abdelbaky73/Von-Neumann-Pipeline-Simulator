/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include "globals.h"

int32_t memory[MEM_SIZE];

int32_t registers[NUM_REGISTERS];

int32_t PC = 0;

int clock_cycle = 1;

int instruction_count = 0;

int program_done = 0;

InstructionContext IF_Stage;
InstructionContext ID_Stage;
InstructionContext EX_Stage;
InstructionContext MEM_Stage;
InstructionContext WB_Stage;

InstructionContext empty_context(void) {
    InstructionContext ctx;
    memset(&ctx, 0, sizeof(InstructionContext));
    ctx.is_active = 0;
    ctx.cycles_remaining = 0;
    ctx.branch_taken = 0;
    return ctx;
}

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

int get_format(int opcode) {
    switch (opcode) {
        case OP_ADD:
        case OP_SUB:
        case OP_SLL:
        case OP_SRL:
            return FORMAT_R;
        case OP_MULI:
        case OP_ADDI:
        case OP_BNE:
        case OP_ANDI:
        case OP_XORI:
        case OP_LW:
        case OP_SW:
            return FORMAT_I;
        case OP_J:
            return FORMAT_J;
        default:
            return -1;
    }
}
