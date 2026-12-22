# Home Sweet Home 0.4.0

[**Download**](https://github.com/sjackp/Home-Sweet-Home/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/H2VmPuv2kh) · [Fluxer](https://fluxer.gg/Z0qk4uIE)

Get your Key Lento house back after the fire. The house restores itself when you load your save.

Works with GTA VI Xbox **1.0.2.1** on Windows. No ViceHook or VISE needed.

Compatible with Brian’s Boatworks & Marina 1.2.2 on Vodka.

Versions up to 0.4.0 are open source under the MIT license. The source of later versions won't be public.

## Install

1. In Vodka, turn on **Native mods** and click **Open folder** next to **Mods folder**. Close the game if it’s running.
2. If you’re updating, move the old `HomeSweetHome.asi` out of the mods folder.
3. Unzip the download. Copy `HomeSweetHome.dll`, `HomeSweetHome.ini` and `HomeSweetHome.early.ini` into the mods folder. Keep your old settings files if you changed them.
4. Start the game and visit Key Lento after the fire.

## Uninstall

Close the game and remove `HomeSweetHome.dll` from the mods folder. You can also remove the two Home Sweet Home settings files and `HomeSweetHome.log`.

## What’s new

Fixed compatibility with Brian’s Boatworks & Marina 1.2.2. Key Lento restores after the fire with both mods enabled, and Marina’s phone app still opens. Tested on Vodka.

## Controls

- **Ctrl+Shift+F8** toggles the mod near the house.
- **Ctrl+Shift+F11** turns it off until you restart the game.

You don’t need the shortcuts for normal play. To change how the house looks, see [custom captures](docs/CUSTOMIZATION.md).

## Settings

Close the game before editing `HomeSweetHome.ini`.

- Set `Automatic=0` to turn off automatic restoration. Use Ctrl+Shift+F8 to restore the house yourself.
- Set `EnableChapter1Activities=1` under `[HomeSweetHome]` to bring back Chapter 1 activities and cutscenes at the restored house. This can also bring back Chapter 1 character switching and Lucia’s taxi arrival.

## Known issues

- Only Jason has a bed prompt.
- A save made at the house loads you on the street nearby.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/H2VmPuv2kh) or [Fluxer](https://fluxer.gg/Z0qk4uIE) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

Includes adapted ViceHook SDK code and MinHook. Thanks to Ethan Aldrich, Tsuda Kageyu and the NativeDB contributors.
[Licenses](THIRD_PARTY.md) · [Report a bug](https://github.com/sjackp/Home-Sweet-Home/issues)
