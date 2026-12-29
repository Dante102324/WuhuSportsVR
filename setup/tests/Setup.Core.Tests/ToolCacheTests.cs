using System.Net;
using System.Security.Cryptography;
using WuhuSportsVR.Setup.Core;
using Xunit;

namespace WuhuSportsVR.Setup.Core.Tests;

public class ToolCacheTests : IDisposable
{
    private readonly string _tempDir = Path.Combine(Path.GetTempPath(), "wuhu-setup-tests-" + Guid.NewGuid().ToString("N"));

    public void Dispose()
    {
        if (Directory.Exists(_tempDir))
            Directory.Delete(_tempDir, recursive: true);
    }

    private static byte[] Payload => "hello wuhu"u8.ToArray();

    private static ToolPin PinFor(byte[] payload) => new(
        "dtk",
        "dtk",
        "1.9.1",
        "https://example.com/releases/v1.9.1/tool.exe",
        Convert.ToHexString(SHA256.HashData(payload)).ToLowerInvariant(),
        payload.Length,
        "MIT",
        "Test");

    [Fact]
    public void PathUsesIdVersionAndFileName()
    {
        var cache = new ToolCache(_tempDir);
        var path = cache.PathFor(PinFor(Payload));
        Assert.Equal(Path.Combine(Path.GetFullPath(_tempDir), "dtk", "1.9.1", "tool.exe"), path);
    }

    [Fact]
    public void CheckReportsMissing()
    {
        var cache = new ToolCache(_tempDir);
        var result = cache.Check(PinFor(Payload));
        Assert.Equal(ToolState.Missing, result.State);
    }

    [Fact]
    public async Task DownloadVerifiesAndCaches()
    {
        var cache = new ToolCache(_tempDir);
        var pin = PinFor(Payload);
        using var http = new HttpClient(new StubHandler(Payload));

        var first = await cache.DownloadAsync(http, pin);
        Assert.Equal(ToolState.Verified, first.State);
        Assert.True(File.Exists(first.Path));
        Assert.False(File.Exists(first.Path + ".part"));

        var second = await cache.DownloadAsync(http, pin);
        Assert.Equal(ToolState.Verified, second.State);
    }

    [Fact]
    public async Task DownloadRejectsHashMismatchAndDeletesFile()
    {
        var cache = new ToolCache(_tempDir);
        var real = PinFor(Payload);
        var wrong = real with { Sha256 = new string('0', 64) };
        using var http = new HttpClient(new StubHandler(Payload));

        var result = await cache.DownloadAsync(http, wrong);
        Assert.Equal(ToolState.Corrupt, result.State);
        Assert.Contains("SHA-256 mismatch", result.Detail);
        Assert.False(File.Exists(result.Path));
        Assert.False(File.Exists(result.Path + ".part"));
    }

    [Fact]
    public async Task DownloadRejectsSizeMismatchAndDeletesFile()
    {
        var cache = new ToolCache(_tempDir);
        var wrong = PinFor(Payload) with { SizeBytes = Payload.Length + 1 };
        using var http = new HttpClient(new StubHandler(Payload));

        var result = await cache.DownloadAsync(http, wrong);
        Assert.Equal(ToolState.Corrupt, result.State);
        Assert.Contains("Size mismatch", result.Detail);
        Assert.False(File.Exists(result.Path + ".part"));
    }

    [Fact]
    public void CheckReportsCorruptForChangedFile()
    {
        var cache = new ToolCache(_tempDir);
        var pin = PinFor(Payload);
        var path = cache.PathFor(pin);
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllBytes(path, "tampered"u8.ToArray());

        var result = cache.Check(pin);
        Assert.Equal(ToolState.Corrupt, result.State);
        Assert.Contains("SHA-256 mismatch", result.Detail);
    }

    private sealed class StubHandler(byte[] body) : HttpMessageHandler
    {
        protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage request, CancellationToken cancellationToken) =>
            Task.FromResult(new HttpResponseMessage(HttpStatusCode.OK) { Content = new ByteArrayContent(body) });
    }
}
