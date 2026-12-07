# Releasing

Nexus pulls updates for this addon from GitHub Releases, configured in
`src/entry.cpp`:

```cpp
Definition.Provider   = EUpdateProvider_GitHub;
Definition.UpdateLink = "https://github.com/Adler4me/GW2_SoundEffects";
```

`UpdateLink` must stay the bare repository URL — Nexus appends `/releases` to it.

## Steps

1. Bump `Definition.Version` in `src/entry.cpp` (e.g. `2026.10.23.1` → `2026.10.23.2`).
2. Build:

   ```bash
   "D:/VisualStudio/MSBuild/Current/Bin/MSBuild.exe" SoundEffects.sln -p:Configuration=Release -p:Platform=x64 -m
   ```

3. Commit and tag. The tag must be `v<Definition.Version>` (3 or 4 dot-separated
   numbers, optional leading `v`):

   ```bash
   git commit -am "Release 2026.10.23.2"
   git tag v2026.10.23.2
   git push origin feature/multi-file-bindings --tags
   ```

4. On GitHub, create a release from that tag and attach `bin/Release/SoundEffects.dll`
   as an asset. Any `.dll` asset name works; Nexus replaces the installed file in place.

## Rules Nexus enforces

- Tag version must be **strictly greater** than `Definition.Version` in the DLL, or
  no update is offered.
- The release must have a `.dll` asset, and the tag must parse as a version — tags
  like `release-1` or `1.0.0-beta` are silently skipped.
- Pre-releases are skipped unless the user enabled pre-releases in Nexus.
- The repository must be public; Nexus calls the unauthenticated GitHub API.

Whether the update installs automatically is the user's setting in Nexus
(addon update mode `Automatic`); other modes just mark it available.
