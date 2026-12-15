# Functional, desktop and usability walkthroughs

[Testing records](README.md) · [M32.07 plan](../refinements/06-testing.md)

This record covers [#471], [#472] and [#491]. The walkthroughs on 2026-12-15
used disposable files and synthetic accounts in a task-owned Fedora 44 guest:
Plasma 6.8.4, native Wayland, Qt 6.11.3 and Frameworks 6.33.0. The integrated
headless build used the updated development image.

These are scripted, observed walkthroughs, not a human user study or an audible
screen-reader review. AT-SPI supplied observations and advertised actions; QEMU
keyboard events exercised the application's actual native keyboard path. Nothing
used a production home, trash, credential or remote account.

## First-run walkthrough

The previous application instance was stopped before launch. A new empty `HOME`
and separate empty `XDG_CONFIG_HOME`, `XDG_DATA_HOME`, `XDG_CACHE_HOME` and
`XDG_STATE_HOME` prevented delegation to a previous instance or reuse of its
preferences.

1. Launch without path arguments. The window opened in its isolated home,
   exposed **Folder contents, First Pane** and **Second Pane**, and showed no
   blocking setup dialog.
2. Use physical **Ctrl+L**, enter a disposable source directory, then
   **Return**. Its `welcome.txt` fixture became available in the first pane.
3. Discover **File › New Folder…** through the accessible menu. Enter
   `GettingStarted`, accept **OK**, and verify the folder exists.
4. Open **Settings › Configure Plasma Opus…**. The accessible **Search
   settings** control accepted `radius` and exposed **Corner radius:** and
   **Custom corner radius**. Cancel without changing a preference.
5. Select the disposable file, invoke physical **F2**, inspect the named
   **Rename Item** dialog and cancel with physical **Escape**. The original file
   remained.
6. Use **File › Quit**. The application exited normally with status zero.

Orca ran with debug output during these non-secret steps. Its actual event
pipeline received Qt focus and selection events and generated speech text for
the file, folder-creation dialog, rename prompt, file type and size. The debug
record includes the dialog role, editable-text role, filename and keyboard
mnemonic. This verifies event delivery and speech-text generation, not the
intelligibility, ordering or audible quality of an announcement.

## Experienced workflow and recovery

The separate experienced profile used
`/home/opus/fixtures/m32-walkthrough/{source,target}`.

| Workflow                           | Observed result                                                                                                                                                 |
| ---------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Navigation and creation            | Physical location-bar navigation and folder creation succeeded.                                                                                                 |
| Rename                             | Cancellation preserved the original; confirmed and physical F2 renames succeeded.                                                                               |
| Copy between panes                 | Source remained and destination bytes matched the disposable fixture.                                                                                           |
| Move and undo                      | Physical F6 moved the selected file; Ctrl+Z restored it.                                                                                                        |
| Permanent deletion                 | The irreversible confirmation appeared. Cancel preserved the empty fixture; confirm removed only it.                                                            |
| Tabs                               | Physical Ctrl+T and Ctrl+W changed the exposed tab count.                                                                                                       |
| Close confirmation                 | Quitting with extra tabs presented **Close Tabs**; explicit **Close Window** closed the application.                                                            |
| Keyboard context menu              | Shift+F10 retained the selected folder and visibly exposed **Add to Places** after [#893].                                                                      |
| Remote failure recovery            | An actual rejected WebDAV authentication showed a folder error; physical location navigation returned to a local fixture.                                       |
| Account persistence and revocation | Saved account metadata and an encrypted synthetic credential survived restart; revoked access received an explicit error. See the [privacy record](privacy.md). |

Final copy/move fixtures were `source/beta.txt` and `target/alpha.txt` with
matching synthetic bytes. No test deleted a non-fixture directory.

## Representative matrix

| Area                               | Evidence and limits                                                                                                                                                                                                                                                                                          |
| ---------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Native desktop                     | Plasma Wayland in the Fedora guest; actual file operations, dialogs, menus, tabs and keyboard focus. Not real-hardware or KWin visual-compositing certification.                                                                                                                                             |
| Keyboard and assistive technology  | Physical navigation, F2, F6, undo, tabs, Shift+F10 and Escape; AT-SPI roles, names, selection and actions; Orca event and speech-text pipeline. No human listening or Braille review.                                                                                                                        |
| Pointer                            | Integrated QtTest mouse cases in `combinedpaneltest`, `filtertest`, `mainwindowtest` and `altpropertiesuitest` passed. Native QEMU pointer attempts did not establish a successful action and are not counted as coverage.                                                                                   |
| Scaling and layouts                | `adaptivelayouttest`, `fiveregionlayouttest`, `layoutregionstest`, `settingslayouttest` at 1, 1.5 and 2, and workspace save/restore suites passed offscreen. Not every native monitor arrangement was exercised.                                                                                             |
| Accessibility                      | `workflowaccessibilitytest`, `settingsaccessibilitytest` and interaction regressions passed, alongside the actual first-run Orca observations.                                                                                                                                                               |
| Translation                        | Translation and information-translation suites passed; actual desktop steps used English. Full translated and RTL desktop visual walkthroughs were not performed.                                                                                                                                            |
| Animations                         | Widget/settings regression coverage only; native reduced-motion timing and animation quality were not measured.                                                                                                                                                                                              |
| Activities and restored workspaces | Workspace catalog, startup, appearance and restore suites passed. Multi-Activity switching, multiple physical monitors and other desktop environments were not exercised natively.                                                                                                                           |
| Missing tools and remote services  | The [coverage inventory](coverage.md) links [optional integration requirements](../../README.md#optional-integrations). Focused suites exercise unavailable providers; actual synthetic WebDAV rejection and Nextcloud revocation cover remote failures. Production-service interoperability is not implied. |

The full integrated run passed 289 CTest entries; see the [CI record](ci.md).
The matrix combines that automated coverage with the explicitly described native
observations. A passing headless test is not a native desktop review.

## Findings and follow-up

- [#893] reproduced a keyboard context-menu selection regression across four
  view modes. It was fixed with failing-then-passing regression tests and
  confirmed with actual Shift+F10 on Wayland.
- [#897] records the delayed wallet-unlock recovery limitation and its
  recommendation. The exact dependency interaction remains unconfirmed.
- Pointer injection did not provide verified native coverage. No bookmark
  persistence claim is made from the unsuccessful pointer attempt.
- Human comprehension, announcement quality, native pointer behavior, untested
  desktop environments, translated visual layouts and real
  multi-monitor/Activity setups remain outside this representative run.

## Repeating the walkthroughs

Use the [development build instructions](../development/README.md) and a
disposable Plasma session. Prepare separate source and target directories with
known small files. For first-run checks, start a separate application only after
closing any existing instance, and supply empty private HOME/XDG storage roots.
Do not point these checks at an ordinary profile or trash.

Follow the numbered first-run steps, then the experienced workflow table.
Confirm filesystem contents after cancellation, copy, move, undo and delete; do
not infer them from action activation alone. Run Orca with `--debug-file` only
on non-secret fixtures, and distinguish generated speech text from a human
listening assessment. Use synthetic loopback services for the
[privacy scenarios](privacy.md), not production credentials.

[#471]: https://github.com/mikepadiernos/plasma-opus/issues/471
[#472]: https://github.com/mikepadiernos/plasma-opus/issues/472
[#491]: https://github.com/mikepadiernos/plasma-opus/issues/491
[#893]: https://github.com/mikepadiernos/plasma-opus/issues/893
[#897]: https://github.com/mikepadiernos/plasma-opus/issues/897
