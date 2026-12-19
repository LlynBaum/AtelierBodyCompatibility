# Atelier Body Compatibility

**See at a glance which Virtual Atelier outfits fit your V's body mod — right inside the store.**

If you use dozens (or hundreds) of clothing mods with Virtual Atelier, it's easy to lose track of which outfits support your body mod and which ones were installed for a different body refit. **Atelier Body Compatibility** adds a clear status badge to every store tile and a compatibility summary to item tooltips, with zero setup required.

---

## What It Does

- **Store Tile Badges:** Shows a compact colored badge in the top-right corner of each item in Virtual Atelier so you can spot compatible and incompatible items instantly.
- **Hover Tooltip Info:** Hover over any outfit to see whether it fits your active body mod, which body refits it supports, and any Toggleable Feet warnings.
- **Automatic Body Detection:** Detects your installed body mod automatically, or lets you pick your body manually in **Mod Settings**.
- **Toggleable Feet Warnings:** Alerts you when heels or TF-specific footwear might not match your current feet setup.
- **Store Dimming Filter:** Optionally dim incompatible (or unknown) items in Virtual Atelier stores so compatible outfits stand out.
- **Fast Startup:** Caches scan results after the first launch so your game loads quickly even with large mod lists.

---

## Badge Guide

| Badge | Color | What It Means |
| :---: | :--- | :--- |
| **`OK`** | Green | Fits your active body mod (or is a universal item like glasses, hats, masks, jewelry, or weapons). |
| **`OK!`** | Green | Fits your body mod, with a Toggleable Feet (`TF`) heads-up. |
| **`NO`** | Red | Made for a different body mod and doesn't include a refit for your active body. |
| **`?`** | Yellow | No body information was found for this item. |
| **`TF?`** | Amber | Unknown body fit, with a Toggleable Feet (`TF`) heads-up. |

---

## Supported Body Mods

- **FemV:** Vanilla / VTK, Hyst EBB, Hyst EBBP, Hyst EBBRB, Hyst EBBPRB, Hyst RB, Hyst Angel, Lush, Solo, EVE, Flat
- **MascV:** Gymfiend, Adonis, Atlas

---

## Requirements

- Cyberpunk 2077 (2.x)
- [RED4ext](https://github.com/WopsS/RED4ext)
- [Redscript](https://github.com/jac3km4/redscript)
- [Virtual Atelier](https://www.nexusmods.com/cyberpunk2077/mods/2987)
- [ArchiveXL](https://www.nexusmods.com/cyberpunk2077/mods/4198), [TweakXL](https://www.nexusmods.com/cyberpunk2077/mods/4197), and [Codeware](https://www.nexusmods.com/cyberpunk2077/mods/7780)
- [Mod Settings](https://www.nexusmods.com/cyberpunk2077/mods/4885)

---

## Installation

1. Make sure all requirements above are installed.
2. Extract the mod into your **Cyberpunk 2077** main folder so the files end up here:
   - `Cyberpunk 2077/red4ext/plugins/AtelierBodyCompat/AtelierBodyCompat.dll`
   - `Cyberpunk 2077/r6/scripts/AtelierBodyCompat/*.reds`
3. Launch the game and open any Virtual Atelier store!

---

## In-Game Settings

Go to **Settings → Mods → Atelier Body Compat** to customize the mod:

- **Enable Compatibility Indicators** — Turn badges and tooltip info on or off.
- **Active Body Mod** — Leave on **Auto-Detect** or manually select your body mod.
- **Show Unknown Badges** — Hide `?` badges if you only want to see `OK` and `NO`.
- **Show Toggleable Feet Warnings** — Toggle footwear / heels compatibility warnings.
- **Universal Slots as Compatible** — Show accessories, headwear, and weapons as `OK`.
- **Default Store Filter** — Choose **Show All**, **Hide Incompatible** (dims red items), or **Compatible Only** (dims everything except green items).

---

<details>
<summary>For Developers: Building from Source</summary>

### Prerequisites
- Visual Studio 2022+ (MSVC C++20), CMake 3.24+, Ninja (optional)

### Build Steps
1. Clone [RED4ext.SDK](https://github.com/WopsS/RED4ext.SDK) into `deps/RED4ext.SDK`:
   ```powershell
   git clone --depth 1 https://github.com/WopsS/RED4ext.SDK.git deps/RED4ext.SDK
   ```
2. Build from an **x64 Native Tools Command Prompt**:
   ```powershell
   cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build plugin/build
   ```
3. Copy `plugin/build/AtelierBodyCompat.dll` to `<Cyberpunk 2077>/red4ext/plugins/AtelierBodyCompat/` and `r6/scripts/AtelierBodyCompat/*.reds` to `<Cyberpunk 2077>/r6/scripts/AtelierBodyCompat/`.

</details>
