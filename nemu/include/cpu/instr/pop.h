#ifndef __INSTR_POP_H__
#define __INSTR_POP_H__

uint32_t stack_pop(size_t width);

make_instr_func(pop_r_v);
make_instr_func(pop_rm_v);
make_instr_func(popa);

#endif
