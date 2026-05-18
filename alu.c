#include <stdint.h>
#include <stdio.h>
#include "globals.h"

/*
 * QUICK MAP FOR EVAL - alu.c
 * execute_alu() is the ALU part of EX stage.
 * first checks if EX has an instruction.
 * if cycles_remaining == 1: do the real math.
 * if cycles_remaining == 2: just print/hold result, because EX is 2 cycles.
 *
 * Ops here:
 * ADD, SUB, MULI, ADDI, ANDI, XORI, SLL, SRL.
 * Not here:
 * BNE/J are in branch.c.
 * LW/SW memory work is in MemoryAccess() in pipeline_simulator.c.
 */

// This is my core ALU execution logic for the EX stage of the pipeline.
// It handles all the arithmetic and logical operations for my processor.
void execute_alu(void) {

    // If EX is empty/bubble, nothing to do.
    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    // EX is 2 cycles. Math happens only on first EX cycle.
    if (EX_Stage.cycles_remaining == 1) {

        // Values were read in Decode and stored in EX_Stage.
        int32_t val_r2 = EX_Stage.val_r2;  
        int32_t imm    = EX_Stage.imm;     
        int shamt      = EX_Stage.shamt;   

        // Final ALU output for this instruction.
        int32_t result = 0;

        switch (opcode) {

            case OP_ADD:
                // ADD: R3 = R1 + R2.
                result = EX_Stage.val_r1 + val_r2;
                printf("  [EX] ADD: %d + %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_SUB:
                // SUB: R3 = R1 - R2.
                result = EX_Stage.val_r1 - val_r2;
                printf("  [EX] SUB: %d - %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_MULI:
                // MULI: R1 = R2 * IMM.
                result = val_r2 * imm;
                printf("  [EX] MULI: %d * %d = %d\n", val_r2, imm, result);
                break;

            case OP_ADDI:
                // ADDI: R1 = R2 + IMM.
                result = val_r2 + imm;
                printf("  [EX] ADDI: %d + %d = %d\n", val_r2, imm, result);
                break;

            case OP_ANDI:
                // Bitwise AND with the immediate.
                result = val_r2 & imm;
                printf("  [EX] ANDI: %d & %d = %d\n", val_r2, imm, result);
                break;

            case OP_XORI:
                // Bitwise XOR with the immediate.
                result = val_r2 ^ imm;
                printf("  [EX] XORI: %d ^ %d = %d\n", val_r2, imm, result);
                break;

            case OP_SLL:
                // Logical shift left.
                result = val_r2 << shamt;
                printf("  [EX] SLL: %d << %d = %d\n", val_r2, shamt, result);
                break;

            case OP_SRL:
                // Logical shift right. Cast unsigned so C fills with zeros.
                result = (int32_t)((uint32_t)val_r2 >> shamt);
                printf("  [EX] SRL: %d >>> %d = %d\n", val_r2, shamt, result);
                break;

            default:
                // Branch and memory ops pass through here.
                break;
        }

        // Save result so MEM/WB can carry it later.
        EX_Stage.alu_result = result;

        printf("  [EX] Cycle 1 of 2 complete for instruction at address %d (opcode %d)\n",
               EX_Stage.instruction_address, opcode);

    } else if (EX_Stage.cycles_remaining == 2) {
        // Second EX cycle. No recompute, just keeping timing correct.
        printf("  [EX] Cycle 2 of 2 complete for instruction at address %d (opcode %d). "
               "ALU Result = %d\n",
               EX_Stage.instruction_address, opcode, EX_Stage.alu_result);
    }
}
