# Home Sweet Home

[**Download**](https://github.com/sjackp/Home-Sweet-Home/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/H2VmPuv2kh) · [Fluxer](https://fluxer.gg/Z0qk4uIE)

Version 0.2.0 · [Changelog](CHANGELOG.md)

Restore the Key Lento house, inside and out, so you can use it again after it
burns down in the story. The mod turns on automatically when you load your save.

[Downloads](https://github.com/sjackp/Home-Sweet-Home/releases)

## Requirements

Tested on Windows with GTA VI Xbox build **1.0.2.1** and **LarpCity 1.3.0
(Community CNF-Larp)** through Americas Launcher. ViceHook 0.3.2 is included.

## Install

1. Close the game and extract the release ZIP.
2. In Americas Launcher, go to **Mods → Larpcity (Community) → Open mods folder**.
3. Drag **HomeSweetHome.asi**, **HomeSweetHome.early.ini** and **HomeSweetHome.ini** into that folder.
4. Copy **ViceHook.dll** there too if you don't already have it.
5. Launch the game normally and visit the house.

The default folder is `%LOCALAPPDATA%\CNF-Larp-Community\mods`.
Back up your save before using the mod.

## Controls

- **Ctrl+Shift+F8:** toggle restoration while near the house.
- **Ctrl+Shift+F7:** research. Writes the sleep scenes of the bed you stand next to
  to `HomeSweetHome-beds.txt` beside the mod.
- **Ctrl+Shift+F11:** turn it off for the rest of the session and restore the previous house state where possible.

No hotkeys are needed for normal use. To use your own house appearance, see
[custom captures](docs/CUSTOMIZATION.md).

## Settings

Edit `HomeSweetHome.ini` with the game closed.

- `Automatic=0` stops the house restoring itself. Use Ctrl+Shift+F8 instead.
- Under `[HomeSweetHome]`, set `EnableChapter1Activities=1` to enable the Chapter 1
  domestic activities and cutscenes at the restored house. The default is `0`,
  which leaves switching and regrouping to the game's normal free-roam rules.
  This setting replaces `PartnerRoutine`. It applies to the restored property
  in later chapters. A normal Chapter 1 playthrough keeps its story activities.

## Known issues

- Lucia's bed is experimental. The game only has Jason's sleep interaction for this
  house, so while you play Lucia the bed takes her own interaction from a shared bed
  elsewhere (`[LuciaBed]` in `HomeSweetHome.ini`). She can use it, but after switching
  from Lucia to Jason at the house, Jason can't use the bed. Loading a save as
  Jason should give it back, but that is untested. Set `Scene=0` to leave the bed
  as Jason's only.
- A save made at the house loads you in on the street nearby, not inside.
- Immersive mode can impose Chapter 1 switching and companion behavior, including
  Lucia's scripted taxi arrival. The existing **Head Out** guard still hides the
  option that crashed during later chapters.

## Update or uninstall

Close the game first. To update from v0.1.0, replace **HomeSweetHome.asi** and add
**HomeSweetHome.ini**. Replace **HomeSweetHome.early.ini** too if you want the finished
furniture. Keep your own if you made a custom capture.

To uninstall, remove **HomeSweetHome.asi**. Leave ViceHook.dll if other mods
use it. Removing the mod does not undo changes already saved by the game.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/H2VmPuv2kh) or [Fluxer](https://fluxer.gg/Z0qk4uIE) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

ViceHook by Ethan Aldrich and the NativeDB contributors.
[Licenses](THIRD_PARTY.md) · [Report a bug](https://github.com/sjackp/Home-Sweet-Home/issues)
