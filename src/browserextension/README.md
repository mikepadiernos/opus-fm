# Plasma Opus Downloads browser extension

This extension hands links, images, audio, video and pages to Plasma Opus's
Downloads, and can take over the browser's own downloads when **Preferences ›
Tools › Downloads** asks for that. It talks to Plasma Opus through the
`opus-fm-browser-host` native messaging host, which **Install Browser
Integration** in the same Preferences tab registers with each browser.

## Load the extension

- **Chrome, Chromium, Brave, Vivaldi and Edge:** open the browser's extensions
  page, such as `chrome://extensions`, turn on **Developer mode**, choose **Load
  unpacked** and select this folder.
- **Firefox and LibreWolf:** open `about:debugging#/runtime/this-firefox`,
  choose **Load Temporary Add-on…** and select `manifest.json` in this folder.
  Release versions of Firefox remove temporary add-ons when they quit and only
  keep signed ones installed; Firefox Developer Edition and Nightly can keep it
  after setting `xpinstall.signatures.required` to `false`.

Then choose **Download with Plasma Opus** in the context menu of a link, image,
audio, video or page.

## Privacy

The extension sends a download's address, file name, referring page, the
browser's user agent and the cookies for the address to Plasma Opus on this
computer, which uses them only for that download and never saves the cookies.
Downloads in private windows aren't taken over, and their cookies aren't sent.
