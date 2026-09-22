#include "cpu/instr.h"

static void call_target(uint32_t target, uint32_t next)
{
    cpu.esp -= data_size / 8;
    vaddr_write(cpu.esp, SREG_SS, data_size / 8, next);
    cpu.eip = data_size == 16 ? target & 0xffff : target;
}

make_instr_func(call_near)
{
    OPERAND rel = {.type = OPR_IMM, .sreg = SREG_CS,
                   .data_size = data_size, .addr = eip + 1};
    operand_read(&rel);
    int len = 1 + data_size / 8;
    print_asm_1("call", "", len, &rel);
    uint32_t next = eip + len;
    call_target(next + sign_ext(rel.val, data_size), next);
    return 0; /* EIP already contains the final target, including prefixes. */
}

make_instr_func(call_rm_v)
{
    OPERAND dest;
    dest.data_size = data_size;
    int len = 1 + modrm_rm(eip + 1, &dest);
    operand_read(&dest);
    print_asm_1("call", "", len, &dest);
    /* Fetch the target before pushing: the operand may use ESP. */
    call_target(dest.val, eip + len);
    return 0;
}
