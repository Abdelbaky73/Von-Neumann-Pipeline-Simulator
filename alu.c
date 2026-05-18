/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include <stdint.h>
#include <stdio.h>
#include "globals.h"

void execute_alu(void) {

    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    if (EX_Stage.cycles_remaining == 1) {

        int32_t val_r2 = EX_Stage.val_r2;  
        int32_t imm    = EX_Stage.imm;     
        int shamt      = EX_Stage.shamt;   

        int32_t result = 0;

        switch (opcode) {

            case OP_ADD:

                result = EX_Stage.val_r1 + val_r2;
                printf("  [EX] ADD: %d + %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_SUB:

                result = EX_Stage.val_r1 - val_r2;
                printf("  [EX] SUB: %d - %d = %d\n", EX_Stage.val_r1, val_r2, result);
                break;

            case OP_MULI:

                result = val_r2 * imm;
                printf("  [EX] MULI: %d * %d = %d\n", val_r2, imm, result);
                break;

            case OP_ADDI:

                result = val_r2 + imm;
                printf("  [EX] ADDI: %d + %d = %d\n", val_r2, imm, result);
                break;

            case OP_ANDI:

                result = val_r2 & imm;
                printf("  [EX] ANDI: %d & %d = %d\n", val_r2, imm, result);
                break;

            case OP_XORI:

                result = val_r2 ^ imm;
                printf("  [EX] XORI: %d ^ %d = %d\n", val_r2, imm, result);
                break;

            case OP_SLL:

                result = val_r2 << shamt;
                printf("  [EX] SLL: %d << %d = %d\n", val_r2, shamt, result);
                break;

            case OP_SRL:

                result = (int32_t)((uint32_t)val_r2 >> shamt);
                printf("  [EX] SRL: %d >>> %d = %d\n", val_r2, shamt, result);
                break;

            default:

                break;
        }

        EX_Stage.alu_result = result;

        printf("  [EX] Cycle 1 of 2 complete for instruction at address %d (opcode %d)\n",
               EX_Stage.instruction_address, opcode);

    } else if (EX_Stage.cycles_remaining == 2) {

        printf("  [EX] Cycle 2 of 2 complete for instruction at address %d (opcode %d). "
               "ALU Result = %d\n",
               EX_Stage.instruction_address, opcode, EX_Stage.alu_result);
    }
}
