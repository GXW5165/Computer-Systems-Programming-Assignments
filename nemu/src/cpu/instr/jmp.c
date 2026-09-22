#include "cpu/instr.h"

static int jump_relative(uint32_t eip, uint32_t width)
{
    OPERAND rel = {.type = OPR_IMM, .sreg = SREG_CS,
                   .data_size = width, .addr = eip + 1};
    operand_read(&rel);
    int len = 1 + width / 8;
    print_asm_1("jmp", "", len, &rel);
    cpu.eip = eip + len + sign_ext(rel.val, width);
    if (width == 16) cpu.eip &= 0xffff;
    return 0;
}

make_instr_func(jmp_near)
{
    return jump_relative(eip, data_size);
}

make_instr_func(jmp_short)
{
    return jump_relative(eip, 8);
}

make_instr_func(jmp_rm_v)
{
    OPERAND dest;
    dest.data_size = data_size;
    int len = 1 + modrm_rm(eip + 1, &dest);
    operand_read(&dest);
    print_asm_1("jmp", "", len, &dest);
    cpu.eip = dest.val;
    return 0;
}
