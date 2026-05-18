/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#include "parser.h"
#include <ctype.h>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

// This lookup table helps me easily map string mnemonics (like "ADD") 
// from the assembly file to my internal integer opcodes.
static const struct { const char *name; int opcode; } MNEMONICS[] = {
    {"ADD", OP_ADD}, {"SUB", OP_SUB}, {"MULI", OP_MULI}, {"ADDI", OP_ADDI},
    {"BNE", OP_BNE}, {"ANDI", OP_ANDI}, {"XORI", OP_XORI}, {"J", OP_J},
    {"SLL", OP_SLL}, {"SRL", OP_SRL}, {"LW", OP_LW}, {"SW", OP_SW},
    {NULL, -1}
};

// I use this helper to parse register strings (e.g., "R1" or just "1") into integer indices.
static int reg(const char *s) {
    return (s[0] == 'R' || s[0] == 'r') ? atoi(s + 1) : atoi(s);
}

static int opcode_of(const char *m) {
    for (int i = 0; MNEMONICS[i].name; i++)
        if (strcasecmp(m, MNEMONICS[i].name) == 0) return MNEMONICS[i].opcode;
    return -1;
}

// This function takes all the parsed components and packs them into a single 32-bit integer.
// It acts as my assembler, translating human-readable instructions into raw machine code.
static int32_t encode(int op, int r1, int r2, int r3, int shamt, int32_t imm, int32_t addr) {
    int fmt = get_format(op);
    
    // I always place the 4-bit opcode in the highest bits [31:28].
    int32_t w = (op & 0xF) << 28;
    
    if (fmt == FORMAT_R) {
        // R-Type format: Opcode(4) | R1(5) | R2(5) | R3(5) | Shamt(13)
        w |= (r1 & 0x1F) << 23 | (r2 & 0x1F) << 18 | (r3 & 0x1F) << 13 | (shamt & 0x1FFF);
    } else if (fmt == FORMAT_I) {
        // I-Type format: Opcode(4) | R1(5) | R2(5) | Immediate(18)
        w |= (r1 & 0x1F) << 23 | (r2 & 0x1F) << 18 | (imm & 0x3FFFF);
    } else { 
        // J-Type format: Opcode(4) | Address(28)
        w |= (addr & 0x0FFFFFFF);
    }
    return w;
}

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    if (len == 0) return s;
    char *end = s + len - 1;
    while (end > s && isspace((unsigned char)*end)) *end-- = '\0';
    return s;
}

// This is my main parser function. It opens the assembly file and loads it into memory.
int parse_program(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) { fprintf(stderr, "[PARSER] Cannot open '%s'\n", filename); return -1; }

    char line[512];
    int addr = 0; // Starts writing at instruction memory address 0.

    // I read the file line by line, up to the instruction memory limit (1023).
    while (fgets(line, sizeof(line), fp) && addr <= INSTR_END) {
        char *t = trim(line);
        // I skip empty lines and comments that start with '#' or ';'.
        if (!*t || *t == '#' || *t == ';') continue;  

        char mn[16]={0}, a1[32]={0}, a2[32]={0}, a3[32]={0};
        if (sscanf(t, "%15s %31s %31s %31s", mn, a1, a2, a3) < 1) continue;

        int op = opcode_of(mn);
        if (op < 0) { fprintf(stderr, "[PARSER] Unknown: '%s' at %d\n", mn, addr); continue; }

        int32_t encoded;
        int fmt = get_format(op);
        
        // Based on the format, I route the parsed arguments to the correct fields in encode().
        if (fmt == FORMAT_R) {
            // For shifts (SLL/SRL), a3 is actually the shamt, and r3 is 0.
            int is_shift = (op == OP_SLL || op == OP_SRL);
            encoded = encode(op, reg(a1), reg(a2),
                             is_shift ? 0 : reg(a3),
                             is_shift ? atoi(a3) : 0, 0, 0);
        } else if (fmt == FORMAT_I) {
            encoded = encode(op, reg(a1), reg(a2), 0, 0, atoi(a3), 0);
        } else {
            // J-Type uses only the first argument as an address.
            encoded = encode(op, 0, 0, 0, 0, 0, atoi(a1));
        }

        // I store the assembled 32-bit machine code directly into my simulated memory.
        memory[addr] = encoded;
        printf("[PARSER] Addr %3d: %-6s %-4s %-4s %-4s  =>  0x%08X\n",
               addr, mn, a1, a2, a3, (unsigned)encoded);
        addr++;
    }

    fclose(fp);
    instruction_count = addr;
    printf("[PARSER] Loaded %d instructions.\n\n", instruction_count);
    return instruction_count;
}
