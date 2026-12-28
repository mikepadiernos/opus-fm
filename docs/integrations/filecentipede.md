# FileCentipede downloads

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap](https://img.shields.io/badge/roadmap-M33%E2%80%93M34-8957e5?style=flat-square)](../ROADMAP.md#m33-downloads)
[![Caveats](https://img.shields.io/badge/caveats-downloads-bf8700?style=flat-square)](../CAVEATS.md#downloads)

[File Centipede](https://github.com/filecxx/FileCentipede) is a download
manager, remote file manager and file server. This reference maps its features
to Plasma Opus: what Plasma Opus already offers, what
[M33: Downloads](../ROADMAP.md#m33-downloads) and
[M34: Download settings](../ROADMAP.md#m34-download-settings) add, what is
handed to other applications and what is out of scope. It describes upstream
behaviour as a reference, not current Plasma Opus behaviour; the roadmap
defines status.

> [!IMPORTANT] Plasma Opus reimplements the behaviour on KDE Frameworks and
> contains no File Centipede code. Its published frontend has no open-source
> licence, its backend is closed source, and both depend on commercially
> licensed libraries, so its code can't be reused.

## Two ways to open Downloads

Downloads is part of Plasma Opus, and it also runs on its own:

- **In the file manager:** **Tools › Add Download…** downloads into the active
  pane's folder, local or remote, and **Tools › Downloads…** shows the list.
  **Open Containing Folder** shows a finished download in the window that last
  opened the list.
- **On its own:** `opus-fm --downloads [address…]` and the **Downloads** action
  of the launcher entry open only the Downloads window. Addresses given on the
  command line are offered for download. The file manager window stays hidden
  until **Open Containing Folder** or another launch shows it. When Plasma Opus
  is already running, the window opens in the running instance.

Both share one download list per session, kept in the state configuration. The
options are set in **Preferences › Tools › Downloads** and kept in the
`[Downloads]` group of `opus-file-managerrc`; see
[M34](../ROADMAP.md#m34-download-settings).

| Option                       | Key               | Default                 |
| ---------------------------- | ----------------- | ----------------------- |
| Simultaneous downloads, 1–20 | `Concurrency`     | 3                       |
| Save downloads in            | `Folder`          | The user's Downloads folder |
| Sort into category folders   | `CategoryFolders` | Off                     |

The Downloads window's **Simultaneous downloads** box and the **Add Downloads**
category checkbox change the same options, and changes apply to the running
list at once.

## Feature map

**Status** uses these values: **Existing** is already in Plasma Opus, with the
milestone that added it; **M33** and **M34** are new download features;
**Handed off** opens another application; **Out of scope** is not planned.

### Downloads

| File Centipede                                          | Plasma Opus                                                                                                                       | Status          |
| ------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- | --------------- |
| HTTP, HTTPS, FTP and FTPS downloads; resume             | KIO downloads, including SFTP, WebDAV and SMB. KIO continues from its `.part` file with a Range request, or starts over           | M33             |
| Multi-connection downloads                              | One connection per download; several downloads run at once                                                                        | Out of scope    |
| Magnet links and info hashes                            | Recognized and opened in the BitTorrent client chosen in Plasma, such as KTorrent or qBittorrent                                  | M33, handed off |
| BitTorrent downloads, seeding limits, trackers          | The BitTorrent client; downloaded `.torrent` files open in it                                                                     | Handed off      |
| Thunder, FlashGet and QQDL addresses                    | Decoded to the address they wrap                                                                                                  | M33             |
| JSON download addresses                                 | A documented subset: `url` or `urls`, `filename`, `headers`, `cookie`, `referer` and `user_agent`, under `links` or `tasks`       | M33             |
| curl, wget, aria2 and axel integration                  | Pasted commands are read for their addresses, headers, cookies, user agent, referrer and output name                              | M33             |
| Custom cookies, headers and user agent                  | Sent with the download; kept in memory only, never saved                                                                          | M33             |
| M3U8 and DASH streams, live streams, merging            | Downloaded with yt-dlp, which merges the parts with ffmpeg, into local folders                                                    | M33             |
| AES-128 stream decryption                               | Through yt-dlp and ffmpeg                                                                                                         | M33             |
| Download all links from a web page                      | **Find Links on Page** lists the files and media a page links to, with files preselected                                          | M33             |
| Refresh expired addresses                               | **Change Address…** replaces the address and continues from the partial file                                                      | M33             |
| Download categories                                     | Categories by file type, a category filter and optional category subfolders                                                       | M33             |
| Queued or unlimited downloads                           | A per-list number of simultaneous downloads                                                                                       | M33, M34        |
| Download and upload speed limits                        | Not available through KIO                                                                                                         | Out of scope    |
| Proxy management, system proxy                          | KIO uses the proxy set in **System Settings › Network › Proxy**                                                                   | Existing        |
| Statistics, task details                                | The list's progress, size, speed and status columns                                                                               | M33             |
| Browser extensions, video capture                       | Drop links on the Downloads window, or paste a browser's **Copy as cURL**                                                        | Out of scope    |
| Site rules, filters, IP filter                          | —                                                                                                                                 | Out of scope    |
| Remote downloads, WebUI, API                            | —                                                                                                                                 | Out of scope    |

### File management and tools

| File Centipede                                    | Plasma Opus                                                                               | Status     |
| ------------------------------------------------- | ----------------------------------------------------------------------------------------- | ---------- |
| SSH, SFTP, FTP, FTPS and WebDAV file managers     | Remote connections in either pane through KIO workers                                     | M27        |
| File and folder uploads and downloads             | Copy and move between panes through the transfer queue                                    | M09, M27   |
| HTTP file server, WebDAV server                   | Temporary LAN sharing over HTTP or WebDAV                                                 | M27        |
| Checksum tool                                     | **Tools › Checksums**                                                                     | M09        |
| File merging tool                                 | **Tools › Combine Files…**                                                                | M09        |
| Create torrents, convert torrents and magnets     | The BitTorrent client                                                                     | Handed off |
| Translation, HTTP, URI, Base64 and regex tools    | —                                                                                         | Out of scope |

## Design decisions

- **KIO for transfers.** Downloads use `KIO::file_copy`, so every KIO protocol
  works, the system proxy applies and remote destinations are supported. The
  download manager doesn't pass `KIO::Resume`: KIO's file worker then offers its
  partial file, `FileCopyJob` asks the source for the rest, and a server that
  ignores the range restarts the download instead of corrupting it.
- **External tools for specialized protocols.** BitTorrent is left to the
  user's client, and streams to yt-dlp, rather than bundling libtorrent or a
  stream parser. Missing tools are reported with what to install.
- **Privacy.** Request headers and cookies stay in memory. The saved list never
  contains passwords, header values or cookies, and tooltips show header names
  only.
- **Core and widgets.** Address parsing, categories, settings, the stream job
  and the download manager are in `src/core/` with QtTest coverage; the window,
  dialog and list model are in `src/app/`.

| Path                                       | Contents                                                       |
| ------------------------------------------ | -------------------------------------------------------------- |
| `src/core/downloadlinks.*`                 | Address, alias, command, JSON and web page parsing             |
| `src/core/downloadcategories.*`            | Categories by MIME type                                        |
| `src/core/downloadmanager.*`               | The list, queue, persistence and BitTorrent hand-off           |
| `src/core/downloadsettings.*`              | The `[Downloads]` options, read and saved through `Settings`   |
| `src/core/streamdownloadjob.*`             | yt-dlp streams as a `KJob`                                     |
| `src/app/downloadswindow.*`                | The Downloads window, shared by both entry points              |
| `src/app/adddownloaddialog.*`              | Address entry, link preview and **Find Links on Page**         |
| `src/app/downloadsmodel.*`                 | The list model                                                 |
| `tests/downloadlinkstest.cpp`              | Parsing and categories                                         |
| `tests/downloadmanagertest.cpp`            | KIO downloads against a local HTTP server, resume, persistence |
| `tests/downloadswindowtest.cpp`            | The dialog, window and file manager integration                |
