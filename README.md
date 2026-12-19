# Home Sweet Home

[**Download**](https://github.com/sjackp/Home-Sweet-Home/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/H2VmPuv2kh) · [Fluxer](https://fluxer.gg/Z0qk4uIE)

Version 0.3.0 · [Changelog](CHANGELOG.md)

Restore the Key Lento house, inside and out, so you can use it again after it
burns down in the story. The mod turns on automatically when you load your save.

[Downloads](https://github.com/sjackp/Home-Sweet-Home/releases)

## Requirements

Windows, GTA VI Xbox **1.0.2.1** (build `1794606036`) and a larp runner with a built-in native DLL mod loader. No separate ViceHook or VISE installation is required.

Enable only one of the standalone Home Sweet Home and Brian's Marina builds per game session. Both use the same game timer hook.

## Install

1. Close the game and launcher. Back up your save and any custom Home Sweet Home INIs.
2. Open your larp profile's mods folder. In Americas Launcher, select **Mods**, choose your larp profile, then select **Open mods folder**.
3. If upgrading, move the old `HomeSweetHome.asi` outside the mods folder.
4. Extract the ZIP and copy `HomeSweetHome.dll`, `HomeSweetHome.ini` and `HomeSweetHome.early.ini` directly into the mods folder. Keep your existing INIs if you customized them.
5. Launch the game and visit Key Lento after the house fire in the story.

## Uninstall

Close the game and launcher. Remove `HomeSweetHome.dll` from the mods folder. You can also remove `HomeSweetHome.ini`, `HomeSweetHome.early.ini` and `HomeSweetHome.log` after backing up any settings you want to keep. Use a backed-up save if you need to roll back changes already written by the game.

## Controls

- **Ctrl+Shift+F8:** toggle restoration while near the house.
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

- Lucia has no bed prompt. The game only has Jason's sleep scene for this house.
- A save made at the house loads you in on the street nearby, not inside.
- Immersive mode can impose Chapter 1 switching and companion behavior, including
  Lucia's scripted taxi arrival. The existing **Head Out** guard still hides the
  option that crashed during later chapters.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/H2VmPuv2kh) or [Fluxer](https://fluxer.gg/Z0qk4uIE) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

Includes adapted ViceHook SDK code and MinHook. Thanks to Ethan Aldrich, Tsuda Kageyu and the NativeDB contributors.
[Licenses](THIRD_PARTY.md) · [Report a bug](https://github.com/sjackp/Home-Sweet-Home/issues)
