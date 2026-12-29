namespace WuhuSportsVR.Setup.Core;

/// <summary>One download pinned by URL and SHA-256. No hash is computed at run time.</summary>
public sealed record ToolPin(
    string Id,
    string Name,
    string Version,
    string Url,
    string Sha256,
    long SizeBytes,
    string License,
    string Role);
