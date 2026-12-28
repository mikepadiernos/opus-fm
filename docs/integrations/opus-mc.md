# Plasma Opus Mail Client integration

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap: M27 integrations](https://img.shields.io/badge/roadmap-M27%20integrations-8957e5?style=flat-square)](../ROADMAP.md#m27-integrations)
[![opus-mc repository](https://img.shields.io/badge/opus--mc-repository-1D99F3?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-mc)

How Plasma Opus (`opus-fm`) works with the
[Plasma Opus Mail Client](https://github.com/mikepadiernos/opus-mc) (`opus-mc`),
which provides mail, calendar, contacts, tasks, notes and news. Both belong to
the Plasma Opus Application Suite: independent applications that should feel
like one.

**Integration plans:** [KDE Plasma](kde-plasma.md) · [Nextcloud](nextcloud.md) ·
**Plasma Opus Mail Client** · [Plasma Opus Kandies](plasma-opus-kandies.md) ·
[Plasma Impresario](plasma-impresario.md)

> [!NOTE]
>
> **Available today:** the workflows under
> [What works through the desktop](#what-works-through-the-desktop), which use
> standard interfaces. They were checked by reading both projects' source; the
> two applications have not been tested together. **Proposal:** everything under
> [Proposed integration](#proposed-integration), which is not on the roadmap.

## Contents

- [Who owns what](#who-owns-what)
- [Setup](#setup)
- [What works through the desktop](#what-works-through-the-desktop)
- [Proposed integration](#proposed-integration)
- [Interfaces](#interfaces)
- [Boundaries](#boundaries)
- [Acceptance](#acceptance)

## Who owns what

| Data or task                           | Owner                                        |
| -------------------------------------- | -------------------------------------------- |
| Files, folders, tags, remote drives    | `opus-fm`                                    |
| Nextcloud files and shares             | `opus-fm`                                    |
| Messages, drafts, accounts and sending | `opus-mc`                                    |
| Calendars, contacts, tasks and news    | `opus-mc`                                    |
| Markdown notes                         | The folder; either application may edit them |

`opus-mc` succeeds Plasma Impresario, which is archived. The
[Plasma Impresario document](plasma-impresario.md) remains the record of the
M27.09 mail work, most of which applies to any mail client.

## Setup

1. Install both applications.
2. In System Settings, under **Default Applications**, choose Plasma Opus as the
   file manager and Plasma Opus Mail Client as the email client. **Send by
   Email** uses the default email client, so `opus-mc` is not used until it is
   selected.
3. In `opus-fm`, review **Preferences › Applications › Mail**, which controls
   remote files and mail previews.

## What works through the desktop

| Workflow                | How it works                                                                                                            |
| ----------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| Send files              | **File › Send and Share › Send by Email…** opens the default client's composer; `opus-mc` accepts `attach` in `mailto:` |
| Drag files into a draft | Drags provide file URLs, which the `opus-mc` composer accepts                                                           |
| Show in folder          | As the default file manager, `opus-fm` answers `org.freedesktop.FileManager1` for any application                       |
| Read mail files         | `.eml` files are previewed in `opus-fm`, with their attachments                                                         |
| Follow an Activity      | `opus-fm` offers its own workspace for the current Activity. `opus-mc`'s side is planned                                |
| Edit the same notes     | An editor vault can be the folder that `opus-mc` keeps its Markdown notes in                                            |

Opening a composer never sends the message. Whether dragging an attachment out
of `opus-mc` into a pane delivers the file has not been checked.

### Share a notes folder

`opus-mc` keeps its local notes as `.md` files in a folder, by default `Notes`
in the documents folder. Assign that folder to a workspace and choose **Use as
Editor Vault** to edit the same notes in `opus-fm`. `opus-mc` follows changes on
disk and keeps both versions as a conflict copy when a note changed in both
places.

## Proposed integration

![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

In suggested order:

1. **Verify the handoffs above** with both applications, including several
   attachments, names with spaces and non-Latin characters, and remote files.
2. **Mail in the feature selector:** Mail, Calendar, Contacts, News, Notes and
   Tasks entries that open or raise `opus-mc` at that area, shown only while it
   is installed. Needs desktop-file actions or a documented command in
   `opus-mc`.
3. **Save attachments to a pane:** `opus-mc` offers the folders open in
   `opus-fm`, or the user drops the attachment on a pane.
4. **Files linked from mail:** show which messages, events or tasks link to the
   selected file, and open them. Needs a documented `opus-mc` interface that
   returns only links the user created.
5. **Shared Activities:** offer both applications' workspaces for one Activity.
   Each keeps its own association; the Activity is the only shared key.
6. **Send a Nextcloud link:** choose between attaching a file and sending its
   share link, and show the link's permissions first.
7. **Shared profiles:** exchange themes and keymaps as validated data files,
   starting from the [Plasma design system contract](plasma-design-system.md).

## Interfaces

| Interface                                         | Provider  | Use                                         |
| ------------------------------------------------- | --------- | ------------------------------------------- |
| `org.freedesktop.FileManager1`                    | `opus-fm` | Show folders, items and properties          |
| `opus-fm <location>`, `opus-fm --workspace <id>`  | `opus-fm` | Open a location or a saved workspace        |
| KRunner plugin                                    | `opus-fm` | Find saved workspaces and Favorites         |
| `x-scheme-handler/mailto`                         | `opus-mc` | Compose, including `attach` parameters      |
| `opus-mc --attach <file>`, `opus-mc --composer`   | `opus-mc` | Compose from the command line               |
| `io.github.mikepadiernos.opus_mc.p<profile hash>` | `opus-mc` | Internal activation service; do not call it |

Use the default-application interfaces rather than either program's name, so the
workflows also work with other applications. The command lines are listed for
testing and scripts.

## Boundaries

- Never read `opus-mc`'s configuration, Akonadi data or credentials, and never
  assume a message's location on disk.
- Never send, attach, upload or save without a user action that names the
  destination.
- Keep files outside the notes folder out of `opus-mc`'s note features; a shared
  folder shares only what is in it.
- Hide suite entries while `opus-mc` is missing. File management must not depend
  on it.

## Acceptance

Test each workflow on a Plasma session with `opus-mc` installed, missing and
closed, and with another default mail client. Use synthetic files and a
disposable mail profile. Confirm that nothing is sent, that failed attachments
are reported, and that keyboard and screen-reader use works throughout. Record
the results here and in [pending tasks](../TODO.md).
