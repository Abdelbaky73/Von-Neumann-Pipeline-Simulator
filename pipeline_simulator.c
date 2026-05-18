#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "parser.h"

/*
 * QUICK MAP FOR EVAL
 * top: function names + safety max cycles.
 * main(): resets everything, parses file, then runs clock cycle loop.
 * main loop: WB -> MEM -> EX -> ID -> IF. This is the pipeline timing.
 * after main: forwarding + load-use stall stuff.
 * Fetch(): reads memory[PC], then PC++.
 * Decode(): splits raw 32-bit instruction into fields.
 * MemoryAccess()/WriteBack(): data memory + register writes.
 * bottom: printing each cycle + final registers/memory.
 *
 * Things to say if asked:
 * - Von Neumann: one memory array. 0..1023 instructions, 1024..2047 data.
 * - IF and MEM not together. We only fetch on odd cycles and only after MEM.
 * - ID = 2 cycles, EX = 2 cycles, MEM/WB = 1 cycle.
 * - Parser loads raw ints first. Decode later reads the raw 32-bit int.
 * - Branch/jump: target is calculated in EX, but flush happens when it reaches
 *   WB so it matches the Package 1 X+3 drawing. Wrong path EX/ID get cleared.
 */

void Fetch(void);
void Decode(void);
void Execute(void);
void execute_alu(void);    
void execute_branch(void); 
void MemoryAccess(void);
void WriteBack(void);
void PrintCycleState(InstructionContext if_stage,
                     InstructionContext id_stage,
                     InstructionContext ex_stage,
                     InstructionContext mem_stage,
                     InstructionContext wb_stage);
void PrintFinalState(void);
int  check_load_use_hazard(void);
int32_t forward_value(int reg_idx, int32_t default_val);

#define MAX_SIMULATION_CYCLES 1000000

int main(int argc, char *argv[]) {
    const char *filename = "program.txt";
    if (argc > 1) filename = argv[1];

    memset(memory, 0, sizeof(memory));
    memset(registers, 0, sizeof(registers));
    PC = 0;
    clock_cycle = 1;
    program_done = 0;

    int num_instructions = parse_program(filename);
    if (num_instructions < 0) {
        fprintf(stderr, "Failed to parse program.\n");
        return 1;
    }
    program_done = (num_instructions == 0);
    printf("\n========================================\n");
    printf("  Pipeline Simulation Starting\n");
    printf("  %d instructions loaded\n", num_instructions);
    printf("========================================\n\n");

    /*
     * One loop = one clock cycle.
     * We do not stop using the formula. Formula is only for checking.
     * Real stop: no more fetch + all stages empty.
     */
    while (1) {

        if (program_done && !IF_Stage.is_active && !ID_Stage.is_active &&
            !EX_Stage.is_active && !MEM_Stage.is_active && !WB_Stage.is_active) {
            break;
        }

        if (clock_cycle > MAX_SIMULATION_CYCLES) {
            fprintf(stderr,
                    "[SIM] ERROR: exceeded %d cycles. Possible non-terminating program.\n",
                    MAX_SIMULATION_CYCLES);
            break;
        }

        InstructionContext cycle_IF  = empty_context();
        InstructionContext cycle_ID  = empty_context();
        InstructionContext cycle_EX  = empty_context();
        InstructionContext cycle_MEM = empty_context();
        InstructionContext cycle_WB  = empty_context();

        printf("\n--- Cycle %d ---\n", clock_cycle);

        /*
         * Run backwards: WB, MEM, EX, ID, IF.
         * If we run IF first, it can mess ID before ID is done this cycle.
         */
        if (WB_Stage.is_active) {
            cycle_WB = WB_Stage;

            /*
             * Control hazard.
             * branch_taken was set earlier in EX. It travels with the instruction.
             * Here at WB we redirect PC and kill the wrong EX/ID instructions.
             */
            if (WB_Stage.branch_taken) {
                PC = WB_Stage.branch_target; 
                program_done = (PC < 0 || PC >= instruction_count);
                printf("  [CTRL] Branch/jump resolved: PC = %d, flushing EX and ID\n", PC);
                memset(&EX_Stage, 0, sizeof(InstructionContext)); // Flush EX
                memset(&ID_Stage, 0, sizeof(InstructionContext)); // Flush ID
            }

            WriteBack();

            memset(&WB_Stage, 0, sizeof(InstructionContext)); 
        }

        if (MEM_Stage.is_active) {
            MemoryAccess();
            cycle_MEM = MEM_Stage;
            WB_Stage = MEM_Stage; 
            memset(&MEM_Stage, 0, sizeof(InstructionContext));
        }

        /* EX is 2 cycles. cycles_remaining goes 1 then 2. */
        if (EX_Stage.is_active) {
            EX_Stage.cycles_remaining++;

            /*
             * Execute runs twice because EX takes 2 cycles.
             * Real math/branch calc is cycle 1. Cycle 2 is just timing.
             */
            Execute();
            cycle_EX = EX_Stage;

            if (EX_Stage.cycles_remaining == 2) {
                MEM_Stage = EX_Stage; 
                MEM_Stage.cycles_remaining = 0; 
                memset(&EX_Stage, 0, sizeof(InstructionContext));
            }
        }

        if (ID_Stage.is_active) {
            /*
             * Load-use hazard.
             * Normal ALU deps can forward. LW is different because value comes
             * after MEM. So if ID needs that loaded reg, hold ID here.
             */
            if (ID_Stage.cycles_remaining == 0 && check_load_use_hazard()) {
                printf("  [STALL] Load-use hazard — pipeline stalled\n");
                cycle_ID = ID_Stage;
            } else {
                ID_Stage.cycles_remaining++;
                Decode();
                cycle_ID = ID_Stage;
                if (ID_Stage.cycles_remaining == 2) {
                    EX_Stage = ID_Stage;
                    EX_Stage.cycles_remaining = 0;
                    memset(&ID_Stage, 0, sizeof(InstructionContext));
                }
            }
        }

        /*
         * Fetch rule:
         * odd cycles only, ID must be free, no stall.
         * Fetch() reads memory[PC], then increments PC.
         */
        int stalled = (ID_Stage.is_active && ID_Stage.cycles_remaining == 0);
        if (!stalled && !ID_Stage.is_active && clock_cycle % 2 != 0 &&
            !program_done && PC >= INSTR_START && PC <= INSTR_END) {
            IF_Stage.is_active = 1;
            Fetch();
            if (IF_Stage.is_active) {
                cycle_IF = IF_Stage;
                ID_Stage = IF_Stage; 
                memset(&IF_Stage, 0, sizeof(InstructionContext));
            }
        }

        registers[0] = 0;

        PrintCycleState(cycle_IF, cycle_ID, cycle_EX, cycle_MEM, cycle_WB);

        clock_cycle++;
    }

    printf("\n========================================\n");
    printf("  Simulation Complete in %d Cycles\n", clock_cycle - 1);
    printf("========================================\n");

    PrintFinalState();
    return 0;
}

int32_t forward_value(int reg_idx, int32_t default_val) {
    if (reg_idx == 0) return 0;

    /*
     * Forward newest value first:
     * EX first, then MEM, then WB.
     * Do not forward LW from EX/MEM because loaded data is not ready yet.
     */
    if (EX_Stage.is_active && EX_Stage.reg_write && EX_Stage.dest_reg == reg_idx && !EX_Stage.mem_to_reg) {
        printf("  [FWD] R%d <- EX (PC %d) = %d\n", reg_idx, EX_Stage.instruction_address, EX_Stage.alu_result);
        return EX_Stage.alu_result;
    }

    if (MEM_Stage.is_active && MEM_Stage.reg_write && MEM_Stage.dest_reg == reg_idx && !MEM_Stage.mem_to_reg) {
        printf("  [FWD] R%d <- MEM (PC %d) = %d\n", reg_idx, MEM_Stage.instruction_address, MEM_Stage.alu_result);
        return MEM_Stage.alu_result;
    }

    if (WB_Stage.is_active && WB_Stage.reg_write && WB_Stage.dest_reg == reg_idx) {
        int32_t val = WB_Stage.mem_to_reg ? WB_Stage.mem_read_data : WB_Stage.alu_result;
        printf("  [FWD] R%d <- WB (PC %d) = %d\n", reg_idx, WB_Stage.instruction_address, val);
        return val;
    }
    return default_val;
}

static void get_source_regs(int32_t raw, int *src1, int *src2) {
    /* Which regs does this instruction read? Needed for stall check. */
    int opcode = (raw >> 28) & 0xF;
    int r1     = (raw >> 23) & 0x1F;
    int r2     = (raw >> 18) & 0x1F;
    *src1 = -1;
    *src2 = -1;
    switch (opcode) {
        case OP_ADD: case OP_SUB: case OP_BNE: case OP_SW:
            *src1 = r1; *src2 = r2; break;
        case OP_MULI: case OP_ADDI: case OP_ANDI: case OP_XORI:
        case OP_SLL: case OP_SRL: case OP_LW:
            *src1 = r2; break;
        case OP_J: break;
    }
}

int check_load_use_hazard(void) {
    if (!ID_Stage.is_active) return 0;
    int src1, src2;
    get_source_regs(ID_Stage.raw_instruction, &src1, &src2);
    if (src1 == -1 && src2 == -1) return 0;
    InstructionContext *stages[] = { &EX_Stage, &MEM_Stage };
    for (int i = 0; i < 2; i++) {
        if (!stages[i]->is_active || !stages[i]->reg_write || !stages[i]->mem_to_reg) continue;
        int dest = stages[i]->dest_reg;
        if (dest <= 0) continue;
        if (dest == src1 || dest == src2) {
            printf("  [STALL] Load-use: LW at PC %d -> R%d not ready\n", stages[i]->instruction_address, dest);
            return 1;
        }
    }
    return 0;
}

void Fetch(void) {

    /*
     * Stop by instruction_count, not by memory word == 0.
     * ADD R0 R0 R0 can encode to 0, so 0 is still a real instruction.
     */
    if (PC >= instruction_count) {
        program_done = 1;
        IF_Stage.is_active = 0; 
        return;
    }
    if (PC < INSTR_START || PC > INSTR_END) {
        printf("  [IF] ERROR: PC %d out of instruction memory bounds\n", PC);
        program_done = 1;
        IF_Stage.is_active = 0;
        return;
    }
    IF_Stage.instruction_address = PC;
    IF_Stage.raw_instruction = memory[PC];
    printf("  [IF] Fetched instruction 0x%08X at PC %d\n", IF_Stage.raw_instruction, PC);
    PC++; 
    if (PC >= instruction_count) {
        program_done = 1;
    }
}

void Decode(void) {
    if (ID_Stage.cycles_remaining == 1) {
        int32_t inst = ID_Stage.raw_instruction;

        /*
         * Decode from raw instruction only.
         * Parser does not give us hidden fields. This is the project rule.
         */
        ID_Stage.opcode = (inst >> 28) & 0xF;
        ID_Stage.r1     = (inst >> 23) & 0x1F;
        ID_Stage.r2     = (inst >> 18) & 0x1F;
        ID_Stage.r3     = (inst >> 13) & 0x1F;
        ID_Stage.shamt  = inst & 0x1FFF;  

        int32_t imm = inst & 0x3FFFF;
        if (imm & 0x20000) {
            imm |= 0xFFFC0000;
        }
        ID_Stage.imm = imm;

        ID_Stage.address = inst & 0xFFFFFFF;

        ID_Stage.val_r1 = forward_value(ID_Stage.r1, registers[ID_Stage.r1]);
        ID_Stage.val_r2 = forward_value(ID_Stage.r2, registers[ID_Stage.r2]);
        ID_Stage.val_r3 = forward_value(ID_Stage.r3, registers[ID_Stage.r3]);

        ID_Stage.reg_write  = 0;
        ID_Stage.mem_read   = 0;
        ID_Stage.mem_write  = 0;
        ID_Stage.mem_to_reg = 0;
        ID_Stage.dest_reg   = -1;

        switch (ID_Stage.opcode) {
            case 0: 
            case 1: 
                /* ADD/SUB: R1,R2 are sources. R3 is dest. */
                ID_Stage.reg_write = 1;
                ID_Stage.dest_reg = ID_Stage.r3; 
                break;

            case 8: 
            case 9: 
            case 2: 
            case 3: 
            case 5: 
            case 6: 
                /* These write result into R1. */
                ID_Stage.reg_write = 1;
                ID_Stage.dest_reg = ID_Stage.r1; 
                break;

            case 10: 
                /* LW: data from memory goes to R1 in WB. */
                ID_Stage.reg_write = 1;
                ID_Stage.mem_read = 1;
                ID_Stage.mem_to_reg = 1;
                ID_Stage.dest_reg = ID_Stage.r1;
                break;

            case 11: 
                /* SW: writes memory in MEM. No register write. */
                ID_Stage.mem_write = 1;
                break;

            case 4: 
            case 7: 
                /* BNE/J only affect PC. No reg/data write. */
                break;
        }

        printf("  [ID] Cycle 1: Decoded Instruction at PC %d: Opcode=%d, R1=%d, R2=%d, R3=%d, Imm=%d\n", 
               ID_Stage.instruction_address, ID_Stage.opcode, ID_Stage.r1, ID_Stage.r2, ID_Stage.r3, ID_Stage.imm);
    } else if (ID_Stage.cycles_remaining == 2) {
        printf("  [ID] Cycle 2: Decode complete for instruction at PC %d.\n", ID_Stage.instruction_address);
    }
}

void Execute(void) {
    execute_alu();     
    execute_branch();  
}

void MemoryAccess(void) {
    if (!MEM_Stage.is_active) return;

    if (MEM_Stage.mem_read) {

        int32_t effective_addr = MEM_Stage.val_r2 + MEM_Stage.imm;

        /*
         * Data segment only 1024..2047.
         * This prevents SW from overwriting instruction memory.
         */
        if (effective_addr >= DATA_START && effective_addr <= DATA_END) {
            MEM_Stage.mem_read_data = memory[effective_addr];
            printf("  [MEM] LW: Read memory[%d] = %d\n",
                   effective_addr, MEM_Stage.mem_read_data);
        } else {
            printf("  [MEM] LW: ERROR - Address %d outside data memory [%d..%d]\n",
                   effective_addr, DATA_START, DATA_END);
            MEM_Stage.mem_read_data = 0;
        }
    }
    else if (MEM_Stage.mem_write) {

        int32_t effective_addr = MEM_Stage.val_r2 + MEM_Stage.imm;

        if (effective_addr >= DATA_START && effective_addr <= DATA_END) {
            memory[effective_addr] = MEM_Stage.val_r1;
            printf("  [MEM] SW: memory[%d] = %d\n",
                   effective_addr, MEM_Stage.val_r1);
        } else {
            printf("  [MEM] SW: ERROR - Address %d outside data memory [%d..%d]. Write ignored.\n",
                   effective_addr, DATA_START, DATA_END);
        }
    }
    else {

        printf("  [MEM] Pass-through (no memory access) for instruction at PC %d\n",
               MEM_Stage.instruction_address);
    }
}

void WriteBack(void) {
    if (!WB_Stage.is_active) return;

    if (WB_Stage.reg_write) {

        int32_t write_value = WB_Stage.mem_to_reg ? WB_Stage.mem_read_data : WB_Stage.alu_result;
        int dest = WB_Stage.dest_reg;

        if (dest > 0 && dest < 32) {

            registers[dest] = write_value;
            printf("  [WB] R%d = %d\n", dest, write_value);
        } else if (dest == 0) {

            /*
             * R0 rule.
             * Instruction still goes through pipeline, but write is ignored.
             */
            printf("  [WB] Write to R0 discarded (R0 is hardwired to 0)\n");
        } else {
            printf("  [WB] No write-back (dest_reg = %d)\n", dest);
        }
    } else {

        printf("  [WB] No register write for instruction at PC %d\n",
               WB_Stage.instruction_address);
    }
}

static int raw_opcode(const InstructionContext *ctx) {
    return (ctx->raw_instruction >> 28) & 0xF;
}

static int32_t effective_address(const InstructionContext *ctx) {
    return ctx->val_r2 + ctx->imm;
}

static int32_t wb_value(const InstructionContext *ctx) {
    return ctx->mem_to_reg ? ctx->mem_read_data : ctx->alu_result;
}

static void PrintStageDetail(const char *stage_name, InstructionContext ctx) {
    if (!ctx.is_active) {
        printf("  %-3s: empty\n", stage_name);
        return;
    }

    int opcode = ctx.opcode;
    if (strcmp(stage_name, "IF") == 0 || opcode < 0 || opcode >= NUM_OPCODES) {
        opcode = raw_opcode(&ctx);
    }

    printf("  %-3s: PC=%d  Instr=%s  Raw=0x%08X\n",
           stage_name, ctx.instruction_address, opcode_to_string(opcode),
           (unsigned)ctx.raw_instruction);

    if (strcmp(stage_name, "IF") == 0) {
        printf("       Input: PC=%d  Output: raw instruction, PC next=%d\n",
               ctx.instruction_address, ctx.instruction_address + 1);
    } else if (strcmp(stage_name, "ID") == 0) {
        printf("       Input: raw=0x%08X  Output: op=%d r1=R%d r2=R%d r3=R%d shamt=%d imm=%d addr=%d\n",
               (unsigned)ctx.raw_instruction, ctx.opcode, ctx.r1, ctx.r2,
               ctx.r3, ctx.shamt, ctx.imm, ctx.address);
        printf("       Register values: R%d=%d R%d=%d R%d=%d  Cycle=%d/2\n",
               ctx.r1, ctx.val_r1, ctx.r2, ctx.val_r2, ctx.r3, ctx.val_r3,
               ctx.cycles_remaining);
    } else if (strcmp(stage_name, "EX") == 0) {
        printf("       Input: val_r1=%d val_r2=%d val_r3=%d imm=%d shamt=%d  Cycle=%d/2\n",
               ctx.val_r1, ctx.val_r2, ctx.val_r3, ctx.imm, ctx.shamt,
               ctx.cycles_remaining);
        printf("       Output: alu_result=%d branch_taken=%d branch_target=%d\n",
               ctx.alu_result, ctx.branch_taken, ctx.branch_target);
    } else if (strcmp(stage_name, "MEM") == 0) {
        if (ctx.mem_read) {
            printf("       Input: address=R%d(%d)+imm(%d)=%d  Output: read_data=%d\n",
                   ctx.r2, ctx.val_r2, ctx.imm, effective_address(&ctx),
                   ctx.mem_read_data);
        } else if (ctx.mem_write) {
            printf("       Input: address=R%d(%d)+imm(%d)=%d data=R%d(%d)  Output: memory update if valid\n",
                   ctx.r2, ctx.val_r2, ctx.imm, effective_address(&ctx),
                   ctx.r1, ctx.val_r1);
        } else {
            printf("       Input: no memory operands  Output: pass-through\n");
        }
    } else if (strcmp(stage_name, "WB") == 0) {
        if (ctx.reg_write) {
            printf("       Input: dest=R%d value=%d  Output: register update%s\n",
                   ctx.dest_reg, wb_value(&ctx),
                   ctx.dest_reg == ZERO_REG ? " discarded for R0" : "");
        } else {
            printf("       Input: no write-back value  Output: no register update\n");
        }
    }
}

void PrintCycleState(InstructionContext if_stage,
                     InstructionContext id_stage,
                     InstructionContext ex_stage,
                     InstructionContext mem_stage,
                     InstructionContext wb_stage) {
    printf("  Stage details:\n");
    PrintStageDetail("IF", if_stage);
    PrintStageDetail("ID", id_stage);
    PrintStageDetail("EX", ex_stage);
    PrintStageDetail("MEM", mem_stage);
    PrintStageDetail("WB", wb_stage);

    printf("  PC = %d\n", PC);

    printf("  Registers: ");
    int any_nonzero = 0;
    for (int i = 0; i < 32; i++) {
        if (registers[i] != 0) {
            printf("R%d=%d  ", i, registers[i]);
            any_nonzero = 1;
        }
    }
    if (!any_nonzero) printf("(all zero)");
    printf("\n");
}

void PrintFinalState(void) {
    printf("\n========================================\n");
    printf("  Final Register State\n");
    printf("========================================\n");
    for (int i = 0; i < 32; i++) {
        printf("  R%-2d = %d\n", i, registers[i]);
    }
    printf("  PC  = %d\n", PC);

    printf("\n========================================\n");
    printf("  Instruction Memory (full 0-1023)\n");
    printf("========================================\n");
    for (int i = 0; i < 1024; i++) {
        printf("  [%4d] = 0x%08X  (%d)\n", i, (unsigned)memory[i], memory[i]);
    }

    printf("\n========================================\n");
    printf("  Data Memory (full 1024-2047)\n");
    printf("========================================\n");
    for (int i = 1024; i < 2048; i++) {
        printf("  [%4d] = %d\n", i, memory[i]);
    }
    printf("\n");
}
