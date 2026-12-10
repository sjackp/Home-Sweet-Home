# Optional Americas Launcher Auto Mod Installer integration

`AmericasLauncher-HomeSweetHome.patch` adds a Home Sweet Home card to the Mods
page, with Install / Update, Check for updates, GitHub and Disable controls.
It targets **Community CNF-Larp only**, reads the latest release of
`sjackp/Home-Sweet-Home`, and selects the `-AmericasLauncher.zip` asset.

The installer verifies the three payload checksums, backs up changed mod files
and runner saves, preserves existing presets/shared ViceHook dependencies,
and disables older development plugins. It never installs the apartment mod.

Base: `isaac-btw/AmericasLauncher` commit
`ee51ca537dacfb8407347938adda1255c74ccbb5`.

```powershell
git apply C:\path\to\AmericasLauncher-HomeSweetHome.patch
dotnet build src\AmericasLauncher\AmericasLauncher.csproj -c Release
```

Validation performed: patch applies to the pinned source; patched XAML parses.
The full launcher was **not compiled or tested** here because the .NET SDK is
not installed. Maintainer review and a launcher build/runtime test are still
required. This patch has not been submitted upstream or installed over the
user's launcher. The ordinary Mods-folder installation works independently.

`MainWindow.HomeSweetHome.cs` is also included separately for review. The
partial class is automatically compiled by the launcher's SDK-style project
after the patch is applied. These added sources are MIT licensed; the combined
launcher remains subject to its upstream GPL-3.0 licensing.
