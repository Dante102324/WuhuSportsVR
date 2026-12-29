using System.Text;
using WuhuSportsVR.Setup.Core;
using Xunit;

namespace WuhuSportsVR.Setup.Core.Tests;

public class PinManifestTests
{
    private const string ValidHash = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";

    private static string Manifest(string tools) => "{\"schemaVersion\": 1, \"tools\": [" + tools + "]}";

    private static string Entry(string id = "dtk", string sha = ValidHash, string url = "https://example.com/tool.exe", string extra = "") =>
        $"{{\"id\": \"{id}\", \"name\": \"Tool\", \"version\": \"1.0\", \"url\": \"{url}\", \"sha256\": \"{sha}\", \"sizeBytes\": 10, \"license\": \"MIT\", \"role\": \"Test\"{extra}}}";

    private static PinManifest LoadText(string json)
    {
        using var stream = new MemoryStream(Encoding.UTF8.GetBytes(json));
        return PinManifest.Load(stream);
    }

    [Fact]
    public void LoadsValidManifest()
    {
        var manifest = LoadText(Manifest(Entry()));

        var pin = Assert.Single(manifest.Tools);
        Assert.Equal("dtk", pin.Id);
        Assert.Equal(ValidHash, pin.Sha256);
        Assert.Equal(10, pin.SizeBytes);
    }

    [Fact]
    public void LoadsRepositoryPins()
    {
        var path = FindRepoFile(Path.Combine("setup", "pins", "tools.json"));
        var manifest = PinManifest.Load(path);

        Assert.Contains(manifest.Tools, pin => pin.Id == "dtk" && pin.Version == "1.9.1");
    }

    [Fact]
    public void RejectsWrongSchemaVersion()
    {
        var json = Manifest(Entry()).Replace("\"schemaVersion\": 1", "\"schemaVersion\": 2");
        Assert.Throws<InvalidDataException>(() => LoadText(json));
    }

    [Fact]
    public void RejectsMissingToolsArray()
    {
        Assert.Throws<InvalidDataException>(() => LoadText("{\"schemaVersion\": 1}"));
    }

    [Fact]
    public void RejectsDuplicateId()
    {
        var json = Manifest(Entry() + "," + Entry());
        Assert.Throws<InvalidDataException>(() => LoadText(json));
    }

    [Fact]
    public void RejectsBadSha256()
    {
        Assert.Throws<InvalidDataException>(() => LoadText(Manifest(Entry(sha: "abc"))));
        Assert.Throws<InvalidDataException>(() => LoadText(Manifest(Entry(sha: ValidHash.ToUpperInvariant()))));
    }

    [Fact]
    public void RejectsNonHttpsUrl()
    {
        Assert.Throws<InvalidDataException>(() => LoadText(Manifest(Entry(url: "http://example.com/tool.exe"))));
    }

    [Fact]
    public void RejectsInvalidJson()
    {
        Assert.Throws<InvalidDataException>(() => LoadText("not json"));
    }

    [Fact]
    public void RejectsZeroSize()
    {
        var json = Manifest(Entry()).Replace("\"sizeBytes\": 10", "\"sizeBytes\": 0");
        Assert.Throws<InvalidDataException>(() => LoadText(json));
    }

    private static string FindRepoFile(string relative)
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        while (dir is not null)
        {
            var candidate = Path.Combine(dir.FullName, relative);
            if (File.Exists(candidate))
                return candidate;
            dir = dir.Parent;
        }
        throw new FileNotFoundException("Repository file not found: " + relative);
    }
}
