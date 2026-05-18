#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * QUICK MAP FOR EVAL - globals.h
 * constants: memory ranges, registers, opcode numbers, bit sizes.
 * InstructionContext: the "packet" carried between pipeline stages.
 * extern variables: real CPU state lives in globals.c.
 *
 * Memory:
 * memory[0..1023] = instructions.
 * memory[1024..2047] = data.
 *
 * R0:
 * register 0 is hardwired to zero. Writes are ignored later in WB.
 */

#define MEM_SIZE          2048
#define INSTR_START       0
#define INSTR_END         1023
#define DATA_START        1024
#define DATA_END          2047

#define NUM_REGISTERS     32
#define ZERO_REG          0       

#define OP_ADD   0
#define OP_SUB   1
#define OP_MULI  2
#define OP_ADDI  3
#define OP_BNE   4
#define OP_ANDI  5
#define OP_XORI  6
#define OP_J     7
#define OP_SLL   8
#define OP_SRL   9
#define OP_LW   10
#define OP_SW   11
#define NUM_OPCODES 12

#define OPCODE_BITS   4
#define R1_BITS       5
#define R2_BITS       5
#define R3_BITS       5
#define SHAMT_BITS   13
#define IMM_BITS     18
#define ADDR_BITS    28

typedef struct {
    int is_active;               
    int cycles_remaining;        

    int32_t instruction_address; 
    int32_t raw_instruction;     

    int opcode;
    int r1;                      
    int r2;                      
    int r3;                      
    int shamt;                   
    int32_t imm;                 
    int32_t address;             

    int32_t val_r1;              
    int32_t val_r2;              
    int32_t val_r3;              

    int dest_reg;                

    int32_t alu_result;
    int branch_taken;            
    int32_t branch_target;       

    int32_t mem_read_data;       

    int reg_write;               
    int mem_read;                
    int mem_write;               
    int mem_to_reg;              

} InstructionContext;

extern int32_t memory[MEM_SIZE];
extern int32_t registers[NUM_REGISTERS];
extern int32_t PC;
extern int clock_cycle;
extern int instruction_count;    
extern int program_done;         

extern InstructionContext IF_Stage;
extern InstructionContext ID_Stage;
extern InstructionContext EX_Stage;
extern InstructionContext MEM_Stage;
extern InstructionContext WB_Stage;

const char *opcode_to_string(int opcode);
InstructionContext empty_context(void);
int get_format(int opcode);   

#define FORMAT_R  0
#define FORMAT_I  1
#define FORMAT_J  2

#endif 
