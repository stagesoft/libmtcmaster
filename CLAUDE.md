# libmtcmaster

Part of the **CUEMS** ecosystem — see the [`cuems-RELATIONS`](https://github.com/stagesoft/cuems-RELATIONS) repo for the system index, architecture diagram, and protocol/port map.

## Role

MTC (MIDI Time Code) **generator** library. The controller-engine's `MtcMaster` (ALSA client ~130) is a libmtcmaster sender, connected to `Midi Through Port-0`; it is the timecode SOURCE that rtpmidid distributes to the cluster. C++, built as `libmtcmaster.so` (SONAME `libmtcmaster.so.0`), installed to `/usr/lib/`. Loaded by cuems-engine via the `libmtc.py` ctypes wrapper.

The engine binds only `create/play/stop/setTime` — it never binds `MTCSender_setFrameRate`, so the sender stays at its constructor default **`FR_25`** (CUEMS MTC is always 25 fps; players translate to media fps).

## Field notes / gotchas

- **`ldconfig` + backup `.so` copies.** Do NOT run `ldconfig` with `.bak` copies of the `.so` next to it in `/usr/lib` — they share the SONAME and ldconfig may re-point the `libmtcmaster.so.0` symlink to a backup. Move backups out of `/usr/lib` first.
- **Full-frame resync interval.** The `jitter_improvement` build emits a full-frame MTC SysEx resync every 50 frames (2s @25fps) for rtpmidid/UDP packet-loss recovery, configurable via `MTCSender_setFullFrameResyncInterval(frames)` (0=disable) — but the engine never binds it. This resync is what surfaced the 2s-skip bug that was fixed on the **receiver** side (mtcreceiver resync-hold); see the mtcreceiver CLAUDE.md.
- **Duplicate MtcMaster→MidiThrough subscription** is a connect-time ALSA race, not a wrong-index bug — trying to prevent it at `openPort` (connect-by-name, commit `962c10d`) proved ineffective. The reliable fix is on the cuems-midi-connector side (real-time subscribe flags) or a post-connect `aconnect -d`. See the dmxplayer CLAUDE.md "doubled MTC" note.
- Release lineage: `feat/jitter-precision` carries the MTC >24h + jitter work (rc2 tag `v0.0.2-rc2` `0a83c3b`: `clock_gettime`-after-`mtx.lock()`, `setFrameRate()` refuse-while-playing, ABI 11); rolled up into the fleet-wide `rc_1` + `24h_extended_support` tag. `origin/master` was deleted — the release line is `pre_release_1`/`rc_1`.
