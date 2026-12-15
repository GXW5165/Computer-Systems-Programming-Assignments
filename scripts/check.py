"""Run the actual emulator, checking both process status and guest output."""
import argparse
import os
import re
import subprocess

ENV = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")


def run(name, *, kernel=False, commands=None):
    args = ["./nemu/nemu", "--testcase", name]
    if kernel:
        args.append("--kernel")
    if commands is None:
        args.append("--autorun")
    result = subprocess.run(args, input=commands, text=True, env=ENV,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=90)
    output = re.sub(r"\x1b\[[0-9;]*m", "", result.stdout)
    expected_bad = name == "test-float"
    trap = "BAD" if expected_bad else "GOOD"
    checks = [f"HIT {trap} TRAP"]
    if expected_bad:
        # A failure in any earlier operation is a regression, not the expected subtraction.
        address = re.search(r"BAD TRAP at eip = (0x[0-9a-f]+)", output)
        elf = "testcase/bin/test-float" + ("" if kernel else ".flat")
        if not address:
            raise SystemExit(output)
        source = subprocess.check_output(["addr2line", "-e", elf, address[1]], text=True)
        with open("testcase/src/test-float.c") as program:
            last_bad = max(i for i, line in enumerate(program, 1) if "HIT_BAD_TRAP" in line)
        if not re.search(rf"test-float.c:{last_bad}\b", source):
            raise SystemExit(f"Unexpected floating-point failure at {source}\n{output}")
    if name == "hello-inline":
        checks.append("Hello, world!")
    if commands:
        checks.extend(["14 (0x0000000e)", "hit breakpoint at eip = 0x00030000",
                       "Hit watchpoint", "invalid expression: '*0xffffffff'", "0 (0x00000000)", "0x00030000: 0x"])
    if result.returncode != int(expected_bad) or any(s not in output for s in checks):
        raise SystemExit(f"FAILED {args} (status {result.returncode})\n{output}")
    print(f"{name}: {trap}" + (" (expected)" if expected_bad else ""), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--kernel", action="store_true")
    parser.add_argument("--monitor", action="store_true")
    parser.add_argument("names", nargs="*")
    opts = parser.parse_args()
    if opts.monitor:
        run("mov", commands="p 2+3*4\np 0 && (1/0)\np *0xffffffff\nx 1 $eip\nb 0x30000\nc\nw $eip\nsi\nd 0 1\nc\n")
    for name in opts.names:
        run(name, kernel=opts.kernel)
