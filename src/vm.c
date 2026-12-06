#include "vm.h"

int vm_run(Machine *vm, const Instruction *code, uint32_t count)
{
    uint32_t pc = 0;
    for (unsigned step = 0; step < VM_BUDGET; ++step) {
        if (pc >= count) return 0;
        Instruction ins = code[pc++];
        if (ins.a >= VM_REGS || ins.b >= VM_REGS) return 0;
        int32_t *a = &vm->reg[ins.a];
        switch (ins.op) {
        case HALT: return 1;
        case SET: *a = ins.value; break;
        case COPY: *a = vm->reg[ins.b]; break;
        case ADD: {
            int64_t result = (int64_t)*a + ins.value;
            if (result < INT32_MIN || result > INT32_MAX) return 0;
            *a = (int32_t)result;
            break;
        }
        case MOD:
            if (ins.value <= 0) return 0;
            *a %= ins.value;
            break;
        case JEQ: if (*a == ins.value) pc = ins.target; break;
        case JEQR: if (*a == vm->reg[ins.b]) pc = ins.target; break;
        case JLTR: if (*a < vm->reg[ins.b]) pc = ins.target; break;
        case JLT: if (*a < ins.value) pc = ins.target; break;
        case JMP: pc = ins.target; break;
        default: return 0;
        }
    }
    return 0;
}
