// SPDX-License-Identifier: MIT
// Optional integration for AmericasLauncher, which is distributed under GPL-3.0.
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text.Json;
using System.Windows;

namespace AmericasLauncher;

public partial class MainWindow
{
    private const string HshRepository = "sjackp/Home-Sweet-Home";
    private bool _hshBusy;
    private string HshModPath => Path.Combine(CnfCommunityModsPath, "HomeSweetHome.asi");
    private void RefreshHshPanel()
    {
        if (HshInstallButton == null) return;
        HshInstallButton.IsEnabled = !_hshBusy;
        HshCheckButton.IsEnabled = !_hshBusy;
        HshDisableButton.IsEnabled = !_hshBusy && File.Exists(HshModPath);
        HshStatusText.Text = _hshBusy ? "Working..." : File.Exists(HshModPath)
            ? "Installed for Larpcity (Community)." : "Not installed. Community runner only.";
    }
    private async Task<(string Tag, string Url)> HshLatest()
    {
        using var response = await NvidiaHttp.GetAsync($"https://api.github.com/repos/{HshRepository}/releases/latest");
        response.EnsureSuccessStatusCode();
        using var document = JsonDocument.Parse(await response.Content.ReadAsStringAsync());
        var release = document.RootElement;
        foreach (var asset in release.GetProperty("assets").EnumerateArray())
            if (JsonText(asset, "name").EndsWith("-AmericasLauncher.zip", StringComparison.OrdinalIgnoreCase))
                return (JsonText(release, "tag_name"), JsonText(asset, "browser_download_url"));
        throw new InvalidOperationException("No Americas Launcher package was found in the latest release.");
    }
    private async void HshCheck_Click(object sender, RoutedEventArgs e)
    {
        if (_hshBusy) return;
        _hshBusy = true; RefreshHshPanel();
        string status;
        try { status = "Latest Home Sweet Home release: " + (await HshLatest()).Tag; }
        catch (Exception ex) { status = ex.Message; }
        finally { _hshBusy = false; RefreshHshPanel(); }
        HshStatusText.Text = status;
    }
    private void HshGitHub_Click(object sender, RoutedEventArgs e) =>
        Process.Start(new ProcessStartInfo($"https://github.com/{HshRepository}") { UseShellExecute = true });
    private void HshDisable_Click(object sender, RoutedEventArgs e)
    {
        if (Process.GetProcessesByName("larp").Length != 0)
        { LocBox.Show("Close the game before disabling Home Sweet Home.", "Home Sweet Home"); return; }
        if (File.Exists(HshModPath)) File.Move(HshModPath, HshModPath + ".disabled." + DateTime.UtcNow.Ticks);
        RefreshHshPanel();
    }
    private async void HshInstall_Click(object sender, RoutedEventArgs e)
    {
        if (_hshBusy) return;
        _hshBusy = true; RefreshHshPanel();
        try
        {
            if (Process.GetProcessesByName("larp").Length != 0)
                throw new InvalidOperationException("Close the game before installing Home Sweet Home.");
            var mods = CnfCommunityModsPath;
            var runner = Directory.GetParent(mods)!.FullName;
            if (!File.Exists(Path.Combine(runner, "bin", "larp.exe")))
                throw new InvalidOperationException("Install the Community CNF-Larp runner first.");
            var release = await HshLatest();
            using var archive = new ZipArchive(new MemoryStream(await NvidiaHttp.GetByteArrayAsync(release.Url)));
            var manifestEntry = archive.GetEntry("manifest.json") ?? throw new InvalidDataException("Package manifest missing.");
            using var manifestStream = manifestEntry.Open();
            using var manifest = await JsonDocument.ParseAsync(manifestStream);
            if (JsonText(manifest.RootElement, "name") != "Home Sweet Home") throw new InvalidDataException("Unexpected package.");
            var payload = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
            foreach (var name in new[] { "HomeSweetHome.asi", "HomeSweetHome.early.ini", "ViceHook.dll" })
            {
                var entry = archive.GetEntry(name) ?? throw new InvalidDataException($"Missing {name}.");
                if (entry.Length > 32 * 1024 * 1024) throw new InvalidDataException("Package entry too large.");
                using var stream = entry.Open(); using var output = new MemoryStream(); await stream.CopyToAsync(output);
                var bytes = output.ToArray();
                var metadata = manifest.RootElement.GetProperty("files").EnumerateArray().Single(f => JsonText(f, "name") == name);
                if (!Convert.ToHexString(SHA256.HashData(bytes)).Equals(JsonText(metadata, "sha256"), StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException($"Checksum mismatch: {name}.");
                payload.Add(name, bytes);
            }
            if (Process.GetProcessesByName("larp").Length != 0) throw new InvalidOperationException("Game reopened; installation cancelled.");
            Directory.CreateDirectory(mods);
            var backup = Path.Combine(runner, "HomeSweetHome-backups", DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fffffff"));
            Directory.CreateDirectory(backup);
            var names = new[] { "HomeSweetHome.asi", "HomeSweetHome.early.ini", "ViceHook.dll", "HouseAccess.asi", "KeyLentoRestoration.asi" };
            var originals = new Dictionary<string, byte[]>();
            foreach (var name in names)
                if (File.Exists(Path.Combine(mods, name)))
                {
                    var bytes = File.ReadAllBytes(Path.Combine(mods, name)); originals[name] = bytes;
                    File.WriteAllBytes(Path.Combine(backup, name), bytes);
                    if (!SHA256.HashData(bytes).SequenceEqual(SHA256.HashData(File.ReadAllBytes(Path.Combine(backup, name)))))
                        throw new IOException("Backup verification failed.");
                }
            var data = Path.Combine(runner, "data");
            if (Directory.Exists(data)) foreach (var source in Directory.EnumerateFiles(data, "*", SearchOption.AllDirectories))
            {
                var destination = Path.Combine(backup, "data", Path.GetRelativePath(data, source));
                Directory.CreateDirectory(Path.GetDirectoryName(destination)!); File.Copy(source, destination);
                if (!SHA256.HashData(File.ReadAllBytes(source)).SequenceEqual(SHA256.HashData(File.ReadAllBytes(destination))))
                    throw new IOException("Save backup verification failed.");
            }
            var written = new List<string>(); var moved = new List<(string From, string To)>();
            try
            {
                if (Process.GetProcessesByName("larp").Length != 0) throw new InvalidOperationException("Game reopened; backup saved and install cancelled.");
                foreach (var item in payload)
                {
                    if (item.Key != "HomeSweetHome.asi" && File.Exists(Path.Combine(mods, item.Key))) continue;
                    var bytes = item.Value;
                    if (item.Key == "HomeSweetHome.early.ini")
                        foreach (var legacy in new[] { "KeyLentoRestoration.early.ini", "HouseAccess.early.ini" })
                            if (File.Exists(Path.Combine(mods, legacy))) { bytes = File.ReadAllBytes(Path.Combine(mods, legacy)); break; }
                    var path = Path.Combine(mods, item.Key); written.Add(item.Key); File.WriteAllBytes(path, bytes);
                    if (!SHA256.HashData(bytes).SequenceEqual(SHA256.HashData(File.ReadAllBytes(path)))) throw new IOException("Installed file verification failed.");
                }
                foreach (var name in new[] { "HouseAccess.asi", "KeyLentoRestoration.asi" })
                    if (File.Exists(Path.Combine(mods, name)))
                    {
                        var from = Path.Combine(mods, name); var to = from + ".disabled." + DateTime.UtcNow.Ticks;
                        File.Move(from, to); moved.Add((from, to));
                    }
            }
            catch
            {
                foreach (var item in moved) File.Move(item.To, item.From);
                foreach (var name in written)
                    if (originals.TryGetValue(name, out var bytes)) File.WriteAllBytes(Path.Combine(mods, name), bytes);
                    else File.Delete(Path.Combine(mods, name));
                throw;
            }
        }
        catch (Exception ex) { LocBox.Show(ex.Message, "Home Sweet Home", MessageBoxButton.OK, MessageBoxImage.Warning); }
        finally { _hshBusy = false; RefreshHshPanel(); }
    }
}
