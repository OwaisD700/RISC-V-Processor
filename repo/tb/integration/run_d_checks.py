#!/usr/bin/env python3
"""A's independent checks for D. Run with --help for the L2 PR checkout option."""
import argparse
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

TB = Path(__file__).resolve().parents[1]
BENCHMARK_PROGRAMS = {"1_addi_bne", "gaussian", "triangle"}


def build(rtl, out, module, source, *options, prefix=None):
    out.mkdir()
    cmd = ["verilator", "--cc", "--exe", "--build", "-j", "2", "--top-module", module,
           "--Mdir", str(out), *options, "-y", str(rtl), str(rtl / (module + ".sv")), str(source)]
    if prefix:
        cmd.extend(["--prefix", prefix])
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    return out / (prefix or "V" + module)


def check_cpu(rtl, work, name, options, golden=None, test_l2=False):
    exe = build(rtl, work / name, "top", TB / "integration/d_cpu_probe.cpp",
                TB / "integration/dashboard_oracle.vlt", *options)
    # Run all five supplied CPU workloads, plus the triangle PDF dataset.
    rows = {}
    programs = [
        ("1_addi_bne", "1_addi_bne", None, 254),
        ("2_li_add", "2_li_add", None, 1000),
        ("3_lbu_sb", "3_lbu_sb", None, 300),
        ("4_jal_ret", "4_jal_ret", None, 53),
        ("gaussian", "5_pdf", "gaussian", 15363),
        ("triangle", "5_pdf", "triangle", 39404),
    ]
    if test_l2:
        programs.append(("l2_conflict", "l2_conflict", "conflict", 8 * (7 + 11 + 13)))
    for label, asm, dataset, value in programs:
        run = work / (name + "-" + label)
        run.mkdir()
        shutil.copy(TB / "assemble.sh", run)
        # The production assembler locates its work directory from its own filename.
        subprocess.run(["bash", "./assemble.sh", TB / "asm" / (asm + ".s")],
                       check=True, cwd=run, stdout=subprocess.DEVNULL)
        if not (run / "program.hex").read_text().strip():
            raise ValueError(f"Empty program image for {asm}")
        if dataset == "conflict":
            data = bytearray(0x801)
            data[0], data[0x400], data[0x800] = 7, 11, 13
            (run / "data.hex").write_text(data.hex(" ") + "\n")
        elif dataset:
            shutil.copy(TB / "reference" / (dataset + ".mem"), run / "data.hex")
        else:
            (run / "data.hex").write_text("00\n")
        result = subprocess.check_output([exe, str(value), "3000000" if dataset else "10000"],
                                         cwd=run, text=True)
        row = next(tuple(map(int, s.split()[1:])) for s in result.splitlines() if s.startswith("RESULT "))
        cycles, loads, misses, stores, instructions, mispredicts, cpi, lights = row
        if not instructions or cpi != 100 * cycles // instructions:
            raise AssertionError((name, label, "CPI", row))
        if lights != (8 * max(0, loads - misses) // loads if loads else 0):
            raise AssertionError((name, label, "hit lights", row))
               counts = (cycles, loads, misses, stores, mispredicts)
        if golden and label in golden and counts != golden[label]:
            raise AssertionError((name, label, counts, golden[label]))
        rows[label] = row
        print(f"{name} {label}: a0={value} cycles={cycles} loads={loads} misses={misses} "
              f"stores={stores} instructions={instructions} mispredicts={mispredicts} "
              f"CPIx100={cpi} LEDs={lights}", flush=True)
    return rows


def benchmark(rtl, work):
    """Run the team's original GoogleTest on the same RTL as the headless probe."""
    exe = build(rtl, work / "benchmark-build", "top", TB / "tests/top-benchmark_tb.cpp",
                TB / "integration/dashboard_oracle.vlt",
                "--trace", "--trace-depth", "1",
                "-CFLAGS", os.environ.get("GTEST_CFLAGS", "-pthread"),
                "-LDFLAGS", os.environ.get("GTEST_LIBS", "-lgtest_main -lgtest -pthread"), prefix="Vdut")
    run = work / "benchmark-run"
    run.mkdir()
    shutil.copy(TB / "assemble.sh", run)
    for folder in ("asm", "reference"):
        (run / folder).symlink_to(TB / folder, target_is_directory=True)
    for program in ("1_addi_bne", "5_pdf"):
        trace = run / "test_out" / program
        trace.mkdir(parents=True)
        (trace / "waveform.vcd").symlink_to(os.devnull)
    output = subprocess.check_output([exe], cwd=run, text=True)
        pattern = r"^BENCH (1_addi_bne|5_pdf gaussian|5_pdf triangle) (\d+) cycles, (\d+) loads, (\d+) misses, (\d+) stores, (\d+) mispredicts$"
    rows = {label.split()[-1]: tuple(map(int, row))
            for label, *row in re.findall(pattern, output, re.MULTILINE)}
    if rows.keys() != BENCHMARK_PROGRAMS:
        raise ValueError(f"Missing original benchmark rows: {rows}")
    return rows


def l2_latency_top(rtl, work, latency):
    # PR #52 fixes main_mem's parameter at its default in both generate arms.
    # Change only the parameter binding in a temporary test top. All modules,
    # instance wiring and the two L2 generate arms remain the implementation under test.
    top = (rtl / "top.sv").read_text()
    pattern = r"\bmain_mem\s+main_mem_unit\s*\("
    top, count = re.subn(pattern, f"main_mem #(.LATENCY({latency})) main_mem_unit(", top)
    if count != 2 or "L2_EN" not in top:
        raise ValueError("Expected the two main_mem instances from the L2 integration in PR #52")
    temp_rtl = work / f"rtl-{latency}"
    temp_rtl.mkdir()
    for f in rtl.glob("*.sv"):
        if f.name != "top.sv":
            (temp_rtl / f.name).symlink_to(f)
    (temp_rtl / "top.sv").write_text(top)
    return temp_rtl


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("check", choices=["icache", "dashboard", "l2"])
    args.add_argument("--rtl", type=Path, default=TB.parent / "rtl",
                      help="RTL source directory. For l2 use the checkout of PR #52.")
    args = args.parse_args()
    rtl = args.rtl.resolve()
    with tempfile.TemporaryDirectory(prefix="team16-d-check-") as tmp:
        work = Path(tmp)
        if args.check == "icache":
            exe = build(rtl, work / "oracle", "instr_cache", TB / "integration/instr_cache_reference.cpp")
            subprocess.run([exe], check=True)
            check_cpu(rtl, work, "icache-on", ["-GICACHE_EN=1"])
        elif args.check == "dashboard":
            check_cpu(rtl, work, "dashboard", [], benchmark(rtl, work))
        else:
            results = {}
            for latency in (6, 12):
                temp_rtl = l2_latency_top(rtl, work, latency)
                for enable in (0, 1):
                    results[latency, enable] = check_cpu(
                        temp_rtl, work, f"l2-{enable}-latency-{latency}", [f"-GL2_EN={enable}"],
                        test_l2=True)
                for label, off_result in results[latency, 0].items():
                    on_result = results[latency, 1][label]
                    # The L2 sees L1 refills/stores and preserves their contents.
                    # Compare the same RTL at the same memory latency.
                    if on_result[1:4] != off_result[1:4]:
                        raise AssertionError(("L1 traffic with L2 off/on", label, latency, off_result, on_result))
                off = results[latency, 0]["l2_conflict"]
                on = results[latency, 1]["l2_conflict"]
                if off[1:4] != (24, 24, 0) or on[1:4] != off[1:4] or on[0] >= off[0]:
                    raise AssertionError(("L2 reuse", latency, off, on))
            if results[12, 0]["l2_conflict"][0] <= results[6, 0]["l2_conflict"][0]:
                raise AssertionError("Increasing main-memory latency must slow the L2-off conflict run")


if __name__ == "__main__":
    main()
