using Avalonia;
using WuhuSportsVR.Setup.Core;

namespace WuhuSportsVR.Setup.App;

public static class Program
{
    [STAThread]
    public static int Main(string[] args)
    {
        if (args.Contains("--verify-tools"))
            return VerifyTools(args);

        BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
        return 0;
    }

    public static AppBuilder BuildAvaloniaApp() =>
        AppBuilder.Configure<App>().UsePlatformDetect().LogToTrace();

    // Headless check used by the PC agent and CI: no window, downloads and verifies every pin.
    private static int VerifyTools(string[] args)
    {
        var pinsPath = OptionValue(args, "--pins") ?? Path.Combine(AppContext.BaseDirectory, "pins", "tools.json");
        var cacheDir = OptionValue(args, "--cache") ?? Path.Combine(Environment.CurrentDirectory, ".tools", "setup");

        PinManifest manifest;
        try
        {
            manifest = PinManifest.Load(pinsPath);
        }
        catch (Exception ex) when (ex is IOException or InvalidDataException)
        {
            Console.Error.WriteLine("Pins could not be loaded: " + ex.Message);
            return 1;
        }

        var cache = new ToolCache(cacheDir);
        using var http = new HttpClient { Timeout = TimeSpan.FromMinutes(10) };
        http.DefaultRequestHeaders.UserAgent.ParseAdd("WuhuSportsVR-Setup/0.1");

        var failures = 0;
        foreach (var pin in manifest.Tools)
        {
            var result = cache.DownloadAsync(http, pin).GetAwaiter().GetResult();
            Console.WriteLine($"{pin.Id} {pin.Version}: {result.State} {result.Path}{(result.Detail is null ? string.Empty : " - " + result.Detail)}");
            if (result.State != ToolState.Verified)
                failures++;
        }

        return failures == 0 ? 0 : 2;
    }

    private static string? OptionValue(string[] args, string name)
    {
        var index = Array.IndexOf(args, name);
        return index >= 0 && index + 1 < args.Length ? args[index + 1] : null;
    }
}
