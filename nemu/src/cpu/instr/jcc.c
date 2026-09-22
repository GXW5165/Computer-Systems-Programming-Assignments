#include "cpu/instr.h"

#define make_jcc(suffix, cc) \
    make_instr_func(concat4(j, cc, _, suffix)) \
    { \
        int len = 1; \
        concat(decode_data_size_, suffix) \
        decode_operand_i \
        print_asm_1("j", #cc, len, &opr_src); \
        if (concat(condition_, cc)) { \
            operand_read(&opr_src); \
            cpu.eip = eip + len + sign_ext(opr_src.val, opr_src.data_size); \
            if (opr_src.data_size == 16) cpu.eip &= 0xffff; \
            return 0; \
        } \
        return len; \
    }

#define jcc_helper(suffix) \
	make_jcc(suffix, e) \
	make_jcc(suffix, a) \
	make_jcc(suffix, b) \
	make_jcc(suffix, g) \
	make_jcc(suffix, l) \
	make_jcc(suffix, o) \
	make_jcc(suffix, p) \
	make_jcc(suffix, s) \
	make_jcc(suffix, ae) \
	make_jcc(suffix, ge) \
	make_jcc(suffix, le) \
	make_jcc(suffix, na) \
	make_jcc(suffix, ne) \
	make_jcc(suffix, no) \
	make_jcc(suffix, np) \
	make_jcc(suffix, ns) \

jcc_helper(near)
jcc_helper(short_)
make_jcc(short_, ecxz)
