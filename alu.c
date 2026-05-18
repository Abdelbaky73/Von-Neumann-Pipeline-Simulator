/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include <stdint.h>
#include <stdio.h>
#include "globals.h"

// This is my core ALU execution logic for the EX stage of the pipeline.
// It handles all the arithmetic and logical operations for my processor.
void execute_alu(void) {

    // First, I check if there is an actual instruction to execute in this stage.
    // If it's a bubble (not active), I just skip doing anything.
    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    // My pipeline requires the Execute stage to take exactly 2 cycles.
    // I perform the actual calculation during the FIRST cycle.
    if (EX_Stage.cycles_remaining == 1) {

        // Here I pull the decoded values out of the pipeline register to use in my ALU.
        int32_t val_r2 = EX_Stage.val_r2;  
        int32_t imm    = EX_Stage.imm;     
        int shamt      = EX_Stage.shamt;   

        // This variable will hold the final computed output of my ALU.
        int32_t result = 0;

        switch (opcode) {

            case OP_ADD:
                // For ADD, I simply add val_r1 and val_r2.
                // Note: R1 and R2 are sources, R3 is the destination.
                result = EX_Stage.val_r1 + val_r2;
                printf("  [EX] ADD: %d + %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_SUB:
                // For SUB, I subtract val_r2 from val_r1.
                result = EX_Stage.val_r1 - val_r2;
                printf("  [EX] SUB: %d - %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_MULI:
                // For MULI, I multiply the register value by the immediate value.
                result = val_r2 * imm;
                printf("  [EX] MULI: %d * %d = %d\n", val_r2, imm, result);
                break;

            case OP_ADDI:
                // For ADDI, I add the sign-extended immediate to the register value.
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
                // Logical shift left. I shift the register value by 'shamt' bits.
                result = val_r2 << shamt;
                printf("  [EX] SLL: %d << %d = %d\n", val_r2, shamt, result);
                break;

            case OP_SRL:
                // Logical shift right. I cast to an unsigned integer here so that
                // C performs a logical right shift instead of an arithmetic one.
                result = (int32_t)((uint32_t)val_r2 >> shamt);
                printf("  [EX] SRL: %d >>> %d = %d\n", val_r2, shamt, result);
                break;

            default:
                // My ALU doesn't handle branches (BNE, J) or memory ops (LW, SW).
                // I pass those through to other stages.
                break;
        }

        // Now that the computation is done, I store it in the pipeline register.
        EX_Stage.alu_result = result;

        printf("  [EX] Cycle 1 of 2 complete for instruction at address %d (opcode %d)\n",
               EX_Stage.instruction_address, opcode);

    } else if (EX_Stage.cycles_remaining == 2) {
        // This is the second cycle of my Execute stage. The actual math was already
        // done in cycle 1, so here I just wait for the clock cycle to complete.
        printf("  [EX] Cycle 2 of 2 complete for instruction at address %d (opcode %d). "
               "ALU Result = %d\n",
               EX_Stage.instruction_address, opcode, EX_Stage.alu_result);
    }
}
