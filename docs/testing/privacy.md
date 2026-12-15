# Privacy and secret handling

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #474](https://img.shields.io/badge/issue-%23474-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/474)

This preliminary inventory links existing tests for settings backups,
workspace locations and remote credentials. It does not establish that
privacy and secret handling have been reviewed across all of issue #474.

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
| Session tabs | Removes URL user information, fragments and credential-like query parameters before saving or restoring tab locations | `sessiontest` |
| Workspace IDs | Identifies locations from credential-free URLs and does not expose credentials in assignment IDs | `workspacecatalogtest` |
| Password-gated folders | Stores a verifier rather than the entered password and treats stored passwords as invalid | `foldergatestest` |
| Remote mounting | Keeps passwords out of command lines and locations where tests cover `rclone`, `rsync`, SSH and mount tools | Remote mount and sync test binaries |
| File encryption | Clears password fields after a run starts and passes passwords through private inputs or prompts | `fileencryptiondialogtest`, `fileencryptiontest` |
| Search history | Lets users disable remembered queries and clear saved search history | Search settings and UI tests |

## Findings

The existing settings backup tests assert that access-token keys and
user-information URLs are excluded, and that exported workspace profiles
exclude the tested credential-bearing query. Workspace catalog tests cover
credential removal from stored locations. On 2026-12-14, the settings
backup, workspace catalog, folder gates, file encryption, rclone, remote
profiles and remote mounts test suites passed in an isolated host test
environment. These suites do not cover every setting or secret.
Synthetic KConfig tests reproduced credential-bearing tab URLs on disk
([#889](https://github.com/mikepadiernos/plasma-opus/issues/889)). The
session and workspace catalog suites pass with filtering on save and
cleanup of legacy tab URLs when they are loaded.
On 2026-12-15, the session, settings backup, workspace catalog, folder
gates, file encryption, rclone, remote profiles and remote mounts suites
also passed in the isolated Fedora development container.

On 2026-12-15, an isolated guest ran the rclone CLI against a disposable
WebDAV fixture with an invalid synthetic password. The request failed with
HTTP 401; neither the plaintext nor obscured password appeared in the
client output or fixture service journal. A second 401 with a synthetic
password in the URL's user information also exposed no plaintext password
in those outputs. An invalid synthetic password against the disposable SFTP
fixture similarly appeared in neither form in the client output or fixture
journal. These checks did not exercise the application, wallet integration
or other authentication failures.

## Residual risks

- Settings backups are not encrypted.
- Value filtering cannot recognize every arbitrary private value.
- Session URL filtering is based on query parameter names; private values
  under other names may remain. User information is removed, so restoring a
  remote tab may require signing in again. Older state is cleaned only when
  loaded; a failed or read-only write leaves it on disk and logs a warning.
- Session and credentials excluded from backup restore are never silently
  recovered.
- Workspace profiles may contain ordinary paths or private names that are
  not credentials.
- Logging, temporary files, wallet integrations and remote connections still
  need isolated synthetic-secret checks.
- Rclone failure details include its last nonempty standard-error line after
  removing the timestamp and severity label; they are not secret-filtered.
  Whether a realistic failure exposes a credential has not been established.

## Reproducing

Run the focused tests from a headless development container:

```bash
tools/dev-container/run.sh ctest --test-dir build-container \
  --output-on-failure \
  -R '(sessiontest|settingsbackup|workspacecatalog|foldergate|fileencryption|rclone|remote)'
```

The test names use synthetic credentials and isolated configuration.
No test should read a real home folder, trash or wallet.

## Caveats

The [Settings backups](../CAVEATS.md#settings-backups) caveat records the
unencrypted archive and heuristic filtering limitations.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
