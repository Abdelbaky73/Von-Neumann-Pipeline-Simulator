/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include <stdint.h>
#include <stdio.h>
#include "globals.h"

void execute_branch(void) {

    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    if (opcode != OP_BNE && opcode != OP_J) {
        return;
    }

    if (EX_Stage.cycles_remaining == 1) {

        switch (opcode) {

            case OP_BNE:

                if (EX_Stage.val_r1 != EX_Stage.val_r2) {
                    EX_Stage.branch_taken  = 1;
                    EX_Stage.branch_target = EX_Stage.instruction_address + 1 + EX_Stage.imm;
                    printf("  [EX] BNE: R1(%d) != R2(%d) -> TAKEN, target = %d\n",
                           EX_Stage.val_r1, EX_Stage.val_r2, EX_Stage.branch_target);
                } else {
                    EX_Stage.branch_taken  = 0;
                    printf("  [EX] BNE: R1(%d) == R2(%d) -> NOT TAKEN\n",
                           EX_Stage.val_r1, EX_Stage.val_r2);
                }
                break;

            case OP_J:

                EX_Stage.branch_taken  = 1;
                EX_Stage.branch_target =
                    (EX_Stage.instruction_address & 0xF0000000) | EX_Stage.address;
                printf("  [EX] J: Unconditional jump -> target = %d\n",
                       EX_Stage.branch_target);
                break;
        }

        printf("  [EX] Cycle 1 of 2 complete for branch/jump at address %d (opcode %d)\n",
               EX_Stage.instruction_address, opcode);

    } else if (EX_Stage.cycles_remaining == 2) {

        printf("  [EX] Cycle 2 of 2 complete for branch/jump at address %d (opcode %d). "
               "branch_taken = %d, target = %d\n",
               EX_Stage.instruction_address, opcode,
               EX_Stage.branch_taken, EX_Stage.branch_target);
    }
}
