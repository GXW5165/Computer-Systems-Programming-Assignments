#include "cpu/instr.h"

make_instr_func(leave)
{
    print_asm_0("leave", "", 1);
    cpu.esp = cpu.ebp;
    OPERAND bp = {.type = OPR_REG, .addr = REG_EBP, .data_size = data_size};
    bp.val = vaddr_read(cpu.esp, SREG_SS, data_size / 8);
    cpu.esp += data_size / 8;
    operand_write(&bp);
    return 1;
}
