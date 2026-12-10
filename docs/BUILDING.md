# Building

With Zig 0.17.1 installed:

```powershell
.\Build.ps1 -ZigPath "C:\Tools\zig\zig.exe" -Test
```

The ViceHook 0.3.2 SDK is included under `third_party/vicehook`. The output is
`build/HomeSweetHome.asi`. Tests do not launch the game.

To make the drag-and-drop ZIP, pass the unmodified ViceHook 0.3.2 runtime:

```powershell
.\Package.ps1 -ViceHookPath "C:\Tools\ViceHook\ViceHook.dll"
```
