#include "cpu/instr.h"

static void return_near(uint32_t release)
{
    cpu.eip = vaddr_read(cpu.esp, SREG_SS, data_size / 8);
    cpu.esp += data_size / 8 + release;
}

make_instr_func(ret_near)
{
    print_asm_0("ret", "", 1);
    return_near(0);
    return 0;
}

make_instr_func(ret_near_imm16)
{
    OPERAND imm = {.type = OPR_IMM, .sreg = SREG_CS,
                   .data_size = 16, .addr = eip + 1};
    operand_read(&imm);
    print_asm_1("ret", "", 3, &imm);
    return_near(imm.val);
    return 0;
}
