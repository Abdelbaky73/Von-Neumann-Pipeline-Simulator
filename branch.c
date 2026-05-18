#include <stdint.h>
#include <stdio.h>
#include "globals.h"

/*
 * QUICK MAP FOR EVAL - branch.c
 * execute_branch() is still part of EX stage.
 * It only cares about BNE and J.
 * cycle 1 of EX: calculate taken/not taken and target.
 * cycle 2 of EX: no new calc, just keep timing.
 *
 * Important:
 * This file does NOT flush. It only sets branch_taken and branch_target.
 * pipeline_simulator.c does the flush later when this instruction reaches WB.
 */

// This is my secondary execution unit for handling control flow (BNE and J instructions).
// It runs in the Execute (EX) stage right after my main ALU.
void execute_branch(void) {

    // Empty EX stage, skip.
    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    // Not BNE/J, so this file has nothing to do.
    if (opcode != OP_BNE && opcode != OP_J) {
        return;
    }

    // Branch calculation happens only on first EX cycle.
    if (EX_Stage.cycles_remaining == 1) {

        switch (opcode) {

            case OP_BNE:
                // BNE: if R1 != R2, jump relative to this instruction address.

                if (EX_Stage.val_r1 != EX_Stage.val_r2) {
                    // Taken target = branch address + 1 + immediate.
                    EX_Stage.branch_taken  = 1;
                    EX_Stage.branch_target = EX_Stage.instruction_address + 1 + EX_Stage.imm;
                    printf("  [EX] BNE: R1(%d) != R2(%d) -> TAKEN, target = %d\n",
                           EX_Stage.val_r1, EX_Stage.val_r2, EX_Stage.branch_target);
                } else {
                    // Not taken, normal next instruction continues.
                    EX_Stage.branch_taken  = 0;
                    printf("  [EX] BNE: R1(%d) == R2(%d) -> NOT TAKEN\n",
                           EX_Stage.val_r1, EX_Stage.val_r2);
                }
                break;

            case OP_J:
                // J: upper 4 bits of PC + 28-bit address field.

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
