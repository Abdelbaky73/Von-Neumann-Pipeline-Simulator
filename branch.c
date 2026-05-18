/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include <stdint.h>
#include <stdio.h>
#include "globals.h"

// This is my secondary execution unit for handling control flow (BNE and J instructions).
// It runs in the Execute (EX) stage right after my main ALU.
void execute_branch(void) {

    // Same as my ALU, I check if this stage actually has an instruction to process.
    if (!EX_Stage.is_active) {
        return;
    }

    int opcode = EX_Stage.opcode;

    // If it's not a branch or a jump, my branch execution unit just ignores it.
    if (opcode != OP_BNE && opcode != OP_J) {
        return;
    }

    // Branch calculation happens on the 1st cycle of my 2-cycle Execute stage.
    if (EX_Stage.cycles_remaining == 1) {

        switch (opcode) {

            case OP_BNE:
                // For Branch Not Equal, I check if the two source registers hold different values.

                if (EX_Stage.val_r1 != EX_Stage.val_r2) {
                    // They are different, so the branch is TAKEN.
                    // I calculate the target PC relative to the current PC using the formula:
                    // New PC = Current PC + 1 + IMM
                    EX_Stage.branch_taken  = 1;
                    EX_Stage.branch_target = EX_Stage.instruction_address + 1 + EX_Stage.imm;
                    printf("  [EX] BNE: R1(%d) != R2(%d) -> TAKEN, target = %d\n",
                           EX_Stage.val_r1, EX_Stage.val_r2, EX_Stage.branch_target);
                } else {
                    // They are equal, so we just fall through to the next sequential instruction.
                    EX_Stage.branch_taken  = 0;
                    printf("  [EX] BNE: R1(%d) == R2(%d) -> NOT TAKEN\n",
                           EX_Stage.val_r1, EX_Stage.val_r2);
                }
                break;

            case OP_J:
                // For an unconditional Jump, I just concatenate the upper 4 bits of the PC
                // with the 28-bit address provided in the instruction.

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
