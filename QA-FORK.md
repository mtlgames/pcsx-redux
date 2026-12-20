# PCSX-Redux QA fork

Small changes on top of upstream PCSX-Redux for scripted test runs (`-no-ui` + a Lua script, driven by a harness
such as the translate-retro-game skill's `emu.py`). Without `-headless` and breakpoints, behaviour, settings and
command line are unchanged. Commits are prefixed `agent-qa:`.

## -headless

`pcsx-redux -no-ui -headless -run -loadiso game.cue -dofile run.lua`

- No audio device: SDL audio is never opened.
- No SPU mixer thread: the SPU is opened synchronous and the emulation thread mixes (output dropped) once a batch
  is due and before any read of SPU state. SPU IRQs no longer depend on host thread timing.
- No speed limit: the audio-driven pacing in `Counters::update` is skipped.

## Faster for everyone (no switch)

- `branchTest()` after each JIT block: the event scan never advanced `lowestTarget` (`int32_t lowestDistance`
  initialised to `INT64_MAX` is -1), so every unlinked block rescanned all scheduled events. It is now the earliest
  live target, recomputed after the scan, and the scan runs when it is `<= cycle`, which fires on the same
  `branchTest()` as before. The dispatcher tests `branchTest()`'s conditions inline and skips the call when none
  holds.
- `UvFile::readAt` reads on the calling thread (positional `ReadFile`/`pread`) instead of two thread hops through
  the libuv loop per CD sector.
- Demand-zero memory (`support/zeroedarray.h`) for the RAM logger (96 MB), CD-ROM logger (5 MB), the debugger's
  memory maps (8.5 MB) and the PGXP shadow of RAM (42 MB). Each was zero-filled at startup; pages now take RAM only
  once written, and clearing decommits them.

## Breakpoints under the x64 dynarec

Exec, Read and Write breakpoints (Lua `PCSX.addBreakpoint`, needs `-debugger`) fire under `-dynarec`. Before an
instruction with an Exec breakpoint, and before every load and store while any Read/Write breakpoint exists, the
compiled block writes its registers back and calls a hook that runs the checks `Debug::process` runs in the
interpreter, with the pc on that instruction. Blocks are recompiled when Lua adds a breakpoint.

Limits: the cycle counter seen inside a hook is the block's start; a DMA-triggered Read/Write hit reports the pc of
the running block; a breakpoint on a branch sitting in the delay slot of a taken branch is not seen on that path.

## Measured (Windows x64, 6000 frames of a PS1 game with mashed input, through emu.py)

| | upstream | QA fork |
|---|---|---|
| 1 run, shot every 30 frames: wall / CPU / peak RSS | see the skill's notes | |

Equivalence: screenshots byte-identical to upstream (dynarec) in every run compared; hooks under the dynarec give
the same screenshots and watch logs as the interpreter, exec hit counts within 0.1%.

## Build

Windows: `vsprojects\pcsx-redux.sln`, configuration Release (or ReleaseWithClangCL, which upstream ships), target
`pcsx-redux\pcsx-redux`; rename the output `pcsx-redux.exe` to `pcsx-redux.main` beside upstream's launcher, or run
it directly. Submodules: `.github/scripts/update-submodules.sh`.
