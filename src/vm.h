#ifndef IMPULSE_VM_H
#define IMPULSE_VM_H

#include <stdint.h>

enum { VM_REGS = 16, VM_BUDGET = 256 };
enum Opcode { HALT, SET, COPY, ADD, MOD, JEQ, JEQR, JLTR, JLT, JMP };
typedef struct { uint8_t op, a, b, target; int32_t value; } Instruction;
typedef struct { int32_t reg[VM_REGS]; } Machine;

int vm_run(Machine *vm, const Instruction *code, uint32_t count);

#endif
