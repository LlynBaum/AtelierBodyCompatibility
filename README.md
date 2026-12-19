# Atelier Body Compatibility (`AtelierBodyCompat`)

A Cyberpunk 2077 mod that extends **Virtual Atelier** to show whether each clothing item in a store is **Compatible**, **Incompatible**, or **Unknown** for your currently installed body mod.

Built with a lightweight native **RED4ext** C++20 plugin for fast `.archive` / `.xl` / `.yaml` scanning and a **Redscript** UI layer with full **Mod Settings** integration.

---

## Features

- **In-Store Compatibility Badges:** Compact, color-coded pills in the top-right corner of every Virtual Atelier item tile.
- **Detailed Hover Tooltips:** Appends a color-coded compatibility summary directly to each item's tooltip (e.g. `Body: Compatible (Vanilla / VTK) - Supported: Vanilla / VTK, Hyst EBB, ...` or `Body: Incompatible (Solo) - Requires: ...`).
- **Exact ArchiveXL `{body}` Detection:** Resolves ArchiveXL Dynamic Appearance `{gender}` / `{body}` mesh templates directly against each `.archive`'s **FNV1a-64** record hashes for zero-false-positive refit detection.
- **Active Body Auto-Detection + Manual Override:** Automatically detects your installed body mod from `archive/pc/mod/`, or lets you override it anytime in **Mod Settings**.
- **Toggleable Feet (`TF`) Warnings:** Flags heels / TF-tagged footwear when Toggleable Feet support is not detected on your active body setup.
- **Store Filter Dimming:** Optionally dim incompatible (or non-compatible) items in Virtual Atelier stores via Mod Settings.
- **Fast Cached Startup:** Scans `.archive` files asynchronously on startup and caches metadata by `mtime` + file size (`compat_cache.dat`), keeping normal launches near-instant even with hundreds of clothing mods.

---

## Badge Legend

| Badge | Color | Meaning |
| :---: | :--- | :--- |
| **`OK`** | Green | Supports your active body mod (or is a universal non-body slot such as Head / Face / Glasses / Weapons). |
| **`OK!`** | Green | Body-compatible, with a Toggleable Feet (`TF`) warning. |
| **`NO`** | Red | Explicitly targets other body refit(s) and does not include support for your active body. |
| **`?`** | Yellow | No explicit body metadata found in `.archive`, `.xl`, or `.yaml` files. |
| **`TF?`** | Amber | Unknown body metadata, with a Toggleable Feet (`TF`) warning. |

---

## Supported Body Mods

- **FemV:** `Vanilla / VTK`, `Hyst EBB`, `Hyst EBBP`, `Hyst EBBRB`, `Hyst EBBPRB`, `Hyst RB`, `Hyst Angel`, `Lush`, `Solo`, `EVE`, `Flat`
- **MascV:** `Gymfiend`, `Adonis`, `Atlas`

---

## How Detection Works (3 Tiers)

1. **Tier 1 — ArchiveXL & `.archive` Metadata (High Confidence):**
   Reads RDAR v12 `.archive` files (decompressing Kraken/Oodle metadata segments via the game's `oo2ext_7_win64.dll`), parses CR2W `.csv`/`.ent`/`.app` string tables and RedPackage `compiledData` buffers, probes ArchiveXL `{body}`/`{gender}` mesh paths via FNV1a-64 hashes, and inspects `.xl` manifests.
2. **Tier 2 — TweakXL `.yaml` & Filenames (Medium Confidence):**
   Parses `r6/tweaks/` `.yaml` records (including `$instances` expansions) and inspects `TweakDBID`, `appearanceName`, `entityName`, and `.yaml`/`.archive` filenames.
3. **Tier 3 — Slot & Fallback Rules:**
   Non-body-fitted slots (`Head`, `Face`, `Glasses`, `Mask`, `Hat`, `Earrings`, `Necklace`, `Weapon`) are treated as **Compatible (Universal)** (configurable in Mod Settings); everything else without body metadata is marked **Unknown**.

---

## Requirements

- Cyberpunk 2077 (2.x)
- [RED4ext](https://github.com/WopsS/RED4ext)
- [Redscript](https://github.com/jac3km4/redscript)
- [Virtual Atelier](https://www.nexusmods.com/cyberpunk2077/mods/2987)
- [ArchiveXL](https://github.com/psiberx/cp2077-archive-xl), [TweakXL](https://github.com/psiberx/cp2077-tweak-xl), [Codeware](https://github.com/psiberx/cp2077-codeware)
- [Mod Settings](https://github.com/jackhumbert/mod_settings)

---

## Installation

Copy the mod files into your Cyberpunk 2077 root directory:

```text
Cyberpunk 2077/
├── red4ext/
│   └── plugins/
│       └── AtelierBodyCompat/
│           └── AtelierBodyCompat.dll
└── r6/
    └── scripts/
        └── AtelierBodyCompat/
            ├── Config.reds
            ├── NativeBridge.reds
            ├── NativeClass.reds
            ├── StoreTileBadges.reds
            ├── TooltipExtension.reds
            └── Types.reds
```

---

## Mod Settings

Open **Settings → Mods → Atelier Body Compat** in-game to configure:

- **Enable Compatibility Indicators** — Master toggle for badges and tooltip info.
- **Active Body Mod** — `Auto-Detect` or manually choose your body mod (`Vanilla / VTK`, `Hyst EBB`, `Hyst EBBP`, `Hyst EBBRB`, `Hyst EBBPRB`, `Hyst RB`, `Hyst Angel`, `Lush`, `Solo`, `EVE`, `Flat`, `Gymfiend`, `Adonis`, `Atlas`).
- **Show Unknown Badges** — Show or hide `?` badges on items without detectable body metadata.
- **Show Toggleable Feet Warnings** — Flag heels/TF footwear when TF support isn't detected.
- **Universal Slots as Compatible** — Treat Head/Face/Accessory/Weapon slots as Compatible.
- **Default Store Filter** — `Show All`, `Compatible Only` (dims non-compatible tiles), or `Hide Incompatible` (dims incompatible tiles).

---

## Building from Source

### Prerequisites
- Visual Studio 2022+ (MSVC C++20)
- CMake 3.24+
- Ninja (optional, recommended)

### Steps

1. Clone [RED4ext.SDK](https://github.com/WopsS/RED4ext.SDK) into `deps/RED4ext.SDK`:
   ```powershell
   git clone --depth 1 https://github.com/WopsS/RED4ext.SDK.git deps/RED4ext.SDK
   ```

2. Configure and build the native plugin (from an x64 Native Tools Command Prompt):
   ```powershell
   cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build plugin/build
   ```

3. Deploy to your Cyberpunk 2077 installation (make sure the game is closed first):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts/deploy.ps1 -GameDir "C:\Program Files (x86)\Steam\steamapps\common\Cyberpunk 2077"
   ```

---

## Project Structure

```text
├── plugin/                     # Native C++20 RED4ext plugin (RDAR/CR2W/FNV1a-64 scanner + cache)
│   ├── CMakeLists.txt
│   └── src/
│       ├── Main.cpp            # RED4ext entry & RTTI native class bindings
│       ├── Scanner.hpp
│       └── Scanner.cpp         # Archive, .xl, .yaml scanner & compatibility classifier
├── r6/scripts/AtelierBodyCompat/  # Redscript UI & Mod Settings integration
│   ├── Types.reds
│   ├── Config.reds
│   ├── NativeClass.reds
│   ├── NativeBridge.reds
│   ├── StoreTileBadges.reds
│   └── TooltipExtension.reds
├── scripts/
│   └── deploy.ps1              # Helper script to deploy DLL + Redscript files to game dir
└── PLAN.md                     # Original design & architecture notes
```
