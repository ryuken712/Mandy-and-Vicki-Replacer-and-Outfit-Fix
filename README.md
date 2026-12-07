# Mandy and Vicki Replacer and Outfit Fix

Play GTA VI as **Mandy** (or **Vicki**) instead of Lucia, and she wears **the clothes you pick** in any store or
wardrobe, with her own face, hair and body.

It's a single payload (`.elf`) that does everything by itself: no PS Patch System entry, no hotkey, no extra files.

Based on ZiZc3's "Mandy replaces Lucia" / "Vicky replaces Lucia" 1.1 from [VI-Patch](https://github.com/ZiZc3/VI-Patch).

| | |
|---|---|
| **Version** | 1.0 |
| **Game** | GTA VI (PPSA38500) |
| **Game versions** | 01.002.001 and 01.002.002 |
| **Type** | Payload (`.elf`), one for Mandy and one for Vicki |
| **Price** | Free, always |

---

## Contents

- [Features](#features)
- [Download](#download)
- [What's in the download](#whats-in-the-download)
- [Requirements](#requirements)
- [How to install](#how-to-install)
- [Notifications](#notifications)
- [Important](#important)
- [What to expect](#what-to-expect)
- [Known issues](#known-issues)
- [Compatibility](#compatibility)
- [FAQ](#faq)
- [Reporting a problem](#reporting-a-problem)
- [Repository contents](#repository-contents)
- [Building from source](#building-from-source)
- [License](#license)
- [Credits](#credits)

---

## Features

- **Mandy or Vicki replaces Lucia.** The payload does the character swap itself, so you don't need the "Mandy replaces Lucia" /
  "Vicky replaces Lucia" entries in PS Patch System.
- **She wears the clothes you pick.** Press Wear in a store or wardrobe and the outfit goes on Mandy / Vicki, with her
  own face, hair and body.
- **Fully automatic.** No buttons, no hotkey, no files to edit. Send the payload, start the game, done.
- **Hairstyle and makeup** can be changed too after the first outfit change.
- **Doesn't clash with other patches.** The patch uses its own free space in the game's memory, so other VI-Patch
  entries and frame generation keep working.
- **Works with frame generation.** Tested together with ps5-mvfg v0.9.
- **Checks your game first.** If the game version doesn't match, or an old "Mandy / Vicky replaces Lucia" entry is still on, it
  doesn't touch the game and tells you why.
- **Keeps itself on.** While you play, it checks the patch all the time and puts it back if the game drops it.
- **Only one at a time.** If a Mandy or Vicki payload is already running, a second one won't start.
- **Writes a log** you can attach to a bug report.

## Download

Get the latest version from the **[Releases](../../releases)** page.

Not sure which game version you have? Check the game's information screen on the PS5 before you pick a folder.

## What's in the download

```
GTA-VI-Wardrobe-Clothes-1.0/
├── 01.002.001/
│   ├── mandy-wardrobe.elf     Mandy, for game version 01.002.001
│   └── vicki-wardrobe.elf     Vicki, for game version 01.002.001
├── 01.002.002/
│   ├── mandy-wardrobe.elf     Mandy, for game version 01.002.002
│   └── vicki-wardrobe.elf     Vicki, for game version 01.002.002
├── source/                    full source code
├── LICENSE                    GNU GPL v3
└── README.md                  this page
```

You only need **one** `.elf`: Mandy or Vicki, from the folder that matches your game version.

## Requirements

- A jailbroken PS5 with a payload manager that can load payloads from USB
- A USB drive formatted as **exFAT**
- GTA VI on version 01.002.001 or 01.002.002

## How to install

1. Format your USB drive as **exFAT** (other formats won't work on the PS5).
2. Take `mandy-wardrobe.elf` or `vicki-wardrobe.elf` from the folder for your game version
   and copy it to the **root** of a USB drive, not inside any folder.
3. In your payload manager, turn on "scan USB for payloads", then connect the USB drive to the PS5.
4. Go to Get Payloads, scroll down and move the payload to internal storage.
5. Run your payloads, then start the game. On my console they run in this order:

   | # | Payload |
   |---|---|
   | 1 | kstuffNG |
   | 2 | ShadowMount Plus |
   | 3 | nanodns |
   | 4 | auto-mvfg120 |
   | 5 | Mandy **or** Vicki payload |

6. Keep "Mandy replaces Lucia" and "Vicky replaces Lucia" **OFF** in PS Patch System (PS Patch System spells her name "Vicky"). The payload does the model swap itself.

## Notifications

| Message | What it means |
|---|---|
| `ready (1.0), start GTA VI` | The payload is running. Start the game. |
| `on` | A few seconds after the game starts: the mod is active. |
| `already on` | The mod was already active, nothing more to do. |
| `a wardrobe clothes payload is already running` | You sent a second payload. Only one runs at a time. |
| `not applied: turn off Mandy / Vicky replaces Lucia …` | Turn off the "Mandy replaces Lucia" / "Vicky replaces Lucia" entries in PS Patch System and check your game version. |
| `not applied: could not make the code area executable` | The mod couldn't start. Send the log (see [Reporting a problem](#reporting-a-problem)). |
| `not applied: could not write to the game` | The mod couldn't start. Send the log (see [Reporting a problem](#reporting-a-problem)). |
| `the game dropped the patch, put it back` | Nothing to do: the mod fixed itself. Mentioned in the log too. |

## Important

1. Use only **one** payload: Mandy or Vicki, never both together.
2. The mod works on an existing save, but use it on a save where you turn it on for the first time.
   If a save has already been played with Mandy and you switch to Vicki later (or the other way round),
   you will run into lots of bugs.
3. Back up your save before you try it.

## What to expect

When you first load the mod, Mandy / Vicki wears her default outfit. Go to a wardrobe or a store and press Wear:
the character briefly changes to Lucia, and once you exit, Mandy / Vicki wears the outfit you picked.
After that you can change her hairstyle and makeup too.

## Known issues

1. Hand-to-hand combat doesn't work, and greeting or provoking people does nothing. Takedowns and disarming work,
   and with a melee weapon such as a baton, combat works.
2. When you reload a save, Mandy's / Vicki's hair and makeup go back to default.
3. Muscle and fat changes don't show on the character.

## Compatibility

Tested on:

- Firmware 13.00. Not tested on other firmware: if you try it, please let me know if it works.
- Game version 01.002.001.
- Together with ps5-mvfg frame generation v0.9 and ZiZc3's VI-Patch 1.9.5: everything runs smoothly.

## FAQ

**Mandy or Vicki, which one should I use?**
Whichever you like, but stick with the same one on a save (see [Important](#important)).

**Do I need PS Patch System?**
Not for this mod. Keep its "Mandy replaces Lucia" / "Vicky replaces Lucia" entries **off**. Your other VI-Patch entries can stay on.

**Do I have to send the payload every time?**
Yes, like any payload: run it each time before you start the game.

**It says "not applied". What now?**
Check the [Notifications](#notifications) table. Most of the time an old "Mandy / Vicky replaces Lucia" entry is still on in PS Patch
System, or the game version doesn't match the folder you used.

## Reporting a problem

Open an **[issue](../../issues)** and include:

- your firmware and game version
- Mandy or Vicki, and which other payloads / patches you use
- the log file: `/data/wardrobe/mandy-log.txt` (or `vicki-log.txt`). The previous session is in `…-log-prev.txt`.
  Copy it with USB and attach it.

## Repository contents

| File | What it is |
|---|---|
| [`source/wardrobe.c`](source/wardrobe.c) | The payload: waits for the game, checks it, writes the patch, keeps it on and writes the log |
| [`source/mandy_wardrobe.asm`](source/mandy_wardrobe.asm) | The wardrobe clothes code for Mandy |
| [`source/vicki_wardrobe.asm`](source/vicki_wardrobe.asm) | The wardrobe clothes code for Vicki |
| [`source/relocate.py`](source/relocate.py) | Moves the patch into its own free space in the game's memory |
| [`source/gen_lines.py`](source/gen_lines.py) | Turns the output of `relocate.py` into the `lines_*.h` headers |
| [`source/lines_mandy.h`](source/lines_mandy.h) | Generated patch data for Mandy |
| [`source/lines_vicki.h`](source/lines_vicki.h) | Generated patch data for Vicki |
| [`source/Makefile`](source/Makefile) | Builds both payloads |
| [`LICENSE`](LICENSE) | GNU GPL v3 |

The ready-made `.elf` payloads are on the [Releases](../../releases) page.

## Building from source

You only need this if you want to change the mod. Build with
[ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk):

```
cd source
PS5_PAYLOAD_SDK=/path/to/sdk make
```

The `lines_*.h` headers are already included. To make them again you need VI-Patch's `PPSA38500.xml` and your own
decrypted eboot (not included), then run `relocate.py` and `gen_lines.py` (see the notes at the top of each script).

## License

The payloads are built with ps5-payload-sdk by John Törnblom, licensed under the GNU GPL v3, and its code is part of
every ELF. So this mod is shared under the same license: see [`LICENSE`](LICENSE).

VI-Patch itself has no license. The Mandy / Vicki swap from it is included here with full credit to ZiZc3. If ZiZc3
or any author credited below wants something changed or removed, please open an issue and I'll sort it out.

This is a fan mod. It is not affiliated with or endorsed by Rockstar Games, Take-Two or Sony, and it contains no game files.

## Credits

- **[ZiZc3](https://github.com/ZiZc3/VI-Patch)**: "Mandy replaces Lucia" / "Vicky replaces Lucia" 1.1 and VI-Patch
- **[SoftCastleCode](https://github.com/SoftCastleCode)**: Mandy / Vicki on loaded saves in VI-Patch
- **VI-Patch contributors**: illusionyy (PS Patch System), Eizovoid, Criminal, HSgod
- **[Swordpdf](https://github.com/Swordpdf/ps5-mvfg)**: ps5-mvfg frame generation, whose source made the compatibility fix possible
- **[John Törnblom](https://github.com/ps5-payload-dev/sdk)**: ps5-payload-sdk
- **ryuken712**: wardrobe clothes and the payload
