# PCSX-Redux QA fork

Small changes on top of upstream PCSX-Redux for scripted test runs (`-no-ui` + a Lua script, driven by a harness
such as the translate-retro-game skill's `emu.py`). Without `-headless` and breakpoints, behaviour, settings and
command line are unchanged. Commits are prefixed `agent-qa:`.

## -headless

`pcsx-redux -no-ui -headless -run -loadiso game.cue -dofile run.lua`

- No audio device: SDL audio is never opened.
- No SPU mixer thread and headless SPU fast path: the SPU is opened synchronous and advances voice cursors,
  ADSR envelopes (`stepBatch`), volume sweeps, ENDX, capture ring and SPU IRQ9 directly on the emulation thread
  without decoding 28-sample ADPCM PCM blocks, Gaussian resampling, reverb FIR DSP, CD/XA audio decoding or stereo
  mixing (FMod voices still take the full path). SPU IRQs no longer depend on host thread timing.
- No speed limit: the audio-driven pacing in `Counters::update` is skipped.
- No crash reporter: Sentry and its `crashpad_handler` process aren't started (QA crashes stay off upstream's
  tracker).
- Pads hear only Lua: no SDL gamepad subsystem and no event pump per pad read; a host controller can't leak into a
  scripted run. Lua overrides apply on top of an idle pad, as with no controller plugged in.

## Lua

- `PCSX.GPU.writeScreenShotPNG(path)`: the display as an RGB PNG (15-bit colour expanded `c * 255 / 31`, display
  off = one black pixel), written by the emulator with zlib level 1. Returns false on a write error. Saves the
  harness a raw dump plus a conversion pass per shot. The file is closed before it returns (qa-1 left it open, its
  last buffer unwritten until exit: fine for a run that exits, truncated for a session that keeps playing).

## Faster for everyone (no switch)

- `branchTest()` after each JIT block: the event scan never advanced `lowestTarget` (`int32_t lowestDistance`
  initialised to `INT64_MAX` is -1), so every unlinked block rescanned all scheduled events. It is now the earliest
  live target, recomputed after the scan, and the scan runs when it is `<= cycle`, which fires on the same
  `branchTest()` as before. The dispatcher tests `branchTest()`'s conditions inline and skips the call when none
  holds.
- `UvFile::readAt` reads on the calling thread (positional `ReadFile`/`pread`) instead of two thread hops through
  the libuv loop per CD sector.
- 64 KB read-ahead in `UvFile::readAt` for read-only files: one syscall per ~27 CD sectors instead of one each.
- SPU voice volume: the fixed-mode test is inline (the out-of-line sweep step was ~5% of a headless run), and an idle
  voice's sweep advances a whole batch at once. Silent voices (`walkSilentVoice`) advance their ADPCM cursor in O(1)
  per batch reading only block flag bytes (`AdpcmDecoder::skipBlock`) instead of decoding 28 discarded PCM samples.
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

| | upstream (stock emu.py) | QA fork |
|---|---|---|
| 1 run, shot every 30 frames: wall / CPU / peak RSS (whole tree) | 18.1 s / 12.9 s / 257 MB | 5.9 s / 5.5 s / 71 MB |
| 8 runs at once, same | 22.1 s / 150 s / 2045 MB | 7.1 s / 54 s / 561 MB |
| exec hook, `-debugger`, 3000 frames | 30.8 s | 3.7 s |
| write watch, `-debugger`, 2000 frames | 28.5 s | 5.2 s |

The emulator process itself peaks at ~52 MB (upstream ~240 MB).

Equivalence: screenshots byte-identical to upstream (dynarec) in every run compared; hooks under the dynarec give
the same screenshots and watch logs as the interpreter, exec hit counts within 0.1%.

## Build

Windows: `vsprojects\pcsx-redux.sln`, configuration Release (or ReleaseWithClangCL, which upstream ships), target
`pcsx-redux\pcsx-redux`; rename the output `pcsx-redux.exe` to `pcsx-redux.main` beside upstream's launcher, or run
it directly. Submodules: `.github/scripts/update-submodules.sh`. GitHub Actions: `agent-qa Windows build`
(`.github/workflows/agent-qa-windows.yml`) builds it on each push to agent-qa and packages it into the previous qa
release's zip as the artifact `pcsx-redux-qa-win64`.
