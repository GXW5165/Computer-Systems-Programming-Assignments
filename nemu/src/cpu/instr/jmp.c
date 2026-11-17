#include "cpu/instr.h"

make_instr_func(ljmp)
{
#ifdef IA32_SEG
    OPERAND offset = {.type = OPR_IMM, .sreg = SREG_CS,
                      .data_size = data_size, .addr = eip + 1};
    OPERAND selector = {.type = OPR_IMM, .sreg = SREG_CS,
                        .data_size = 16, .addr = eip + 1 + data_size / 8};
    // Fetch both operands using the old CS before changing its cache.
    operand_read(&offset);
    operand_read(&selector);
    print_asm_2("ljmp", "", 1 + data_size / 8 + 2, &selector, &offset);
    cpu.cs.val = selector.val;
    load_sreg(SREG_CS);
    cpu.eip = offset.val;
    return 0; // EIP already points at the target.
#else
    return inv(eip, opcode);
#endif
}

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
