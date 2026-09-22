#include "cpu/instr.h"

make_instr_func(lea_m2r_v)
{
    OPERAND src, dest;
    src.data_size = dest.data_size = data_size;
    int len = 1 + modrm_r_rm(eip + 1, &dest, &src);
    assert(src.type == OPR_MEM);
    print_asm_2("lea", "", len, &src, &dest);
    dest.val = src.addr; /* LEA computes an address without reading memory. */
    operand_write(&dest);
    return len;
}
