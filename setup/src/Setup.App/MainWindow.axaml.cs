using Avalonia.Controls;
using Avalonia.Interactivity;
using WuhuSportsVR.Setup.Core;

namespace WuhuSportsVR.Setup.App;

public partial class MainWindow : Window
{
    private readonly PinManifest? _manifest;
    private readonly ToolCache _cache;
    private readonly string _repoRoot;

    public MainWindow()
    {
        InitializeComponent();

        _repoRoot = FindRepoRoot();
        _cache = new ToolCache(Path.Combine(_repoRoot, ".tools", "setup"));

        var pinsPath = Path.Combine(AppContext.BaseDirectory, "pins", "tools.json");
        try
        {
            _manifest = PinManifest.Load(pinsPath);
            Log($"Loaded {_manifest.Tools.Count} pinned tool(s) from pins/tools.json.");
        }
        catch (Exception ex) when (ex is IOException or InvalidDataException)
        {
            Log("Pins could not be loaded: " + ex.Message);
        }

        RefreshToolList();
    }

    private void OnCheckTools(object? sender, RoutedEventArgs e) => RefreshToolList();

    private async void OnDownloadTools(object? sender, RoutedEventArgs e)
    {
        if (_manifest is null)
            return;

        DownloadToolsButton.IsEnabled = false;
        try
        {
            using var http = new HttpClient { Timeout = TimeSpan.FromMinutes(10) };
            http.DefaultRequestHeaders.UserAgent.ParseAdd("WuhuSportsVR-Setup/0.1");

            foreach (var pin in _manifest.Tools)
            {
                Log($"Downloading {pin.Name} {pin.Version}...");
                var result = await _cache.DownloadAsync(http, pin);
                Log($"{pin.Id}: {result.State}{(result.Detail is null ? string.Empty : " - " + result.Detail)}");
            }
        }
        catch (Exception ex) when (ex is HttpRequestException or IOException or TaskCanceledException)
        {
            Log("Download failed: " + ex.Message);
        }
        finally
        {
            DownloadToolsButton.IsEnabled = true;
            RefreshToolList();
        }
    }

    private void OnValidateKeystore(object? sender, RoutedEventArgs e)
    {
        var problems = KeystorePolicy.Validate(ReadKeystore(), _repoRoot);
        if (problems.Count == 0)
            Log("Keystore settings are valid.");
        else
            foreach (var problem in problems)
                Log("Keystore: " + problem);
    }

    private void OnWriteKeystore(object? sender, RoutedEventArgs e)
    {
        try
        {
            var target = KeystorePolicy.WriteLocalProperties(ReadKeystore(), _repoRoot);
            Log("Wrote signing properties to " + Path.GetRelativePath(_repoRoot, target) + " (gitignored).");
        }
        catch (InvalidOperationException ex)
        {
            Log("Keystore not written: " + ex.Message);
        }
    }

    private KeystoreSettings ReadKeystore() => new(
        KeystorePathBox.Text ?? string.Empty,
        AliasBox.Text ?? string.Empty,
        StorePasswordBox.Text ?? string.Empty,
        KeyPasswordBox.Text ?? string.Empty);

    private void RefreshToolList()
    {
        ToolList.Items.Clear();
        if (_manifest is null)
            return;

        foreach (var pin in _manifest.Tools)
        {
            var result = _cache.Check(pin);
            ToolList.Items.Add($"{pin.Name} {pin.Version} [{pin.License}] - {result.State}");
        }
    }

    private void Log(string message) =>
        LogBox.Text = string.IsNullOrEmpty(LogBox.Text) ? message : LogBox.Text + "\n" + message;

    private static string FindRepoRoot()
    {
        var dir = new DirectoryInfo(Environment.CurrentDirectory);
        while (dir is not null)
        {
            if (Directory.Exists(Path.Combine(dir.FullName, ".git")))
                return dir.FullName;
            dir = dir.Parent;
        }
        return Environment.CurrentDirectory;
    }
}
