#ifndef __INSTR_PUSH_H__
#define __INSTR_PUSH_H__

void stack_push(uint32_t value, size_t width);

make_instr_func(push_r_v);
make_instr_func(push_rm_v);
make_instr_func(push_i_v);
make_instr_func(push_i_b);
make_instr_func(pusha);

#endif
