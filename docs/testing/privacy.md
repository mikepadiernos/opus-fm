# Privacy and secret handling

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #474](https://img.shields.io/badge/issue-%23474-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/474)

Plasma Opus keeps passwords, access tokens and remote URLs in several
KDE and application-owned stores. This review records what the application
keeps, what settings backups omit and what remains deliberately private.

> [!IMPORTANT]
> Privacy filtering is heuristic for ordinary settings values and cannot
> prove that private text is absent. Backups are unencrypted archives:
> inspect and share them as private files.

## Method

1. Use `QTemporaryDir`, test-mode configuration and synthetic credentials.
2. Exercise settings backup and restore, workspace profiles, password-gated
   folders and remote locations.
3. Inspect stored configuration and backup archives for credential keys,
   URL user information, query parameters and session locations.
4. Record limitations instead of claiming that a pattern filter finds every
   secret.

## Protections

| Boundary | Protection | Tests |
| --- | --- | --- |
| Settings backup | Excludes custom commands, credentials and session or expanded-folder state; filters credential keys and value patterns | `settingsbackuptest` |
| Settings restore | Restores settings without replacing the current excluded session or credential state | `settingsbackuptest` |
| Workspace layouts | Removes URL user information and credential-like query parameters before saving workspace locations | `workspacecatalogtest` |
| Workspace IDs | Identifies locations from credential-free URLs and does not expose credentials in assignment IDs | `workspacecatalogtest` |
| Password-gated folders | Stores a verifier rather than the entered password and treats stored passwords as invalid | `foldergatestest` |
| Remote mounting | Keeps passwords out of command lines and locations where tests cover `rclone`, `rsync`, SSH and mount tools | Remote mount and sync test binaries |
| File encryption | Clears password fields after a run starts and passes passwords through private inputs or prompts | `fileencryptiondialogtest`, `fileencryptiontest` |
| Search history | Lets users disable remembered queries and clear saved search history | Search settings and UI tests |

## Findings

The review found the credential filtering expected by issue #474 already
present. Settings backup tests confirm that access-token keys,
user-information URLs and credential-like query values do not enter backups.
Workspace catalog tests confirm that an existing catalogue entry gains no
credentials and that credential-bearing URLs are normalized before storage.

No additional implementation finding was reproduced in the isolated review.
Heuristic filtering remains limited for private text stored under ordinary
key names or in saved queries.

## Residual risks

- Settings backups are not encrypted.
- Value filtering cannot recognize every arbitrary private value.
- Session and credentials excluded from backup restore are never silently
  recovered.
- Workspace profiles may contain ordinary paths or private names that are
  not credentials.
- Real logs, wallet contents and remote servers were not exercised.

## Reproducing

Run the focused tests from a headless development container:

```bash
tools/dev-container/run.sh ctest --test-dir build-container
--output-on-failure -R
'(settingsbackup|workspacecatalog|foldergate|fileencryption|rclone|remote)'
```

The test names use synthetic credentials and isolated configuration.
No test should read a real home folder, trash or wallet.

## Caveats

The [Settings backups](../CAVEATS.md#settings-backups) caveat records the
unencrypted archive and heuristic filtering limitations.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
