# tools/

Scripts used to build, test and measure on CMS. Working tools, as they were used:
short, with little checking. They take the repository to
be in `/home/claude/project`, and work in `/home/claude`.

| Script | What |
|---|---|
| `vm370/start.sh` | Downloads VM/370 CE V1R1.2 (239 MB) and starts it in Hercules. Clean disks each time |
| `vm370/cms.py` | `python3 -I cms.py [-t SECONDS] "command"…`: logs on, gives them, logs off |
| `vm370/send.py` | A file to the card reader (`cms/send.py` does the same) |
| `vm.sh` | VM/370 from nothing with WASM and ooRexx, from `/home/claude/kit/WASMKIT.BIN` (`kit/mkkit.py`). 2 minutes |
| `up.sh` | The same, but compiles all of WASM/CMS there. 5 minutes |
| `mk.sh SRC MOD "files" "command"…` | Compiles those files on CMS and links them before `WASM TEXT`: the first CSECT wins |
| `cmsgo.sh`, `bench.sh` | Older ones, for the module linked file by file |
| `cmsi.py`, `cmsj.py` | As `cms.py`, with answers to `VM READ` (`"command\|answer"`); `cmsj.py` does not IPL after a crash |
| `getasm.sh` | The assembler that GCC 3.2.3 makes of `WEXEC C` |
| `cmsspec.py`, `cmsspec2.py` | The official tests on CMS; the second, with a `WSPEC MODULE` already made |
| `upsuite.sh` | A clean VM/370 with the kit, the test suite of ooRexx and loose programs. Kill Hercules first |
| `tally.py SUITE:RES SUITE:RES` | Totals of two runs of the suite, and what changed |
| `wasmpages.diff`, `low-memory.sh` | Linux with a limit of linear memory (`WASMPAGES`). Use many sizes, not four |
| `traps.diff`, `names.py` | Linux too, over a copy of the repository (`patch -p0`): when it traps, the calls, with their names; `WASMRND=seed`, `WASMFROM=pages` and `WASMPCT=n`, a memory that sometimes does not grow; `WASMTURN`; and `WASMCLK=n`, a clock of its own, so that a run can be repeated |
| `machine.py`, `mm.c`, `fill.rex`, `free.rex` | With how much storage something works, and how much is left |
| `ptime.c`, `countops.py` | CPU by phases (DIAGNOSE C); counts of instructions |
| `esa/` | For the small S/390 of `tests/esa/`: profile, random programs in four modes, and new decks for `kit/wasm.text` (`comp.sh`, `mk.py`). It wants `/home/claude/esa`, with `esa` compiled there |
| `probes/` | What VM/370 answers to some commands; `go.sh` sends files and gives commands |
