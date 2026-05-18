#include "parser.h"
#include <ctype.h>

#ifdef _WIN32
#define strcasecmp _stricmp
#endif

/*
 * QUICK MAP FOR EVAL - parser.c
 * mnemonic table: string instruction name -> opcode number.
 * reg(): turns "R5" into 5.
 * encode(): packs fields into one raw 32-bit instruction.
 * parse_program(): reads assembly file and writes raw instructions to memory.
 *
 * Important project rule:
 * Parser only stores the raw encoded instruction in memory.
 * It does not pass decoded fields to pipeline. Decode stage does that later.
 */

// This lookup table helps me easily map string mnemonics (like "ADD") 
// from the assembly file to my internal integer opcodes.
static const struct { const char *name; int opcode; } MNEMONICS[] = {
    {"ADD", OP_ADD}, {"SUB", OP_SUB}, {"MULI", OP_MULI}, {"ADDI", OP_ADDI},
    {"BNE", OP_BNE}, {"ANDI", OP_ANDI}, {"XORI", OP_XORI}, {"J", OP_J},
    {"SLL", OP_SLL}, {"SRL", OP_SRL}, {"LW", OP_LW}, {"SW", OP_SW},
    {NULL, -1}
};

// Register text to number. "R1" and "1" both become 1.
static int reg(const char *s) {
    return (s[0] == 'R' || s[0] == 'r') ? atoi(s + 1) : atoi(s);
}

static int opcode_of(const char *m) {
    for (int i = 0; MNEMONICS[i].name; i++)
        if (strcasecmp(m, MNEMONICS[i].name) == 0) return MNEMONICS[i].opcode;
    return -1;
}

// Pack parsed fields into one 32-bit instruction word.
static int32_t encode(int op, int r1, int r2, int r3, int shamt, int32_t imm, int32_t addr) {
    int fmt = get_format(op);
    
    // Opcode always goes in top 4 bits [31:28].
    int32_t w = (op & 0xF) << 28;
    
    if (fmt == FORMAT_R) {
        // R: opcode | r1 | r2 | r3 | shamt.
        w |= (r1 & 0x1F) << 23 | (r2 & 0x1F) << 18 | (r3 & 0x1F) << 13 | (shamt & 0x1FFF);
    } else if (fmt == FORMAT_I) {
        // I: opcode | r1 | r2 | immediate.
        w |= (r1 & 0x1F) << 23 | (r2 & 0x1F) << 18 | (imm & 0x3FFFF);
    } else { 
        // J: opcode | address.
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

// Main parser. Reads assembly and fills instruction memory.
int parse_program(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) { fprintf(stderr, "[PARSER] Cannot open '%s'\n", filename); return -1; }

    char line[512];
    int addr = 0; // instruction memory starts at 0

    // Read line by line until instruction memory is full.
    while (fgets(line, sizeof(line), fp) && addr <= INSTR_END) {
        char *t = trim(line);
        // Skip blank lines and comments.
        if (!*t || *t == '#' || *t == ';') continue;  

        char mn[16]={0}, a1[32]={0}, a2[32]={0}, a3[32]={0};
        if (sscanf(t, "%15s %31s %31s %31s", mn, a1, a2, a3) < 1) continue;

        int op = opcode_of(mn);
        if (op < 0) { fprintf(stderr, "[PARSER] Unknown: '%s' at %d\n", mn, addr); continue; }

        int32_t encoded;
        int fmt = get_format(op);
        
        // Put operands in the right fields depending on format.
        if (fmt == FORMAT_R) {
            // For shifts, third arg is shamt. r3 field stays 0.
            int is_shift = (op == OP_SLL || op == OP_SRL);
            encoded = encode(op, reg(a1), reg(a2),
                             is_shift ? 0 : reg(a3),
                             is_shift ? atoi(a3) : 0, 0, 0);
        } else if (fmt == FORMAT_I) {
            encoded = encode(op, reg(a1), reg(a2), 0, 0, atoi(a3), 0);
        } else {
            // J uses only address.
            encoded = encode(op, 0, 0, 0, 0, 0, atoi(a1));
        }

        // Store only raw 32-bit word. No extra decoded info.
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
