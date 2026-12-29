using System.Text.Json;
using System.Text.RegularExpressions;

namespace WuhuSportsVR.Setup.Core;

/// <summary>Loads and validates the pinned tool list (setup/pins/tools.json).</summary>
public sealed class PinManifest
{
    public const int SupportedSchemaVersion = 1;

    private static readonly Regex IdPattern = new("^[a-z0-9][a-z0-9._-]*$", RegexOptions.CultureInvariant);
    private static readonly Regex Sha256Pattern = new("^[0-9a-f]{64}$", RegexOptions.CultureInvariant);

    public IReadOnlyList<ToolPin> Tools { get; }

    public PinManifest(IReadOnlyList<ToolPin> tools) => Tools = tools;

    public static PinManifest Load(string path)
    {
        using var stream = File.OpenRead(path);
        return Load(stream);
    }

    public static PinManifest Load(Stream stream)
    {
        JsonDocument doc;
        try
        {
            doc = JsonDocument.Parse(stream, new JsonDocumentOptions
            {
                AllowTrailingCommas = true,
                CommentHandling = JsonCommentHandling.Skip,
            });
        }
        catch (JsonException ex)
        {
            throw new InvalidDataException("Pin manifest is not valid JSON: " + ex.Message, ex);
        }

        using (doc)
        {
            var root = doc.RootElement;
            if (root.ValueKind != JsonValueKind.Object)
                throw new InvalidDataException("Pin manifest must be a JSON object.");
            if (!root.TryGetProperty("schemaVersion", out var version) || version.ValueKind != JsonValueKind.Number ||
                !version.TryGetInt32(out var schemaVersion) || schemaVersion != SupportedSchemaVersion)
                throw new InvalidDataException($"Pin manifest must have schemaVersion {SupportedSchemaVersion}.");
            if (!root.TryGetProperty("tools", out var tools) || tools.ValueKind != JsonValueKind.Array)
                throw new InvalidDataException("Pin manifest must have a 'tools' array.");

            var pins = new List<ToolPin>();
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            var index = 0;
            foreach (var item in tools.EnumerateArray())
            {
                var where = $"tools[{index}]";
                if (item.ValueKind != JsonValueKind.Object)
                    throw new InvalidDataException($"{where} must be an object.");

                string? Text(string field)
                {
                    if (!item.TryGetProperty(field, out var value) || value.ValueKind != JsonValueKind.String)
                        return null;
                    return value.GetString()?.Trim();
                }

                string Required(string field)
                {
                    var value = Text(field);
                    if (string.IsNullOrEmpty(value))
                        throw new InvalidDataException($"{where}.{field} must be a non-empty string.");
                    return value;
                }

                var id = Required("id");
                if (!IdPattern.IsMatch(id))
                    throw new InvalidDataException($"{where}.id must match [a-z0-9][a-z0-9._-]*.");
                if (!seen.Add(id))
                    throw new InvalidDataException($"{where}.id '{id}' is listed twice.");

                var name = Required("name");
                var toolVersion = Required("version");
                var role = Required("role");
                var license = Required("license");

                var urlText = Required("url");
                if (!Uri.TryCreate(urlText, UriKind.Absolute, out var url) || url.Scheme != Uri.UriSchemeHttps)
                    throw new InvalidDataException($"{where}.url must be an absolute https URL.");

                var sha256 = Required("sha256");
                if (!Sha256Pattern.IsMatch(sha256))
                    throw new InvalidDataException($"{where}.sha256 must be 64 lowercase hex characters.");

                if (!item.TryGetProperty("sizeBytes", out var size) || size.ValueKind != JsonValueKind.Number ||
                    !size.TryGetInt64(out var sizeBytes) || sizeBytes <= 0)
                    throw new InvalidDataException($"{where}.sizeBytes must be a positive integer.");

                pins.Add(new ToolPin(id, name, toolVersion, urlText, sha256, sizeBytes, license, role));
                index++;
            }

            return new PinManifest(pins);
        }
    }
}
