# Home Sweet Home

**v0.1.0 — Key Lento house restoration for GTA VI story mode**

[Download v0.1.0](https://github.com/sjackp/Home-Sweet-Home/releases/tag/v0.1.0)
· [Report a bug](https://github.com/sjackp/Home-Sweet-Home/issues)

Bring the Key Lento house back after the story leaves it burned down. Home
Sweet Home restores the included interior and exterior reference preset,
including furnishings, roof, fence and stairs, and requests safehouse access.
It activates automatically after loading your save and stays enabled when
you travel away. There are no in-game popups.

## Compatibility

| Component | Supported/tested setup |
| --- | --- |
| Game | Xbox Series build 1.0.2.1, build ID `1794606036` |
| Platform | Windows x64 |
| Launcher | Americas Launcher |
| Runner | **Larpcity (Community) / Community CNF-Larp**, tested with LarpCity 1.3.0 |
| Dependency | ViceHook 0.3.2, included in the full release package |

Other game builds and runners, including Original CNF, Darner, VIctory and
Larp-AMD, are **not validated for this release**. The mod disables itself on
an unsupported game build. It does not require editing any original game file.

## Install through Americas Launcher's Mods page

1. Close the game.
2. Download **`HomeSweetHome-v0.1.0-AmericasLauncher.zip`** from this repository's
   **Releases** page. GitHub's automatic **Source code** ZIP is not the playable mod.
3. Extract the download into a temporary folder.
4. In Americas Launcher, open **Mods → Larpcity (Community) Mods Folder →
   Open mods folder**. Use the Community folder, not Original CNF.
5. Double-click **`Install.bat`** in the extracted download. It targets the
   normal Community folder and backs up the files it changes plus runner save
   data. For a relocated runner, use the PowerShell command below with the
   exact folder opened by the launcher.
6. Launch through Americas Launcher, load your story save and visit the house.
   No activation hotkey or reference capture is needed.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1 -ModsPath "D:\YourRunner\mods"
```

The default folder is `%LOCALAPPDATA%\CNF-Larp-Community\mods`. The installed
mod files are `HomeSweetHome.asi` and `HomeSweetHome.early.ini`, beside
`ViceHook.dll`. The installer preserves an existing ViceHook dependency and
an existing house preset. It disables older `HouseAccess.asi` and
`KeyLentoRestoration.asi` copies to prevent two versions running together.

**About the Auto Mod Installer cards:** the launcher's current built-in list
is maintained in its own source. This release works through the Mods folder;
it does not automatically add a Home Sweet Home card. A separate integration
patch is provided in `integration/americas-launcher` for maintainer review.

## What works and what is still unfinished

- The restored interior/exterior and Jason's house facilities have been tested
  during development, including bed, stash, wardrobe, shower and fridge.
- The bundled preset determines the renovation and furniture state. It is
  a reference appearance, not a renovation-reset or rebuild system.
- **Lucia's bed and stash remain unresolved.** Do not install expecting those
  two interactions to work for her.
- Boobie's apartment and boat spawning are not included.
- The final v0.1.0 rename/package has offline regression coverage; a fresh
  end-to-end installation and gameplay check of this exact package is pending.

Use a backed-up save. The mod does not directly edit save files, but normal
game saves can retain runtime ownership changes. Uninstalling files or using
the rollback hotkey does not undo a save already written by the game.

## Optional controls

All keys below require **Ctrl+Shift**. Normal use needs no hotkeys.

| Key | Action |
| --- | --- |
| F8 | Toggle restoration while near the house |
| F11 | Request session rollback and keep restoration off for this session |
| F6 | Capture a custom reference while inside the early house, with restoration off |

Capture and rollback status is written to `ViceHook.log` rather than shown
in popups. F11 is a best-effort runtime rollback, not a save-file restore.
For custom capture instructions, see [Customization](docs/CUSTOMIZATION.md).

## Updating and uninstalling

Close the game before either operation.

- **Update:** download a newer full ZIP and run its installer. It backs up
  the current mod and keeps your existing `HomeSweetHome.early.ini` preset.
- **Uninstall:** move `HomeSweetHome.asi` out of the runner's `mods` folder,
  or rename it to `HomeSweetHome.asi.disabled`. Keep your INI if you want to
  reinstall later. Leave `ViceHook.dll` if any other mod uses it.
- Installer backups are in `HomeSweetHome-backups` beside the runner's `mods`
  folder. Restore a backed-up save separately if you need to undo saved state.

## Troubleshooting and bug reports

Check `ViceHook.log` in the Community Mods folder. Confirm it says
`HomeSweetHome.asi` was loaded and that the house preset passed validation.
Remove/disable older Home Sweet Home development plugins before testing.

Report the runner/version, game build, loaded story chapter, controlled
character, steps to reproduce, and relevant log lines in this repository's
Issues. Review logs for personal paths before sharing them.

## Building from source

The source is independent of the apartment experiment. The ViceHook 0.3.2
SDK is included with its notices. With Zig 0.17.1 available:

```powershell
.\Build.ps1 -ZigPath "C:\Tools\zig\zig.exe" -Test
```

The output is `build\HomeSweetHome.asi`. Tests run against local simulated
natives; they do not launch the game. `Package.ps1` creates the full install
ZIP when given an unmodified ViceHook 0.3.2 runtime DLL.

## Credits and license

Home Sweet Home contributors; ViceHook by Ethan Aldrich; NativeDB contributors.
See [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md).
This is an independent community mod, not an official Rockstar Games product.
