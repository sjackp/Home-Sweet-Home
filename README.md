# Home Sweet Home 0.4.2

[**Download**](https://github.com/sjackp/Home-Sweet-Home/releases/latest) · [Install](#install) · [Getting help](#getting-help) · [Discord](https://discord.gg/uFNfZY4MCX) · [Fluxer](https://fluxer.gg/YsZkVK3l)

Get your Key Lento house back after the fire. The house restores itself when you load your save.

Works with GTA VI Xbox **1.0.2.1** on Windows. No ViceHook or VISE needed.

Works alongside Brian’s Boatworks & Marina 1.2.3.

Versions up to 0.4.0 are open source under the MIT license. Later versions are all rights reserved, and their source won’t be public. If you’re a modder and want to use something from a later version, ask me on [Discord](https://discord.gg/uFNfZY4MCX). I’m usually happy to help if you credit and link the mod.

> [!WARNING]
> **Don’t just delete this mod.** Turn it off in the game, save, close the game, then delete it. If you skip this, the safehouse icon may stay on your map. [How to remove it](#uninstall)

## Install

1. In Vodka, turn on **Native mods** and click **Open folder** next to **Mods folder**. Close the game if it’s running.
2. If you’re updating, move the old `HomeSweetHome.asi` out of the mods folder.
3. Unzip the download. Copy `HomeSweetHome.dll`, `HomeSweetHome.ini` and `HomeSweetHome.early.ini` into the mods folder. Keep your old settings files if you changed them.
4. Start the game and visit Key Lento after the fire.

## Uninstall

**Don’t just delete the mod.** Turn it off in the game first, or the safehouse icon may stay on your map.

1. Load your save and press **Ctrl+Shift+F12**. Key Lento goes back to burned. Check that the icon is gone from your map.
2. Save the game. Don’t load another save first.
3. Close the game.
4. Delete `HomeSweetHome.dll` from your mods folder. You can also delete `HomeSweetHome.ini`, `HomeSweetHome.early.ini` and `HomeSweetHome.log`.

Next time you play, load the save you just made. Older saves made with the mod on may still show the icon.

The shortcut also turns off Checking Out if you have it. If you’re keeping that mod, it comes back the next time you load a save. You don’t need these steps to update the mod.

## What’s new

0.4.2: Fixed the mod not starting on larp-more-better 0.9. To update from 0.4.1, close the game and replace `HomeSweetHome.dll`.

0.4.1: Fixed Key Lento sometimes staying burned when other mods were installed too. It can now start alongside Checking Out, Glove Compartment and Too Much Baggage. Tested on Vodka 0.9.0, larp-more-better 0.8.1 and LarpCity v1.4-rc.2. To update from 0.4.0, close the game and replace `HomeSweetHome.dll`.

## Controls

- **Ctrl+Shift+F8** toggles the mod near the house.
- **Ctrl+Shift+F12** turns it off until you restart the game. It also turns off Checking Out if you have it.

You don’t need the shortcuts for normal play. To change how the house looks, see [custom captures](docs/CUSTOMIZATION.md).

## Settings

Close the game before editing `HomeSweetHome.ini`.

- Set `Automatic=0` to turn off automatic restoration. Use Ctrl+Shift+F8 to restore the house yourself.
- Set `EnableChapter1Activities=1` under `[HomeSweetHome]` to bring back Chapter 1 activities and cutscenes at the restored house. This can also bring back Chapter 1 character switching and Lucia’s taxi arrival.

## Known issues

- Only Jason has a bed prompt.
- A save made at the house loads you on the street nearby.
- Homestead can restore Key Lento too. I haven’t tested the two mods together.

## Getting help

For questions, bug reports or ideas, join the community on [Discord](https://discord.gg/uFNfZY4MCX) or [Fluxer](https://fluxer.gg/YsZkVK3l) and start a post in **#feedback**. Use one post per bug or idea.

## Credits

Includes adapted ViceHook SDK code and MinHook. Thanks to Ethan Aldrich, Tsuda Kageyu and the NativeDB contributors.
[Licenses](THIRD_PARTY.md) · [Report a bug](https://github.com/sjackp/Home-Sweet-Home/issues)
