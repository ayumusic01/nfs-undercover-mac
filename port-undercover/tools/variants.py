#!/usr/bin/env python3
"""Pick the build variant that matches the player's nfs.exe.

The kit builds one executable at a time from ROOT/game.toml, ROOT/globals.toml
and ROOT/mods/core/nfsu/nfsu.c. Two unprotected PC installs of Need for Speed:
Undercover are supported; both are identified by the SHA-256 of nfs.exe:

  en-1.0.0.1  the English 1.0.0.1 release the port was developed on (ships
              official Chinese_Simp_*/Chinese_Trad_* language files; core.nfsu
              installs the Traditional Chinese entry into its localizer)
  zh-1.1.2.1  the Chinese 1.1.2.1 release (1.1.2.1 code with Chinese
              localization: registry Language = "Chinese (Simplified)" or
              "Chinese (Traditional)" selects LANGUAGES\\Chinese_*_*.bin and
              the 0x39001 character-histogram chunk in Chinese_*_Global.bin)

activate() copies the matching variant's three files into ROOT, sets the
`game = "<sha256>"` line in mods/core/nfsu/mod.toml to the detected exe (the
mod loader rejects every mod whose manifest hash does not prefix-match the
loaded EXE; core.nfsu carries the render-thread wait-yield hooks the game needs
to start), and writes build/variant.json with the few launcher settings that
depend on the version. Nothing in the player's game folder is ever modified.
"""
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

VARIANTS = {
    "d1ecded04cbba387c99299d2159b29b5c04b1d095293013caa4b404a43c7d2e9": {
        "id": "en-1.0.0.1",
        "label": "English 1.0.0.1",
        # The official 1.0.0.1 install ships Chinese_Trad_* language files and
        # nfs.exe's language option list contains "Chinese (Traditional)"; core.nfsu
        # installs id 12 into the runtime localizer table to activate it.
        # Select Traditional Chinese by default; use --language none for English.
        "language": "Chinese (Traditional)",
        "menu_pause_at": "6ae4c0", # FUN_006ae4c0, the main-loop step
    },
    "2dedfe5769b0b943a79b4ec47e885f050e5672459b4b9d99221e70345ac4933f": {
        "id": "zh-1.1.2.1",
        "label": "Chinese 1.1.2.1 (繁体/简体)",
        # The 1.1.2.1 Chinese release ships both Chinese_Trad_* and Chinese_Simp_*;
        # Traditional Chinese is the official release's default and carries the full
        # CJK glyph set in GLOBAL_APT_FONT_*.BUN.
        "language": "Chinese (Traditional)",
        "menu_pause_at": "692cf0", # FUN_00692cf0, the 1.1.2.1 main-loop step
    },
}

CHINESE_LANGUAGES = ("Chinese (Simplified)", "Chinese (Traditional)")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def find_exe(game):
    """game/nfs.exe without regard to case (Windows game folders mix cases)."""
    game = Path(game)
    return next((p for p in game.iterdir() if p.is_file() and p.name.lower() == "nfs.exe"), None)


def detect(game):
    """Return (variant dict, sha) for the nfs.exe in game; variant is None if unsupported."""
    exe = find_exe(game)
    if exe is None:
        return None, None
    digest = sha256(exe)
    return VARIANTS.get(digest), digest


def activate(game, root=ROOT, language="auto"):
    """Select and install the variant files for game; return the variant metadata.

    Only writes a file when its bytes differ, so repeated setups do not churn
    the build. Raises SystemExit with a readable message for an unknown exe.
    """
    root = Path(root)
    variant, digest = detect(game)
    if variant is None:
        supported = ", ".join(sorted({v["id"] for v in VARIANTS.values()}))
        if digest is None:
            raise SystemExit("no nfs.exe in %s; choose the installed game folder" % game)
        raise SystemExit(
            "This nfs.exe (SHA-256 %s) is not a supported version. Supported variants: %s. "
            "The SecuROM-wrapped retail 1.0.0.1 and other repacks cannot be translated."
            % (digest, supported)
        )
    meta = dict(variant)
    meta["sha256"] = digest
    if language == "none":
        meta["language"] = None
    elif language and language != "auto":
        if language not in CHINESE_LANGUAGES:
            raise SystemExit("--language must be one of: none, auto, %s" % ", ".join(CHINESE_LANGUAGES))
        meta["language"] = language
    source = root / "variants" / meta["id"]
    for rel in ("game.toml", "globals.toml", "mods/core/nfsu/nfsu.c"):
        src, dst = source / Path(rel).name, root / rel
        if not src.is_file():
            raise SystemExit("variant %s is missing %s" % (meta["id"], src))
        dst.parent.mkdir(parents=True, exist_ok=True)
        data = src.read_bytes()
        if not dst.is_file() or dst.read_bytes() != data:
            dst.write_bytes(data)
    mod_toml = root / "mods/core/nfsu/mod.toml"
    if mod_toml.is_file():
        text = mod_toml.read_text()
        patched = re.sub(r'(?m)^game\s*=\s*"[0-9a-fA-F]+"\s*$', 'game = "%s"' % digest, text, count=1)
        if patched != text:
            mod_toml.write_text(patched)
    meta_path = root / "build" / "variant.json"
    meta_path.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(meta, indent=2, ensure_ascii=False) + "\n"
    if not meta_path.is_file() or meta_path.read_text() != text:
        meta_path.write_text(text)
    return meta


def load(root=ROOT):
    """Metadata of the currently active variant (falls back to game.toml's sha256)."""
    root = Path(root)
    meta_path = root / "build" / "variant.json"
    if meta_path.is_file():
        try:
            return json.loads(meta_path.read_text())
        except ValueError:
            pass
    try:
        import tomllib
    except ModuleNotFoundError:  # Python < 3.11
        import tomli as tomllib
    cfg = tomllib.loads((root / "game.toml").read_text())
    digest = cfg["game"]["sha256"]
    meta = dict(VARIANTS.get(digest, {"id": "unknown", "label": "unknown", "language": None,
                                      "menu_pause_at": "6ae4c0"}))
    meta["sha256"] = digest
    return meta
