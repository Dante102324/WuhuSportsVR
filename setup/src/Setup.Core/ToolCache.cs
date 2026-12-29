using System.Security.Cryptography;

namespace WuhuSportsVR.Setup.Core;

public enum ToolState
{
    Missing,
    Verified,
    Corrupt,
}

public sealed record ToolCheckResult(ToolPin Pin, ToolState State, string Path, string? Detail = null);

/// <summary>Checks and downloads pinned tools into a local cache (default: .tools/setup, gitignored).</summary>
public sealed class ToolCache
{
    private readonly string _cacheDirectory;

    public ToolCache(string cacheDirectory)
    {
        if (string.IsNullOrWhiteSpace(cacheDirectory))
            throw new ArgumentException("Cache directory is empty.", nameof(cacheDirectory));
        _cacheDirectory = System.IO.Path.GetFullPath(cacheDirectory);
    }

    public string CacheDirectory => _cacheDirectory;

    public string PathFor(ToolPin pin)
    {
        var segments = new Uri(pin.Url).Segments;
        var fileName = Uri.UnescapeDataString(segments[^1]);
        if (string.IsNullOrEmpty(fileName))
            throw new InvalidDataException($"Pin '{pin.Id}' URL has no file name.");
        return System.IO.Path.Combine(_cacheDirectory, pin.Id, pin.Version, fileName);
    }

    public ToolCheckResult Check(ToolPin pin)
    {
        var path = PathFor(pin);
        if (!File.Exists(path))
            return new ToolCheckResult(pin, ToolState.Missing, path);

        var actual = HashFile(path);
        if (string.Equals(actual, pin.Sha256, StringComparison.OrdinalIgnoreCase))
            return new ToolCheckResult(pin, ToolState.Verified, path);

        return new ToolCheckResult(pin, ToolState.Corrupt, path,
            $"SHA-256 mismatch: expected {pin.Sha256}, found {actual}.");
    }

    /// <summary>Downloads a pinned tool if missing or corrupt and verifies size and SHA-256. A mismatched file is deleted.</summary>
    public async Task<ToolCheckResult> DownloadAsync(HttpClient http, ToolPin pin, CancellationToken cancellationToken = default)
    {
        var existing = Check(pin);
        if (existing.State == ToolState.Verified)
            return existing;

        var target = PathFor(pin);
        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(target)!);
        var part = target + ".part";

        using (var response = await http.GetAsync(pin.Url, HttpCompletionOption.ResponseHeadersRead, cancellationToken).ConfigureAwait(false))
        {
            response.EnsureSuccessStatusCode();
            await using var source = await response.Content.ReadAsStreamAsync(cancellationToken).ConfigureAwait(false);
            await using var destination = File.Create(part);
            await source.CopyToAsync(destination, cancellationToken).ConfigureAwait(false);
        }

        var size = new FileInfo(part).Length;
        if (size != pin.SizeBytes)
        {
            File.Delete(part);
            return new ToolCheckResult(pin, ToolState.Corrupt, target,
                $"Size mismatch: expected {pin.SizeBytes} bytes, downloaded {size} bytes. The file was deleted.");
        }

        var actual = HashFile(part);
        if (!string.Equals(actual, pin.Sha256, StringComparison.OrdinalIgnoreCase))
        {
            File.Delete(part);
            return new ToolCheckResult(pin, ToolState.Corrupt, target,
                $"SHA-256 mismatch: expected {pin.Sha256}, downloaded {actual}. The file was deleted.");
        }

        File.Move(part, target, overwrite: true);
        return new ToolCheckResult(pin, ToolState.Verified, target);
    }

    public static string HashFile(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();
    }
}
