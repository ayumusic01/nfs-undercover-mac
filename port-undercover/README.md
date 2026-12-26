# Need for Speed: Undercover — Native for Apple Silicon Macs (work in progress)

A native macOS build of the 2008 PC game made by **static recompilation**: the game's own x86 code is
translated to C ahead of time and compiled for Apple Silicon, with a Metal renderer, native audio and native
controller support. No emulator, no Wine, no CrossOver. Built on the Need for Speed: Carbon Mac port
(vasist15-source, MIT) and veritr1x's recomp-kit.

> **You need your own copy of the game.** This repository contains no game code, executables, artwork,
> sound, movies or tracks. The build takes the files from **your** installation and makes the app on **your**
> Mac. Nothing it builds is meant to be shared.

This project is not affiliated with or endorsed by Electronic Arts. *Need for Speed* and *Undercover* are
trademarks of Electronic Arts Inc.

**Status: bring-up.** The exe is identified and the port's base is set up; the game is being translated and
brought up step by step (see CLAUDE.md, "Where we are").

## Which nfs.exe

Two unprotected PC `nfs.exe` builds are supported; the setup identifies them by SHA-256 and selects the matching
`game.toml`, `globals.toml` and `mods/core/nfsu/nfsu.c` from `variants/`:

| Variant | SHA-256 | Notes |
|---|---|---|
| English 1.0.0.1 (Steam, Dec 2008, 10.5 MB, `en-1.0.0.1`) | `d1ecded04cbba387c99299d2159b29b5c04b1d095293013caa4b404a43c7d2e9` | English text and speech |
| Chinese 1.1.2.1 (May 2009, 15.9 MB, `zh-1.1.2.1`) | `2dedfe5769b0b943a79b4ec47e885f050e5672459b4b9d99221e70345ac4933f` | Chinese text (`Chinese_*_*.bin`, `0x39001` histogram chunk), English cop speech; defaults to 繁體中文 |

The 46.6 MB SecuROM-wrapped retail exe and other repacks can't be translated. Each build's Ghidra listing is
checked against the exact SHA-256 in `inputs.json`, so switching between English and Chinese never reuses stale
analysis.

## Build it

```
./setup.sh "/path/to/Need for Speed - Undercover" --check-only   # only checks the folder
./setup.sh "/path/to/Need for Speed - Undercover" --out ~/Desktop
./setup.sh "/path/to/Need for Speed Undercover" --language "Chinese (Traditional)"   # 繁體中文 (optional)
```

Steps: check the folder → link it (never written to) → relocate msvcr80/msvcp80 → analyse nfs.exe with
Ghidra (downloaded once, pinned hashes) → translate and build → package "Need for Speed Undercover.app".
Saves and settings go to `~/Library/Application Support/NFS Undercover/`.
