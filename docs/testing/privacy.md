# Privacy and secret handling

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #474](https://img.shields.io/badge/issue-%23474-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/474)

This record combines isolated tests for settings, sessions and backups with
bounded real-application observations of synthetic remote credentials. It
records the exercised boundaries and exclusions, not a proof that every private
value is absent.

> [!IMPORTANT] Privacy filtering is heuristic for ordinary settings values and
> cannot prove that private text is absent. Backups are unencrypted archives:
> inspect and share them as private files.

## Method

1. Use `QTemporaryDir`, test-mode configuration and synthetic credentials.
2. Exercise settings backup and restore, workspace profiles, password-gated
   folders and remote locations.
3. Inspect stored configuration and backup archives for credential keys, URL
   user information, query parameters and session locations.
4. Record limitations instead of claiming that a pattern filter finds every
   secret.

## Protections

| Boundary               | Protection                                                                                                             | Tests                                            |
| ---------------------- | ---------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| Settings backup        | Excludes custom commands, credentials and session or expanded-folder state; filters credential keys and value patterns | `settingsbackuptest`                             |
| Settings restore       | Restores settings without replacing the current excluded session or credential state                                   | `settingsbackuptest`                             |
| Workspace layouts      | Removes URL user information and credential-like query parameters before saving workspace locations                    | `workspacecatalogtest`                           |
| Session tabs           | Removes URL user information, fragments and credential-like query parameters before saving or restoring tab locations  | `sessiontest`                                    |
| Workspace IDs          | Identifies locations from credential-free URLs and does not expose credentials in assignment IDs                       | `workspacecatalogtest`                           |
| Password-gated folders | Stores a verifier rather than the entered password and treats stored passwords as invalid                              | `foldergatestest`                                |
| Remote mounting        | Keeps passwords out of command lines and locations where tests cover `rclone`, `rsync`, SSH and mount tools            | Remote mount and sync test binaries              |
| File encryption        | Clears password fields after a run starts and passes passwords through private inputs or prompts                       | `fileencryptiondialogtest`, `fileencryptiontest` |
| Search history         | Lets users disable remembered queries and clear saved search history                                                   | Search settings and UI tests                     |

## Findings

The existing settings backup tests assert that access-token keys and
user-information URLs are excluded, and that exported workspace profiles exclude
the tested credential-bearing query. Workspace catalog tests cover credential
removal from stored locations. On 2026-12-14, the settings backup, workspace
catalog, folder gates, file encryption, rclone, remote profiles and remote
mounts test suites passed in an isolated host test environment. These suites do
not cover every setting or secret. Synthetic KConfig tests reproduced
credential-bearing tab URLs on disk
([#889](https://github.com/mikepadiernos/plasma-opus/issues/889)). The session
and workspace catalog suites pass with filtering on save and cleanup of legacy
tab URLs when they are loaded. On 2026-12-15, the session, settings backup,
workspace catalog, folder gates, file encryption, rclone, remote profiles and
remote mounts suites also passed in the isolated Fedora development container.

On 2026-12-15, an isolated guest ran the rclone CLI against a disposable WebDAV
fixture with an invalid synthetic password. The request failed with HTTP 401;
neither the plaintext nor obscured password appeared in the client output or
fixture service journal. A second 401 with a synthetic password in the URL's
user information also exposed no plaintext password in those outputs. An invalid
synthetic password against the disposable SFTP fixture similarly appeared in
neither form in the client output or fixture journal. These CLI checks do not
establish application or wallet behavior.

## Application and wallet observations on 2026-12-15

The task-owned Fedora 44 guest ran Plasma 6.8.4 on Wayland, Qt 6.11.3 and
Frameworks 6.33.0. All accounts, files and credentials were disposable.

- The application's Remote Connections manager opened a loopback WebDAV profile.
  Its actual KDE authentication dialog received an invalid synthetic password
  without enabling password storage. The application displayed **Could not open
  this folder**, and keyboard navigation recovered to a local fixture. Its
  visible error was generic, not an HTTP-status assertion.
- A controlled loopback Nextcloud Login Flow fixture exercised the actual
  accounts dialog, browser handoff, KIO password server and KDE Wallet. The
  application reported the synthetic user and authenticated capabilities. This
  fixture is not a real Nextcloud installation.
- The application, `kiod6`, `kwalletd6` and the actual Secret Service backend
  `ksecretd` were restarted. The newly started backend reported the named,
  password-protected test wallet locked. After explicit unlock and the
  credential-cache recovery described below, **Check** authenticated using the
  persisted credential without another login-flow POST.
- Both Secret Service and the KWallet compatibility API returned the expected
  synthetic credential; comparisons printed booleans only. The normal audit
  found no tested cleartext encoding in the encrypted wallet file. Account
  metadata also survived application restart.
- Revoking the synthetic credential in the fixture made an actual authenticated
  request fail. The dialog reported **Access expired or was revoked. Sign in
  again.**

The guest initially had an invalid empty-named default wallet. Its original
configuration and files were preserved before provisioning a valid named test
collection through Secret Service. That bootstrap failure does not establish an
application defect. A subsequent delayed unlock left the password server unable
to retrieve its saved entry until that daemon was restarted with the wallet
already unlocked. This separate integration limitation is tracked in
[#897](https://github.com/mikepadiernos/plasma-opus/issues/897) and the
[wallet-unlock caveat](../CAVEATS.md#delayed-kde-wallet-unlock).

### Bounded artifact audit

After authentication, revocation and the first-run walkthrough, the final audit
inspected 996 regular files and 69 same-user process argument lists, plus
selected application, fixture and credential-daemon journals and the Orca debug
output. It found zero matches in files, arguments and journals for the four
synthetic passwords in plaintext UTF-8/UTF-16, URL-encoded, Base64 and
Basic-auth forms.

The scan covered task-user configuration, cache, state, application data, wallet
data and selected runtime and temporary files. Its expected private
credential-source directory and symlinks were excluded. Five files larger than
16 MiB and five systemd inaccessible stubs were explicitly excluded; no
transient paths vanished. The separate first-run profile was included. Counts
describe the observed filesystem, not exhaustive coverage of every possible
artifact. The completed application, Orca debug and synthetic login-flow helpers
were stopped after their checks.

## Residual risks

- Settings backups are not encrypted.
- Value filtering cannot recognize every arbitrary private value.
- Session URL filtering is based on query parameter names; private values under
  other names may remain. User information is removed, so restoring a remote tab
  may require signing in again. Older state is cleaned only when loaded; a
  failed or read-only write leaves it on disk and logs a warning.
- Session and credentials excluded from backup restore are never silently
  recovered.
- Workspace profiles may contain ordinary paths or private names that are not
  credentials.
- The bounded audit cannot establish absence from excluded large files,
  arbitrary encodings, kernel memory, crash dumps or untested providers.
- Wallet persistence depends on a working enabled wallet and credential
  services; delayed unlock recovery has the limitation recorded above.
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

The test names use synthetic credentials and isolated configuration. No test
should read a real home folder, trash or wallet.

## Caveats

The [Settings backups](../CAVEATS.md#settings-backups) caveat records the
unencrypted archive and heuristic filtering limitations.

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
