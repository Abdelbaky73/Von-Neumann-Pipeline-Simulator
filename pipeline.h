/*
 * ============================================================================
 * Project: Pipeline Simulator (Package 1)
 * Author: Omar Abdelbaky
 * ============================================================================
 */
#ifndef PIPELINE_H
#define PIPELINE_H

#include "globals.h"

void Fetch(void);
void Decode(void);
void Execute(void);
void MemoryAccess(void);
void WriteBack(void);
void PrintFinalState(void);
int parse_program(const char *filename);

#endif 
