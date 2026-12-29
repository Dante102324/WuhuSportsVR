using WuhuSportsVR.Setup.Core;
using Xunit;

namespace WuhuSportsVR.Setup.Core.Tests;

public class KeystorePolicyTests : IDisposable
{
    private readonly string _tempDir = Path.Combine(Path.GetTempPath(), "wuhu-keystore-tests-" + Guid.NewGuid().ToString("N"));
    private readonly string _repoDir;
    private readonly string _keystorePath;

    public KeystorePolicyTests()
    {
        _repoDir = Path.Combine(_tempDir, "repo");
        Directory.CreateDirectory(_repoDir);
        _keystorePath = Path.Combine(_tempDir, "release.jks");
        File.WriteAllBytes(_keystorePath, new byte[] { 1, 2, 3, 4 });
    }

    public void Dispose()
    {
        if (Directory.Exists(_tempDir))
            Directory.Delete(_tempDir, recursive: true);
    }

    private KeystoreSettings Valid() => new(_keystorePath, "release", "store-secret", "key-secret");

    [Fact]
    public void AcceptsValidKeystoreOutsideRepo()
    {
        Assert.Empty(KeystorePolicy.Validate(Valid(), _repoDir));
    }

    [Fact]
    public void RejectsMissingPath()
    {
        var problems = KeystorePolicy.Validate(Valid() with { Path = "" }, _repoDir);
        Assert.Contains(problems, p => p.Contains("not set"));
    }

    [Fact]
    public void RejectsMissingFile()
    {
        var problems = KeystorePolicy.Validate(Valid() with { Path = Path.Combine(_tempDir, "nope.jks") }, _repoDir);
        Assert.Contains(problems, p => p.Contains("does not exist"));
    }

    [Fact]
    public void RejectsEmptyFile()
    {
        var empty = Path.Combine(_tempDir, "empty.keystore");
        File.WriteAllBytes(empty, Array.Empty<byte>());
        var problems = KeystorePolicy.Validate(Valid() with { Path = empty }, _repoDir);
        Assert.Contains(problems, p => p.Contains("is empty"));
    }

    [Fact]
    public void RejectsWrongExtension()
    {
        var wrong = Path.Combine(_tempDir, "release.txt");
        File.WriteAllBytes(wrong, new byte[] { 1 });
        var problems = KeystorePolicy.Validate(Valid() with { Path = wrong }, _repoDir);
        Assert.Contains(problems, p => p.Contains(".jks or .keystore"));
    }

    [Fact]
    public void RejectsKeystoreInsideRepo()
    {
        var inside = Path.Combine(_repoDir, "release.jks");
        File.WriteAllBytes(inside, new byte[] { 1, 2 });
        var problems = KeystorePolicy.Validate(Valid() with { Path = inside }, _repoDir);
        Assert.Contains(problems, p => p.Contains("outside the repository"));
    }

    [Fact]
    public void RejectsMissingSigningFields()
    {
        var problems = KeystorePolicy.Validate(new KeystoreSettings(_keystorePath, "", "", ""), _repoDir);
        Assert.Contains(problems, p => p.Contains("Key alias"));
        Assert.Contains(problems, p => p.Contains("Store password"));
        Assert.Contains(problems, p => p.Contains("Key password"));
    }

    [Fact]
    public void RejectsLineBreaks()
    {
        var problems = KeystorePolicy.Validate(Valid() with { Alias = "release\nstoreFile=evil" }, _repoDir);
        Assert.Contains(problems, p => p.Contains("line breaks"));
        Assert.Throws<ArgumentException>(() => KeystorePolicy.BuildProperties(Valid() with { StorePassword = "a\nb" }));
    }

    [Fact]
    public void BuildsAndroidProperties()
    {
        var text = KeystorePolicy.BuildProperties(Valid());
        Assert.Equal(
            "storeFile=" + _keystorePath + "\nstorePassword=store-secret\nkeyAlias=release\nkeyPassword=key-secret\n",
            text);
    }

    [Fact]
    public void WritesPropertiesOnlyUnderLocal()
    {
        var target = KeystorePolicy.WriteLocalProperties(Valid(), _repoDir);

        Assert.Equal(Path.Combine(_repoDir, "local", "android", "keystore.properties"), target);
        Assert.True(File.Exists(target));
        Assert.Contains("keyAlias=release", File.ReadAllText(target));
    }

    [Fact]
    public void WriteRefusesInvalidSettings()
    {
        Assert.Throws<InvalidOperationException>(() =>
            KeystorePolicy.WriteLocalProperties(Valid() with { Alias = "" }, _repoDir));
        Assert.False(Directory.Exists(Path.Combine(_repoDir, "local")));
    }
}
