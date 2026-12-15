.DEFAULT_GOAL := all
.PHONY: all nemu testcase kernel game run run-kernel debug clean test test_pa-1 \
 test_pa-2-1 test_pa-2-2 test_pa-2-3 test_pa-3-1 test_pa-3-2 test_pa-3-3 \
 test_pa-4-1 test_pa-4-2 test_pa-4-3 test_batch-2-2-mute test_batch-3-3-mute

# Local builds only: no platform submission or automatic Git commits.
all: nemu testcase kernel

nemu testcase kernel game:
	$(MAKE) -C $@

run: all
	./nemu/nemu --testcase mov

run-kernel: all
	./nemu/nemu --kernel --testcase add

debug: all
	gdb -ex=run --args ./nemu/nemu --testcase add

clean:
	$(MAKE) -C nemu clean
	$(MAKE) -C testcase clean
	$(MAKE) -C kernel clean
	$(MAKE) -C game clean

ALU_TESTS := add adc sub sbb and or xor shl shr sal sar mul div imul idiv
FPU_TESTS := add sub mul div

# Non-interactive regression suite. Individual PA targets remain available.
.PHONY: check check-monitor typing credits pal
test: check
check: test_pa-1 test_pa-2-1 check-kernel check-monitor

.PHONY: check-kernel
check-kernel: all
	python3 scripts/check.py --kernel $(KERNEL_TESTS) hello-inline

check-monitor: all
	python3 scripts/check.py --monitor

typing credits pal: all
	$(MAKE) -C game GAME=$(if $(filter pal,$@),nemu-pal,$@)
	./nemu/nemu --test-game --kernel --autorun

test_pa-1: nemu
	./nemu/nemu --test-reg
	@set -e; for op in $(ALU_TESTS); do ./nemu/nemu --test-alu $$op; done
	@set -e; for op in $(FPU_TESTS); do ./nemu/nemu --test-fpu $$op; done

PA2_TESTS := mov mov-cmp movsx mov-c mov-jcc sum add \
 matrix-mul-small fib wanshu prime pascal matrix-mul if-else \
 max min3 leap-year select-sort bubble-sort quick-sort gotbaha \
 shuixianhua struct fact bit mul-longlong sub-longlong add-longlong \
 string hello-str test-float

KERNEL_TESTS := mov mov-cmp mov-c mov-jcc add add-longlong if-else \
 fib bubble-sort quick-sort select-sort max min3 pascal \
 bit movsx sub-longlong fact gotbaha leap-year matrix-mul-small \
 matrix-mul mul-longlong prime shuixianhua sum wanshu struct \
 string hello-str test-float

PAGING_TESTS := mov-c mov-jcc add add-longlong if-else fib bubble-sort \
 quick-sort select-sort max min3 pascal bit movsx \
 sub-longlong fact gotbaha leap-year matrix-mul-small matrix-mul mul-longlong \
 prime shuixianhua sum wanshu struct string hello-str \
 test-float

test_pa-2-1: all
	python3 scripts/check.py $(PA2_TESTS)

test_pa-2-2 test_pa-3-1 test_pa-3-2: test_batch-2-2-mute

test_pa-2-3: all
	@echo "Test expressions interactively in the NEMU monitor."
	./nemu/nemu --testcase add --kernel

test_pa-3-3: test_batch-3-3-mute

test_pa-4-1: test_batch-3-3-mute
	python3 scripts/check.py --kernel hello-inline

test_pa-4-2: test_pa-4-1
	./nemu/nemu --autorun --testcase echo --kernel

test_pa-4-3: all game
	./nemu/nemu --test-game --kernel --autorun

test_batch-2-2-mute: all
	python3 scripts/check.py --kernel $(KERNEL_TESTS)

test_batch-3-3-mute: all
	python3 scripts/check.py --kernel $(PAGING_TESTS)
