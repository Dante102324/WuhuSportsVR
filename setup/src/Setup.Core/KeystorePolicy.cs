namespace WuhuSportsVR.Setup.Core;

/// <summary>APK signing inputs. Secrets stay in memory and in the gitignored local/ folder.</summary>
public sealed record KeystoreSettings(string Path, string Alias, string StorePassword, string KeyPassword);

public static class KeystorePolicy
{
    private static readonly string[] AllowedExtensions = { ".jks", ".keystore" };

    public static IReadOnlyList<string> Validate(KeystoreSettings settings, string repoRoot)
    {
        var problems = new List<string>();
        var path = settings.Path?.Trim() ?? string.Empty;

        if (path.Length == 0)
        {
            problems.Add("Keystore path is not set.");
        }
        else
        {
            string full;
            try
            {
                full = System.IO.Path.GetFullPath(path);
            }
            catch (Exception ex) when (ex is ArgumentException or NotSupportedException or PathTooLongException)
            {
                problems.Add("Keystore path is not valid: " + ex.Message);
                return problems;
            }

            if (!File.Exists(full))
                problems.Add("Keystore file does not exist.");
            else if (new FileInfo(full).Length == 0)
                problems.Add("Keystore file is empty.");
            if (Array.IndexOf(AllowedExtensions, System.IO.Path.GetExtension(full).ToLowerInvariant()) < 0)
                problems.Add("Keystore file must end in .jks or .keystore.");
            if (IsInside(full, repoRoot))
                problems.Add("Keystore must stay outside the repository so it is never committed.");
        }

        if (string.IsNullOrWhiteSpace(settings.Alias))
            problems.Add("Key alias is not set.");
        if (string.IsNullOrEmpty(settings.StorePassword))
            problems.Add("Store password is not set.");
        if (string.IsNullOrEmpty(settings.KeyPassword))
            problems.Add("Key password is not set.");

        if (HasLineBreak(settings.Alias) || HasLineBreak(settings.StorePassword) || HasLineBreak(settings.KeyPassword))
            problems.Add("Signing values must not contain line breaks.");

        return problems;
    }

    public static bool IsInside(string path, string directory)
    {
        var root = System.IO.Path.GetFullPath(directory);
        if (!root.EndsWith(System.IO.Path.DirectorySeparatorChar))
            root += System.IO.Path.DirectorySeparatorChar;
        return System.IO.Path.GetFullPath(path).StartsWith(root, StringComparison.OrdinalIgnoreCase);
    }

    /// <summary>Android keystore.properties text (storeFile, storePassword, keyAlias, keyPassword).</summary>
    public static string BuildProperties(KeystoreSettings settings)
    {
        if (HasLineBreak(settings.Path) || HasLineBreak(settings.Alias) ||
            HasLineBreak(settings.StorePassword) || HasLineBreak(settings.KeyPassword))
            throw new ArgumentException("Signing values must not contain line breaks.", nameof(settings));

        return "storeFile=" + settings.Path.Trim() + "\n" +
               "storePassword=" + settings.StorePassword + "\n" +
               "keyAlias=" + settings.Alias.Trim() + "\n" +
               "keyPassword=" + settings.KeyPassword + "\n";
    }

    /// <summary>Where the builder writes the properties file: local/android/keystore.properties (gitignored via local/).</summary>
    public static string LocalPropertiesPath(string repoRoot) =>
        System.IO.Path.Combine(System.IO.Path.GetFullPath(repoRoot), "local", "android", "keystore.properties");

    public static string WriteLocalProperties(KeystoreSettings settings, string repoRoot)
    {
        var problems = Validate(settings, repoRoot);
        if (problems.Count > 0)
            throw new InvalidOperationException(string.Join(" ", problems));

        var target = LocalPropertiesPath(repoRoot);
        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(target)!);
        File.WriteAllText(target, BuildProperties(settings));
        return target;
    }

    private static bool HasLineBreak(string? value) =>
        value is not null && (value.Contains('\n') || value.Contains('\r'));
}
