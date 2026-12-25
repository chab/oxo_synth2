# Changelog

All notable changes to this project. Entries are derived from git history:
each section is the set of commits that landed between two
`Version X.Y.Z (build N)` commits, so regenerating this file is always safe.

Commit messages name the subsystem; the lines here say what changed for the
person using the plug-in. Fork-only work is marked **(fork)** — it is not in
the upstream repository.

Versions repeat across builds (upstream ships 1.1.5 build 9, then 1.1.5 build
10), so each heading names both. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); there are no git
tags, so there are no compare links.

## Unreleased (on top of 2.3.4 build 25)

### Features

- apply selected theme to 3D hardware skin and link fork repo **(fork)**
- **Editor**: add dual 2D/3D hardware skin **(fork)**
- **CHANGELOG**: regenerate for 1.1.9 and the fork's unreleased work **(fork)**
- hide filtered patches; add an all-patches view **(fork)**
- make the browser actually read the library JSON **(fork)**
- scale the editor geometrically (crisp text at any UI size) **(fork)**
- find duplicate patches **(fork)**
- colour patches in the browser **(fork)**
- add random patch selection **(fork)**
- stream the library scan into the browser **(fork)**
- derive the AUv2 AudioComponents version from MARKETING_VERSION **(fork)**
- measure what tagging costs a first scan **(fork)**
- **Browser**: filter by type and star, edit a patch's tags **(fork)**
- categories, favourites and tags in the patch library **(fork)**
- patch categories, favourites and tags in the engine core **(fork)**

### Fixes

- **Shared/SynthModel**: fix the merge's duplicate ImportOutcome **(fork)**
- **build_vst3.sh**: --global install, exFAT code-seal fixes, moduleinfo guard **(fork)**
- note the install's symlink fix in the build notes **(fork)**
- report preset imports instead of failing silently **(fork)**

### Internal

- release Tuli Synth2 2.3.4 (build 25) **(fork)**
- document issue and PR workflow **(fork)**
- document fork additions and set Tuli Synth2 identity **(fork)**
- **CHANGELOG**: regenerate for 1.1.10 (build 20) **(fork)**
- **CHANGELOG**: regenerate for 1.1.10 (build 19) **(fork)**
- **gitignore**: agent-session state (.lore.json / .lore.md) **(fork)**
- **README**: put the macOS / iPad-only warning at the top **(fork)**
- **README**: credit the upstream author, and describe the fork's additions as UX **(fork)**
- **README**: pictures for the fork's additions **(fork)**
- **AGENTS.md**: the desktop browser is upstream's, not the fork's **(fork)**
- **README**: a section on what this fork adds over upstream **(fork)**
- **AGENTS.md**: note the Canvas widget vocabulary and its scaling rules **(fork)**
- install the AUv2 with a real DSP bundle, not a build-tree symlink **(fork)**
- document the library payload's typing and the import destination **(fork)**
- keep the build script from choking on its own log **(fork)**
- **README**: tighter wording for the patch filter bullet **(fork)**
- document the library browser's categories, stars and tags **(fork)**

## [1.1.11] - 2026-12-21 · build 21

_No changes._

## [2.3.4] - 2026-12-15 · build 25

### Features

- apply selected theme to 3D hardware skin and link fork repo **(fork)**

### Internal

- document issue and PR workflow **(fork)**

## [2.3.3] - 2026-12-14 · build 24

### Features

- **Editor**: add dual 2D/3D hardware skin **(fork)**
- **CHANGELOG**: regenerate for 1.1.9 and the fork's unreleased work **(fork)**
- hide filtered patches; add an all-patches view **(fork)**
- make the browser actually read the library JSON **(fork)**
- scale the editor geometrically (crisp text at any UI size) **(fork)**
- find duplicate patches **(fork)**
- colour patches in the browser **(fork)**
- add random patch selection **(fork)**
- stream the library scan into the browser **(fork)**
- derive the AUv2 AudioComponents version from MARKETING_VERSION **(fork)**
- measure what tagging costs a first scan **(fork)**
- **Browser**: filter by type and star, edit a patch's tags **(fork)**
- categories, favourites and tags in the patch library **(fork)**
- patch categories, favourites and tags in the engine core **(fork)**

### Fixes

- **Shared/SynthModel**: fix the merge's duplicate ImportOutcome **(fork)**
- **build_vst3.sh**: --global install, exFAT code-seal fixes, moduleinfo guard **(fork)**
- note the install's symlink fix in the build notes **(fork)**
- report preset imports instead of failing silently **(fork)**

### Internal

- **CHANGELOG**: regenerate for 1.1.10 (build 20) **(fork)**
- **CHANGELOG**: regenerate for 1.1.10 (build 19) **(fork)**
- **gitignore**: agent-session state (.lore.json / .lore.md) **(fork)**
- **README**: put the macOS / iPad-only warning at the top **(fork)**
- **README**: credit the upstream author, and describe the fork's additions as UX **(fork)**
- **README**: pictures for the fork's additions **(fork)**
- **AGENTS.md**: the desktop browser is upstream's, not the fork's **(fork)**
- **README**: a section on what this fork adds over upstream **(fork)**
- **AGENTS.md**: note the Canvas widget vocabulary and its scaling rules **(fork)**
- install the AUv2 with a real DSP bundle, not a build-tree symlink **(fork)**
- document the library payload's typing and the import destination **(fork)**
- keep the build script from choking on its own log **(fork)**
- **README**: tighter wording for the patch filter bullet **(fork)**
- document the library browser's categories, stars and tags **(fork)**

## [1.1.10] - 2026-12-03 · build 20

### Features

- find nested banks again on Windows (browser highlight, < >)

## [1.1.10] - 2026-11-29 · build 19

### Features

- editor size per instance, in the host session
- **Windows editor**: support HiDPI scale, stop growing on every open in Cubase

## [1.1.9] - 2026-11-27 · build 18

### Features

- **MIDI learn**: never learn CC 120..127 (channel mode messages)
- **VST3**: non-automatable params are editable, not read-only
- **LfoAmpShaper**: compute the square / S&H ramp step once per target
- **LFO on amp**: move the gain on the original's control grid
- **MIDI learn**: arm a control on the press, not ~0.5 s after the release
- **Win/Linux editor**: show a knob's value on click, like the mac

### Fixes

- **MIDI learn**: a double click clears the CC and keeps the control armed
- **Editor**: lay the panel out at its final size instead of scaleEffect

### Internal

- add CHANGELOG.md (release notes since 1.1.7)

## [1.1.8] - 2026-11-22 · build 17

### Features

- derive the AUv2 AudioComponents version from MARKETING_VERSION

### Fixes

- report what a preset import did instead of failing silently

### Internal

- **AGENTS.md**: import reporting and the split Import buttons (PR #26)
- install the AUv2 with a real DSP bundle, not a build-tree symlink
- read build and validator logs as text so a failure prints its errors

## [1.1.8] - 2026-11-20 · build 16

### Features

- engine built at -O2 with IEEE math on the iPad and the mac
- **LCD**: show a nested bank by its own folder name too
- **Browser**: list nested banks by their own folder name

### Fixes

- **Factory**: add 046 BAS Dance + fix attack in 073 SYN Sine JP-8

## [1.1.8] - 2026-11-19 · build 15

### Features

- **Gain glide**: no cost while the knob is still
- **Gain knob glides over 20 ms**: no zipper under a mouse drag
- **regress**: knob / switch sweeps, other rates, random host blocks
- **Effects**: the silence gate zeroes only the current type's state
- **Voice**: a still cutoff knob's clamped env target hoisted per chunk
- **Filter**: a moving cutoff re-reads its table cell only when it leaves it
- **Voice**: an LFO on pitch whose steps hold over the chunk is static
- **vs_synth1.py**: --split patch.sy1, one feature out at a time
- **Voice**: held cutoff set once per chunk, osc2 not read at mix 0
- **Voice**: detune copies computed ahead per chunk, bit-identical
- **vs_synth1.py**: --also LABEL=binary, other builds as extra columns
- **Filter**: cheaper output limiter, bit-identical
- **vs_synth1.py**: --features, one change at a time on INIT

### Fixes

- **Tools**: regression render check, Synth1 vs Synth2 CPU scenarios
- **Effects**: skip silent blocks, no trig / exp2 call per sample

### Internal

- **AGENTS.md**: moving cutoff cell, LFO pitch steps static, --split
- **AGENTS.md**: iNIT voice breakdown, held cutoff, ahead-loop lesson
- **AGENTS.md**: detune copies computed ahead
- **AGENTS.md**: limiter at control rate tried, rejected
- **AGENTS.md**: synth1 comparison scenarios, regression tool, where the gap is
- **AGENTS.md**: gCC vs clang measured, the Linux release stays on GCC

## [1.1.7] - 2026-11-18 · build 14

### Features

- **Editor**: draw knobs and lit widgets in one Canvas each (Logic lag)

### Internal

- **Editor**: remove the render probe chips, note the findings
- **Editor**: temporary render probe chips (Logic sluggishness)
- **AGENTS.md**: update with Windows and Linux ports
- **Github actions**: windows build
- **README**: add linux download

## [1.1.7] - 2026-11-16 · build 13

### Features

- **Linux**: a veil over the panel while a dialog is open
- **Windows**: no beep when a key is passed on to a dialog-style host

### Fixes

- **Windows / Linux**: a knob click no longer takes the host's keyboard

### Internal

- **LICENSE **: add Eufex

## [1.1.7] - 2026-11-16 · build 12

### Features

- menu > Invert mouse wheel on mac, Windows and Linux
- **One editor for Windows and Linux**: desktopEditor + a Win32 window file

### Fixes

- **Linux**: menus and dialogs no longer block the host

### Internal

- build cleanly with GCC 12-15 and clang 14-18 on Linux
- **Linux release**: gitHub Actions workflow and tar.gz packaging
- linux VST3 build (Linux_Build/)
- move the Windows editor to DesktopEditor/ (no code change)

## [1.1.6] - 2026-11-15 · build 11

### Features

- **iPad**: menus keep their written order when opening upward
- **Delete bank**: say "deleted" when there was no Trash / Recycle Bin
- spell out wave shape names on the LCD
- **Windows**: in-panel type pick lists like the mac (icons, theme colours)
- **Windows**: remember a size set by dragging the host's window frame

### Fixes

- **Windows**: wheel inertia no longer jumps to the next knob

## [1.1.5] - 2026-11-15 · build 11

### Features

- **LFO shape pick list**: synth1's 2 x 3 grid
- **Chorus type**: x1 / x2 / x4 like Synth1, factory 3 -> 2
- **Factory themes**: synth1 right after Synth2
- **Menu**: select size and Select theme sub-menus on every editor
- **Windows**: mIDI ctrl source / assign menus as on the mac
- type pick lists and one mouse wheel rule on every editor
- **Themes**: three Artvera factory themes
- **Themes**: refresh the JP-8000 Dark factory theme

### Internal

- **README**: contribution rules

## [1.1.5] - 2026-11-12 · build 10

### Features

- **Filters**: the original's output limiter after the SVF and the ladder
- **Ring**: an FM source plays osc2's pulse and noise at full scale

### Fixes

- ring + detune + sub: drop the osc-section tanh limiter

## [1.1.5] - 2026-11-12 · build 9

### Features

- **Smooth random LFO**: continuous ramps, except on amp
- **Random LFOs**: key sync draws a new value, smooth ramps like Synth1

### Fixes

- **Key sync**: arp steps no longer restart the LFOs

## [1.1.4] - 2026-11-11 · build 8

### Features

- unison phase shifts each oscillator by its own slot phase
- sync restarts osc2 at a tiny phase on forward wraps
- detune copies take osc1's FM deviation unscaled
- **A.d.1**: exact ctl1 law, a second curve, tabulated curves
- **A.d.1**: a new fitted model, drive and output gain per ctl1
- **Compressor**: one detector per channel
- **Delay type 1**: an input enters the other side's line
- apply the patch pan and LFO pan after the effect
- amp envelope as the original's control-rate 11-bit gain
- model the d.d. effect's fold per ctl1, measured on all 128 values
- chords take voices in reverse order; exact slot osc1 phases
- osc1 steps in whole 2^-27 cycles, truncated, like the original
- noise as an FM source is +-0.65, not its audio level
- **Notes**: sync + FM reset value investigation
- route the delay's echoes through the chorus, as the original does
- delay and chorus times in whole samples, delay glide as measured
- **Add check_fm.py**: fM on every oscillator pair vs the original
- add credits to sl23
- **LFO on pitch**: whole steps of its own, a law per waveform (measured)

### Fixes

- sync on every osc1 phase drop, as the original does under FM
- fix the FM index table's top entries (124..127)

### Internal

- **README**: windows VST3 released, improve build/installer section + Windows Build default to clang

## [1.1.3] - 2026-11-10 · build 7

### Features

- program change off by default
- **MIDI program change**: slot 001..128 of the current bank
- **Docs**: nothing about one machine's setup
- **Detune copies read as the original reads them**: plain table lookups
- **Measured**: the original's purity and zero knobs; CPU notes
- **Engine CPU**: the voice loop compiled per case, osc modulation ahead
- FM 0 is no FM (the table's entry 0 was fit noise)
- **Engine CPU**: no library calls or divisions per sample, phase math in SIMD
- **Engine CPU**: force-inline the voice loop's helpers, cache per-chunk exps
- **Engine CPU**: detune copies through explicit SIMD, one phase array
- **Panel**: clearer oscillator dividers + bold "Virtual Analog"
- **Engine CPU**: detune copies' sines in float, vectorized
- **Engine CPU**: osc1 detune copies about 2x cheaper
- **Browser drag onto a full bank**: forbidden cursor (mac + Windows)
- windows browser keys as on mac; write clicked twice writes
- **Windows editor**: include <cwctype> for std::towlower
- **Windows LCD**: timed readout and the mac's messages
- write dialog proposes User; Windows browser menu and MIDI learn as on mac
- **Windows installer**: inno Setup exe + zip
- **Win tuning**: size menu from topleft logo: checkmark on selected + inverse (size first in case users add many themes) + remove topbar zoom button
- **Windows themes**: theme files in Themes\ are listed again
- **Windows write dialog**: new bank works
- **Windows browser**: rescan in the background on every open
- **Windows browser**: bank keys and favourites looked up, not rescanned
- **Windows editor**: cache text and the static panel, redraw only changes
- **Windows themes**: the Mac theme format and store
- **Windows trash**: only report what the Recycle Bin really got
- **Windows editor**: window classes on the plugin's own module
- add files via upload
- add files via upload
- add files via upload
- add files via upload

### Fixes

- menu > Program change: play or ignore MIDI program changes
- **Windows**: check for updates, browser as on mac (no favourites, drag and drop)

### Internal

- windows release built with clang-cl
- **Bench**: "chords" load, static-CRT synth2_bench.exe
- **build_windows.bat --bench**: the engine CPU bench on Windows
- **Timing against the original**: bench job files, S1REF_TIME
- **Engine**: no denormals while rendering; build_windows.bat --clang
- **README**: replace synth2_preview with Windows latest UI screenshot
- **AGENTS.md**: engine CPU notes, bench scrub mode
- **README**: windows build section reorganised
- **Windows top bar**: the build in the version box, like the mac
- **Windows installer README.pdf**: the Synth2 version
- **AGENTS.md**: the Windows port
- **Windows**: version from Identity.xcconfig, generic build docs
- **Test**: a slot swap forgets the cached patch names
- windows library in Documents, settings stay in AppData
- **Windows build script**: no process kill, no outside paths
- update README.md
- delete docs/images/synth2_preview.png

## [1.1.2] - 2026-11-07 · build 6

### Features

- factory tuning
- add JP-8000 factory theme

### Fixes

- fix knob double-tap reset to default on iPad

### Internal

- **README**: clarify that Synth1 was never disassembled/decompiled
- **README**: add app store link
- **README**: clarify that windows is already in progress
- **README**: windows in progress

## [1.1.1] - 2026-11-04 · build 5

### Features

- **Browser**: a move or a rescan keeps the bank being browsed
- **Factory**: add some FM basses

### Fixes

- **AGENTS**: trim history, fix stale status

### Internal

- **Starter banks**: seeded once per build, missing ones come back on update

## [1.1] - 2026-11-03 · build 4

_No changes._

## [1.0.1] - 2026-11-03 · build 3

### Features

- **AGENTS**: the Madame Eljay starter bank ships
- **Starter banks**: never replace a user item of the same name
- **Factory content**: add Madame Eljay Bank in the Starter Bank
- **Voice end**: also at the host block's end (blocks < 256 never ended)
- **Factory**: adjust factory levels after recent changes

### Internal

- **Panel title badge shows the build**: v1.0(3)
- switch iPad build in release mode

## [1.0] - 2026-11-03 · build 3

### Features

- **EQ and delay tone**: the original's structure, within 0.06 dB
- **AGENTS**: open items after this round (random sequences, sync + FM)
- **LFO speed**: the original's law, speed 0 = a 12 s cycle
- patch load = one VST3 group edit
- **Legacy patch names**: shift-JIS and Windows-1252 decode to UTF-8
- **Portamento**: the overshoot scales with the glide's distance
- envelope tails aim 1/2048 below the target
- **Pitch bend and LFO pitch**: the original's 1/128-octave resolution
- **Noise**: the original's 1-bit sequence; voice end and same-key retrigger
- **au_harness**: notes start on the 16-sample grid
- **Portamento**: the original's glide law and glide sources
- **Osc phase 0**: measured initial phases of the detune copies per slot
- notes on the original's 16-sample event grid
- **Patch switch**: fade the voices out, switch at silence, fade in
- **Voice stealing**: no clicks; unison chords keep their first notes
- **Unison**: match the original on every knob (check_unison.py)
- **Unison**: free-phase detune copies start unrelated per stacked voice
- osc mix law with the sub on; ring + detune + sub quirk
- **Factory 001**: same values as the code INIT
- **INIT**: delay time spread 64 (bipolar 0)
- **Filter env**: clamp the env target, not the swept cutoff
- **Browser**: narrower bank column (240 -> 190 pt)
- **Factory**: add category in preset name
- **Factory**: add 2 TB-303 40/41
- fast patch browser on big libraries
- empty the delay on patch loads

### Fixes

- **FM**: fixed deviation per sample, not relative to the carrier
- **prepare_mac_installer**: fix a stale AGENTS.md reference
- **Browser**: drop a patch on a bank to copy it; wider LCD arrows

### Internal

- **README**: smaller image
- **README**: panel picture at the top

## [1.0] - 2026-11-02 · build 2

### Features

- **iPad tuning**: logo themes menu; Standalone app: plain 'open it in a host' screen; UI full height/width modes and toggle; Presets Browser: delete/import/export; Prepare for app store
- synth2 1.0

<!-- generated by synth2-fork-maintenance/scripts/changelog.py -->
