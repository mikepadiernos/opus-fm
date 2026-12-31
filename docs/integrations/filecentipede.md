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

| Option                                 | Key                                                      | Default                                                                                      |
| -------------------------------------- | -------------------------------------------------------- | -------------------------------------------------------------------------------------------- |
| Simultaneous downloads, 1–20           | `Concurrency`                                            | 3                                                                                            |
| Save downloads in                      | `Folder`                                                 | The user's Downloads folder                                                                  |
| Sort into category folders             | `CategoryFolders`                                        | Off                                                                                          |
| Save each file type in its own folder  | `TypeFolders`                                            | Off                                                                                          |
| Category folders                       | `TypeFolderList`, as `category=address` entries          | Videos, Music, Pictures and Documents for those categories; the download folder for the rest |
| Rules by MIME type or file name        | `TypeRules`, as `pattern=address` entries in order       | None                                                                                         |
| Toolbar text labels                    | `ToolbarLabels`                                          | On                                                                                           |
| Details of the selected download       | `DetailsVisible`                                         | On                                                                                           |
| Floating drop zone                     | `DropZone`                                               | Off                                                                                          |
| Drop zone opacity when not in use      | `DropZoneOpacity`, 20–100 %                              | 60 %                                                                                         |
| Take over browser downloads            | `BrowserTakeover`                                        | Off                                                                                          |
| Categories taken over                  | `BrowserCategories`                                      | Every category                                                                               |
| Smallest download taken over           | `BrowserMinimumSize`                                     | 0 MiB, any size                                                                              |
| Sites left to the browser              | `BrowserExcludedSites`                                   | None                                                                                         |
| Offer copied download links            | `ClipboardCapture`                                       | Off                                                                                          |
| Copied files, magnet links and streams | `ClipboardFiles`, `ClipboardMagnets`, `ClipboardStreams` | On                                                                                           |
| Start copied links at once             | `ClipboardStart`                                         | Off                                                                                          |

With **Save each file type in its own folder** on
([M44](../ROADMAP.md#m44-download-organization-and-drop-zone)), the rules are
checked from the top: a MIME type such as `application/pdf`, a group such as
`image/*`, or a file name pattern such as `*.iso`. The first that matches the
file, by the type its name suggests, chooses the folder; otherwise the
category's folder does, and the download folder takes the rest. It replaces
category subfolders, and **Add Downloads** offers it for each batch.

The Downloads window's **Simultaneous downloads** box and the **Add Downloads**
category checkbox change the same options, and changes apply to the running
list at once. Browser and clipboard capture are
[M39](../ROADMAP.md#m39-download-capture) and
[M40](../ROADMAP.md#m40-download-capture-settings).

## Browsers and the clipboard

- **Browser extension:** `src/browserextension/`, installed in
  `share/opus-file-manager/browser-extension`, works in Firefox and
  Chromium-based browsers. **Download with Plasma Opus** is in the context menu
  of links, images, audio, video and pages; with **Take over downloads from
  browsers** on, the extension asks Plasma Opus about each download the browser
  starts and hands it over when it matches the categories, size and sites.
- **Native messaging host:** the extension reaches `opus-fm-browser-host`, which
  **Install Browser Integration** registers as
  `org.kde.opusfilemanager.downloads` for Firefox, LibreWolf, Chrome, Chromium,
  Brave, Vivaldi and Edge. The host passes links, with their referrer, cookies
  and user agent, to `org.kde.opusfilemanager.Downloads1.Add` at `/Downloads`
  over D-Bus, starting Plasma Opus with `--downloads` when it isn't running, so
  cookies never appear on a command line. **Add Downloads** always asks first.
- **Clipboard:** with **Offer download links copied in other applications** on,
  KDE's system clipboard reports copies made in other applications, and a
  notification offers file addresses, magnet links, streams and download
  commands. Web pages, Plasma Opus's own copies and secrets marked with KDE's
  password manager hint are skipped. With **Start downloading them at once
  instead of asking** on, they start downloading as **Add Downloads** would save
  them, and the notification says so. This works while only the tray icon is
  shown, and the tray menu turns it on or off with **Capture Copied Links** and
  opens **Downloads…**.
- **Floating drop zone:** **Preferences › Tools › Downloads › Floating Drop
  Zone**, or **Drop Zone** on the Downloads toolbar, shows a small toolbar that
  stays above other windows. Links dragged onto it from Plasma Opus Browser,
  Chromium-based browsers or Firefox (`text/uri-list`, `text/x-moz-url` or
  text) start downloading at once; text without download links opens **Add
  Downloads**. Pointing at it shows the latest download's name, status and
  folder. It fades to the chosen opacity while the pointer isn't over it, and
  its buttons add downloads, pause or resume them all and open the Downloads
  window. Drag its edge to move it; its context menu hides it.

## Feature map

**Status** uses these values: **Existing** is already in Plasma Opus, with the
milestone that added it; **M33** and **M34** are new download features, and
**M39** and **M40** browser and clipboard capture;
**Handed off** opens another application; **Out of scope** is not planned.

### Downloads

| File Centipede                                 | Plasma Opus                                                                                                                      | Status          |
| ---------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------- | --------------- |
| HTTP, HTTPS, FTP and FTPS downloads; resume    | KIO downloads, including SFTP, WebDAV and SMB. KIO continues from its `.part` file with a Range request, or starts over          | M33             |
| Multi-connection downloads                     | One connection per download; several downloads run at once                                                                       | Out of scope    |
| Magnet links and info hashes                   | Recognized and opened in the BitTorrent client chosen in Plasma, such as KTorrent or qBittorrent                                 | M33, handed off |
| BitTorrent downloads, seeding limits, trackers | The BitTorrent client; downloaded `.torrent` files open in it                                                                    | Handed off      |
| Thunder, FlashGet and QQDL addresses           | Decoded to the address they wrap                                                                                                 | M33             |
| JSON download addresses                        | A documented subset: `url` or `urls`, `filename`, `headers`, `cookie`, `referer` and `user_agent`, under `links` or `tasks`      | M33             |
| curl, wget, aria2 and axel integration         | Pasted commands are read for their addresses, headers, cookies, user agent, referrer and output name                             | M33             |
| Custom cookies, headers and user agent         | Sent with the download; kept in memory only, never saved                                                                         | M33             |
| M3U8 and DASH streams, live streams, merging   | Downloaded with yt-dlp, which merges the parts with ffmpeg, into local folders                                                   | M33             |
| AES-128 stream decryption                      | Through yt-dlp and ffmpeg                                                                                                        | M33             |
| Download all links from a web page             | **Find Links on Page** lists the files and media a page links to, with files preselected                                         | M33             |
| Refresh expired addresses                      | **Change Address…** replaces the address and continues from the partial file                                                     | M33             |
| Download categories                            | Categories by file type, a category filter, optional category subfolders, and folders by type with MIME type and file name rules | M33, M44        |
| Queued or unlimited downloads                  | A per-list number of simultaneous downloads                                                                                      | M33, M34        |
| Download and upload speed limits               | Not available through KIO                                                                                                        | Out of scope    |
| Proxy management, system proxy                 | KIO uses the proxy set in **System Settings › Network › Proxy**                                                                  | Existing        |
| Statistics, task details                       | The list's progress, size, speed and status columns, and a details panel with the download and its local file                    | M33, M44        |
| Browser extensions                             | A Firefox and Chromium extension with **Download with Plasma Opus** and download takeover, through a native messaging host       | M39, M40        |
| Clipboard monitoring                           | Copied download links are offered in a notification, or started at once, while Plasma Opus runs, including from the tray         | M39, M40, M44   |
| Floating window, drag and drop                 | A floating drop zone above other windows that takes links dragged from a browser                                                 | M44             |
| Video capture from pages                       | **Download with Plasma Opus** on a video, or the page's stream address copied or found with **Find Links on Page**               | M39             |
| Site rules, filters, IP filter                 | Sites whose downloads stay in the browser; no IP filter                                                                          | M40             |
| Remote downloads, WebUI, API                   | —                                                                                                                                | Out of scope    |

### File management and tools

| File Centipede                                 | Plasma Opus                                            | Status       |
| ---------------------------------------------- | ------------------------------------------------------ | ------------ |
| SSH, SFTP, FTP, FTPS and WebDAV file managers  | Remote connections in either pane through KIO workers  | M27          |
| File and folder uploads and downloads          | Copy and move between panes through the transfer queue | M09, M27     |
| HTTP file server, WebDAV server                | Temporary LAN sharing over HTTP or WebDAV              | M27          |
| Checksum tool                                  | **Tools › Checksums**                                  | M09          |
| File merging tool                              | **Tools › Combine Files…**                             | M09          |
| Create torrents, convert torrents and magnets  | The BitTorrent client                                  | Handed off   |
| Translation, HTTP, URI, Base64 and regex tools | —                                                      | Out of scope |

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

| Path                              | Contents                                                       |
| --------------------------------- | -------------------------------------------------------------- |
| `src/core/downloadlinks.*`        | Address, alias, command, JSON and web page parsing             |
| `src/core/downloadcategories.*`   | Categories by MIME type                                        |
| `src/core/downloadmanager.*`      | The list, queue, persistence and BitTorrent hand-off           |
| `src/core/downloadsettings.*`     | The `[Downloads]` options, read and saved through `Settings`   |
| `src/core/streamdownloadjob.*`    | yt-dlp streams as a `KJob`                                     |
| `src/core/downloadcapture.*`      | Browser takeover rules, capture options and clipboard links    |
| `src/core/browserintegration.*`   | Native messages, host manifests and the host's answers         |
| `src/browserhost/`                | The `opus-fm-browser-host` native messaging host               |
| `src/browserextension/`           | The Firefox and Chromium extension                             |
| `src/app/downloadsservice.*`      | The `org.kde.opusfilemanager.Downloads1` D-Bus interface       |
| `src/app/clipboardcapture.*`      | Offering copied download links in notifications                |
| `src/app/downloadswindow.*`       | The Downloads window, shared by both entry points              |
| `src/app/adddownloaddialog.*`     | Address entry, link preview and **Find Links on Page**         |
| `src/app/downloadsmodel.*`        | The list model                                                 |
| `tests/downloadlinkstest.cpp`     | Parsing and categories                                         |
| `tests/downloadmanagertest.cpp`   | KIO downloads against a local HTTP server, resume, persistence |
| `tests/downloadswindowtest.cpp`   | The dialog, window and file manager integration                |
| `tests/downloadcapturetest.cpp`   | Takeover rules, manifests, messages and the host program       |
| `tests/downloadcaptureuitest.cpp` | The D-Bus interface, clipboard capture and settings widgets    |
