#ifndef PIPELINE_H
#define PIPELINE_H

/*
 * Compatibility header for the Package 1 simulator.
 *
 * globals.h is the single source of truth for opcodes, memory/register
 * sizes, InstructionContext, and global hardware state. Keep this wrapper
 * so older files that include "pipeline.h" still see the same definitions
 * without maintaining a second, stale copy of the pipeline structs.
 */

#include "globals.h"

void Fetch(void);
void Decode(void);
void Execute(void);
void MemoryAccess(void);
void WriteBack(void);
void PrintFinalState(void);
int parse_program(const char *filename);

#endif /* PIPELINE_H */
