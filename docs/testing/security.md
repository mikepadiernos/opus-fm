# Trust boundaries and adversarial inputs

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](https://img.shields.io/badge/testing-records-3daee9?style=flat-square)](README.md)
[![M32.07 Testing](https://img.shields.io/badge/M32.07-Functional%20and%20security%20testing-8957e5?style=flat-square)](../refinements/06-testing.md)
[![Issue #473](https://img.shields.io/badge/issue-%23473-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/473)

Where Plasma Opus handles data it didn't create, what protects each boundary,
which tests check it with hostile input, and what this review found and fixed.
It covers file operations, archives, paths and symbolic links, external
commands, terminals and imported data.

> [!IMPORTANT] This review reduces risk; it doesn't prove that Plasma Opus is
> secure. It read the code at each boundary and tested crafted inputs. Nothing
> untrusted was run: crafted archives, folder names and documents were checked
> against what Plasma Opus does with them, in temporary folders.

## Contents

- [Method](#method)
- [Boundaries](#boundaries)
- [Findings fixed](#findings-fixed)
- [Protections confirmed](#protections-confirmed)
- [Remaining risks](#remaining-risks)
- [Not covered](#not-covered)

## Method

1. Find every place in `src/` that runs a program, types into a terminal,
   extracts an archive, reads a file or message that someone else could have
   written, or follows a path from such data.
2. For each, list the inputs an attacker could control, such as file and folder
   names, archive entries, imported files, D-Bus and portal requests, MCP
   messages and server responses, and read how they're validated.
3. Write a test that fails with a crafted input before changing any code, then
   fix the code and keep the test.
4. Record what remains as a caveat with a recommendation.

On Linux a file name can hold any byte except `/` and NUL, including quotes,
`$`, line breaks and other control characters, so names are treated as hostile
throughout.

## Boundaries

| Boundary                        | Untrusted input                                         | Main protections                                                                                                                                           | Tests with hostile input                                                                                                                             |
| ------------------------------- | ------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| Archive extraction              | Entry names, links, special files, sizes, passwords     | Entries with `..`, absolute or backslash paths, links and special files are refused; a new folder only; no overwrite; failed extraction removes its folder | `archivestest` `refusesUnsafeEntries`, `keepsExistingDestinations`, `extractsPasswordProtectedSevenZip`                                              |
| Archive integrity               | Truncated, oversized or unsupported archives, passwords | Every entry is read and its size checked; 7-Zip gets the password on standard input; NUL, CR and LF are refused                                            | `archivestest` integrity tests                                                                                                                       |
| Checksum files                  | Manifest names, escapes, digests and line lengths       | Plain names without `/`, `.` or `..`, strict escapes and digests, 64 KiB lines, 10,000 entries, regular files opened without following links               | `checksumstest` `rejectsUnsafeEntriesAndPreservesFiles`, `rejectsMalformedManifestEntries`, `rejectsOversizedLinesWithoutSplittingThem`              |
| External programs               | File and folder names, remote hosts and users           | Separate arguments without a shell, absolute paths, `--` before paths, validated hosts and users                                                           | `customcommandstest`, `rsyncsynctest`, `rclonetest`, `remotemountstest`, `remoteprofilestest`, `fileencryptiontest`, `arktest`                       |
| Terminals                       | Folder and file names                                   | Yakuake refuses control characters; Konsole sessions refuse `$NAME` it would replace; no text typed into another session                                   | `terminalproviderstest` `findsTextATerminalWouldActOn`, `terminallaunchertest`, `terminalpaneltest`                                                  |
| Application packages            | `.flatpakref` files                                     | `Name=` must be a valid Flatpak application ID before it's used to run, update or uninstall                                                                | `apppackagestest` `ignoresReferencesWithoutAValidId`                                                                                                 |
| Settings restore                | A backup archive                                        | Size limits before and after decompression, fixed entry names, a manifest, KConfig's own reading of excluded groups and keys, no `[$i]` or `[$e]`          | `settingsbackuptest` `neverRestoresExcludedSettingsHiddenFromTextFilters`, `rejectsLockedOrExpandedSettings`, `rejectsArchiveThatDecompressesTooFar` |
| Tag libraries and exports       | `.opus-library.json` and export files                   | A 64 MiB limit, relative paths without `..`, iterative cycle breaking, checked sizes and dates                                                             | `taglibrarytest` `refusesOversizedDocuments`, `loadsLongParentChains`, `ignoresInvalidEntrySizesAndTimes`; `libraryarchivetest`                      |
| Keymaps, themes and stylesheets | Imported files                                          | Size and count limits, whitelists, strict parsing, stylesheets without external URLs                                                                       | `keymapfiletest`, `themeprofilestest`, `stylesheetstest` `refusesUnsafeOrInvalidInput`                                                               |
| Workspace profiles              | Imported profiles                                       | Version and type checks, length and count limits, credentials removed from locations, a preview before saving                                              | `workspacecatalogtest`, `settingsbackuptest` workspace import tests                                                                                  |
| File chooser portal             | Requests from sandboxed applications                    | Suggested names reduced to a base name; suggested files must be absolute; overwriting asks first                                                           | `filechoosertest` `reducesTheSuggestedNameToABaseName`, `acceptsOnlyAbsoluteSavedFiles`                                                              |
| MCP server                      | JSON-RPC messages from a local client                   | Access levels, configured folders, real paths, password-protected folders refused, size limits, an audit log                                               | `mcpservertest`, including `protectedFoldersAreRefusedThroughLinkedFolders`                                                                          |
| Nextcloud                       | Server responses                                        | Same-host login polling, limited previews, a nesting limit on file properties                                                                              | `nextcloudclienttest`, `nextcloudassetstest` `deeplyNestedPropertiesAreRejected`                                                                     |
| `FileManager1`, KRunner         | D-Bus requests and queries                              | Strictly parsed absolute URLs; requests only navigate or show; runner matches resolved again before running                                                | `filemanagerrequesttest`, `filemanagerservicetest`, `opusrunnertest`                                                                                 |
| Notes and wiki links            | Link targets in notes                                   | Only wiki links are followed, inside the vault after resolving real paths; files open without running executables                                          | `wikilinkstest`, `notevaulttest`                                                                                                                     |

## Findings fixed

Each fix has a test that failed or crashed before it and passes after it.

| Area                 | Finding                                                                                                                                                                                    | Fix                                                                                                                                                    |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Yakuake              | A folder name with a control character, such as Ctrl+U followed by a command and a line break, typed into Yakuake's shell could run that command despite the quoting                       | Yakuake refuses such folders                                                                                                                           |
| Yakuake              | When Yakuake didn't report the new session's terminal, the `cd` was typed into its active terminal, which could be running a program or a remote session                                   | The command is never typed into another terminal; the user is told the session starts in Yakuake's default folder                                      |
| Konsole              | Konsole replaces `$NAME` in a session's folder and a program's arguments, so a folder named `$HOME` started the terminal in the home folder while its tab named the original               | Separate and embedded terminals, terminal editors and SSH sessions refuse such names; see [Terminal folder names](../CAVEATS.md#terminal-folder-names) |
| Protected extraction | A wrong password or an unsafe entry left a partial folder of undecrypted or incomplete files                                                                                               | The folder the extraction created is removed; existing folders are never touched                                                                       |
| Checksum files       | A manifest line longer than 64 KiB was read as two entries, so the rest of the line could name another file in the folder for verification to open and read                                | A line that stops at the limit without a line break rejects the whole manifest                                                                         |
| Packages             | A `.flatpakref` whose `Name=` was `..` or a path matched an installed folder, so **Uninstall** could act on something other than the app named by its title                                | `Name=` must be a valid Flatpak application ID                                                                                                         |
| Settings restore     | Restore read and wrote `opus-file-managerrc` relative to the working folder, because KConfig names the main settings file without its folder, so a restore didn't change the real settings | Paths are resolved in the configuration folder, as the workspace catalog already did                                                                   |
| Settings restore     | Excluded groups, such as custom commands, got past the text filter when spelled with spaces or `\xNN` escapes, which KConfig decodes                                                       | Backups are checked as KConfig reads them, and excluded groups are always removed                                                                      |
| Settings restore     | A backup could lock settings with `[$i]` or expand variables with `[$e]`                                                                                                                   | Such backups are refused                                                                                                                               |
| Settings restore     | A 64 MiB backup could decompress to tens of gigabytes on the GUI thread                                                                                                                    | Decompression stops after about 65 MiB                                                                                                                 |
| Tag libraries        | No size limit; a long chain of parent tags overflowed the stack; long alias lists took quadratic time; sizes such as `1e300` were undefined behaviour                                      | A 64 MiB limit, iterative cycle breaking, linear de-duplication and checked numbers                                                                    |
| Nextcloud            | Deeply nested file properties from a server overflowed the stack                                                                                                                           | Responses nested more than 64 levels are refused                                                                                                       |
| File chooser portal  | An application could suggest `../../.config/autostart/x.desktop` as the name to save, which pressing **Save** would accept outside the folder shown                                        | Suggested names are reduced to a base name, and suggested files must be absolute                                                                       |
| MCP server           | `search_files` through a link to the parent of a password-protected folder listed the protected folder's files                                                                             | Results are checked against real paths                                                                                                                 |

## Protections confirmed

The review found these boundaries already protected; their tests are listed
under [Boundaries](#boundaries):

- **No shell:** custom commands, editors, viewers, Ark, mpv, `diff`, Kleopatra,
  GnuPG, AES Crypt, ExifTool, 7-Zip and OpenSSL all receive separate arguments,
  with `--` before paths where the program supports it.
- **Remote tools:** `sshfs`, `rsync` and `rclone` refuse hosts, users and remote
  names that start with `-` or contain spaces or control characters; `rsync`
  passes file lists separated by NUL characters.
- **Passwords:** 7-Zip, AES Crypt and `rclone serve` receive passwords on
  standard input, in a private file or in the environment, not on the command
  line.
- **Custom commands:** they never run through a shell, need confirmation, and
  are never restored from a backup.
- **Imported files:** keymaps, theme profiles, stylesheets and workspace
  profiles have size limits, strict types and previews; stylesheets can load
  only built-in resources, not files or URLs.

## Remaining risks

| Risk                                                                                                                                                    | Tracked in                                                                             |
| ------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------- |
| Security-relevant settings restore without being singled out; imported workspaces open remote tabs; imported tag names can contain invisible characters | [Imported settings and profiles](../CAVEATS.md#imported-settings-and-profiles), [#883] |
| **Run in Terminal** with KDE's default terminal isn't checked for `$NAME`; Kwi wasn't checked                                                           | [Terminal folder names](../CAVEATS.md#terminal-folder-names), [#884]                   |
| Settings backups and credential filtering                                                                                                               | [Settings backups](../CAVEATS.md#settings-backups)                                     |
| `FileManager1` requests may name any scheme and any number of locations, as with Dolphin                                                                | Accepted; requests only navigate                                                       |
| An MCP client can send lines of any length                                                                                                              | Accepted; the client is a local program the user configured                            |
| Protected extraction refuses entries named `./x`, which some tar archives use                                                                           | Accepted; protected extraction is for password-protected ZIP and 7z archives           |

## Not covered

The 2026-12-15 closeout follow-up found no additional high-confidence
exploitable application vulnerability. The integrated hostile-input suites
passed as part of the 289-entry run. The separate
[privacy observations](privacy.md) and [native walkthroughs](workflows.md)
extend the earlier code-only review without removing the remaining risks above.

- **Libraries:** libarchive, KArchive, KIO workers, thumbnailers, Baloo and Qt's
  image and XML readers weren't fuzzed; their own projects test them.
- **Running untrusted code:** service menus, AppImages and executables are run
  only when the user chooses to, through KDE's own launchers; they weren't run
  here.
- **Combined integrations and production servers:** the native walkthrough
  covers selected Wayland file workflows and synthetic authentication, not KDE
  Connect, Plasma Vault, portal handoffs or production remote interoperability;
  see [Not exercised](../acceptance/integrations.md#not-exercised).

[#883]: https://github.com/mikepadiernos/opus-fm/issues/883
[#884]: https://github.com/mikepadiernos/opus-fm/issues/884

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
