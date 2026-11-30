# M32.01 Integration validation

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Acceptance index](https://img.shields.io/badge/acceptance-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #808](https://img.shields.io/badge/issue-%23808-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/808)
![M32.01 Integration validation](https://img.shields.io/badge/M32.01-Integration%20validation-8957e5?style=flat-square)
![Acceptance record](https://img.shields.io/badge/acceptance-record-6e7781?style=flat-square)

**Goal:** validate KIO and remote locations, mounts, Plasma and KWin, the
system file chooser portal, Nextcloud, cloud sync and the Plasma Impresario
handoff together, including missing, disabled and failing components, and
record the combinations that could not be exercised ([#808][issue-808]).

> [!NOTE]
> This record maps code paths to automated tests. Results of the run in the
> headless container are under [Container results](#container-results).
> Checks that need a Plasma session,
> KWin, xdg-desktop-portal, a real server or a real Plasma Impresario install
> stay in [pending tasks][todo].

## Contents

- [Method](#method)
- [Integration coverage](#integration-coverage)
  - [KIO and remote locations](#kio-and-remote-locations)
  - [Online accounts](#online-accounts)
  - [Mounts](#mounts)
  - [Plasma services](#plasma-services)
  - [KWin](#kwin)
  - [System file chooser portal](#system-file-chooser-portal)
  - [Nextcloud](#nextcloud)
  - [Cloud sync](#cloud-sync)
  - [Plasma Impresario handoff](#plasma-impresario-handoff)
  - [Conditional skips](#conditional-skips)
- [Combined scenarios](#combined-scenarios)
- [Container results](#container-results)
- [Not exercised](#not-exercised)
- [Gaps and findings](#gaps-and-findings)

## Method

Each integration is reviewed in four states:

| State     | Meaning                                                                             |
| --------- | ----------------------------------------------------------------------------------- |
| Available | The component is installed, running and enabled.                                    |
| Missing   | A worker, program, D-Bus service, Plasma module or server feature is not present.   |
| Disabled  | The component is present but turned off by a Plasma Opus setting or the system.     |
| Failing   | The component is present and enabled, but a request fails, times out or is refused. |

- Tests are written as `file::function`, where `file` is `tests/file.cpp`.
  "Not covered" means no automated test exercises that state.
- Code references point to the current checkout of `feature/M32-refinements`
  and were read, not run. Statements marked _inference_ were not confirmed by
  a test.
- The container runs Fedora 44 with Qt 6.11.2 and KDE Frameworks 6.32 under
  `QT_QPA_PLATFORM=offscreen`. It has no Plasma session, KWin,
  xdg-desktop-portal or Baloo, and a session D-Bus only where a test starts
  one. Most tests replace Plasma services with fakes, so they exercise Plasma
  Opus's handling of each state rather than the service itself.

## Integration coverage

Integration designs: [KDE Plasma](../integrations/kde-plasma.md),
[Nextcloud](../integrations/nextcloud.md) and
[Plasma Impresario](../integrations/plasma-impresario.md). Known limitations:
[Remote and cloud access][cav-remote], [Plasma services][cav-plasma],
[Devices, packages and KWin][cav-kwin], [Mail and Plasma
Impresario][cav-mail], [Nextcloud integration][cav-nextcloud] and
[Integration settings][cav-settings].

### KIO and remote locations

- **Entry points:** `src/core/remoteprofiles.cpp` (saved connections,
  `networkUrl`), `src/app/folderview.cpp` (listing), `src/app/pane.cpp` and
  `src/app/mainwindow.cpp` (workspace restore), remote previews.
- **Detection:** `isKnownProtocol` asks `KProtocolInfo` whether a worker is
  installed; `unavailableReason` explains a missing `sftp`, `smb` or `ftps`
  worker.
- **Missing:** the connection dialog reports the missing worker. A restored
  workspace tab whose worker is missing is labelled "(no _protocol_ provider)"
  (`mainwindow.cpp:1495`).
- **Disabled:** network discovery can be turned off in the settings, which
  hides the network entry.
- **Failing:** `folderview.cpp:847` turns off KIO's automatic error dialogs;
  listing errors are emitted as `listingFailed` (`folderview.cpp:1033-1036`)
  and shown in the pane's status line (`pane.cpp:592`).

| Component         | Available                                                                                                                                                                    | Missing                                                                                                                                                                                         | Disabled                                                          | Failing                                                                                                                         |
| ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| Saved connections | `remoteprofilestest::validatesProfiles`; `remoteprofilesdialogtest::addsEditsAndRemovesProfiles`; `integrationsettingstest::connectionsTabSavesRemoteConnectionsImmediately` | `remoteprofilestest::reportsMissingWorkers`; `remoteprofilesdialogtest::reportsMissingWorkers`; `integrationsettingstest::reportsMissingWalletManager` (skips when KWalletManager is installed) | `integrationsettingstest::discoverySettingShowsOrHidesTheNetwork` | `remoteprofilestest::warnsAboutUnencryptedWebDav` (warning, not failure)                                                        |
| Remote previews   | `remotepreviewtest::remoteContentAndCleanup` (local HTTP server)                                                                                                             | Not covered                                                                                                                                                                                     | Not covered                                                       | `remotepreviewtest::remoteContentAndCleanup` (missing file); `remotepreviewtest::obsoleteRemoteResponseDoesNotReplaceSelection` |
| Pane listing      | Not covered against a remote worker                                                                                                                                          | Not covered                                                                                                                                                                                     | Not applicable                                                    | `mainwindowtest::aFolderThatCannotBeListedIsReportedInTheStatusBar` (missing local folder); remote worker failure not covered   |
| Workspace restore | Not covered                                                                                                                                                                  | Not covered (`mainwindow.cpp:1495`)                                                                                                                                                             | Not applicable                                                    | Not covered                                                                                                                     |

### Online accounts

- **Entry point:** `src/core/onlineaccounts.cpp` turns KAccounts entries into
  Google Drive, WebDAV and Nextcloud locations.
- **Missing, disabled and failing:** `onlineaccounts.cpp:117-141` explains a
  missing `kio-gdrive` or WebDAV worker, a missing host, a disabled account or
  service, an account without a file service and a build without KAccounts.

| Component       | Available                                                            | Missing                                                                                                                                                           | Disabled                                                | Failing                                                                                                               |
| --------------- | -------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------- |
| Online accounts | `onlineaccountstest::readsAccountDatabase` (skips without KAccounts) | `onlineaccountstest::googleDriveNeedsKioGdrive`; `onlineaccountstest::missingWebDavWorker`; `onlineaccountstest::unsupportedBuildExplains` (skips with KAccounts) | `onlineaccountstest::disabledAccountOrService`          | `onlineaccountstest::missingHost`; `onlineaccountstest::noFileService`; `onlineaccountsmenutest::emptyAndErrorStates` |
| Pane targeting  | Not covered                                                          | Not applicable                                                                                                                                                    | `onlineaccountsmenutest::otherPaneDisabledInSinglePane` | Not covered                                                                                                           |

### Mounts

- **rclone:** `src/core/rclone.cpp` reports "rclone is not installed"
  (`rclone.cpp:331,377,402`), mount and serve failures, timeouts, and stops
  its mounts at quit.
- **Remote drives:** `src/core/remotemounts.cpp` mounts through KIO FUSE,
  `sshfs`, `davfs2` or CIFS. `unavailableReason` checks each program with
  `findExecutable`; `defaultKioFuseMount` (`remotemounts.cpp:117-126`) checks
  for the `org.kde.KIOFuse` D-Bus service and reports "KIO FUSE is not
  installed".
- **Mount manager:** `src/app/mountbackend.cpp` (`SystemMountBackend`, Solid
  and UDisks2) and `src/core/mounttable.cpp`. Missing `mount`, `fusermount`
  or `umount` programs give "The mount tools are not installed"
  (`mountbackend.cpp:374-390`); a vanished device is reported as no longer
  available (`mountbackend.cpp:305`).

| Component            | Available                                                                                                                                           | Missing                                                                                                       | Disabled                                                                                                                                                            | Failing                                                                                                                                                                                                                                     |
| -------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| rclone               | `rclonetest::listsRemotesInTheBackground`; `integrationsettingstest::rcloneTabChoosesRemotesAndHowToOpenThem`                                       | `rclonetest::reportsMissingRclone`                                                                            | Not covered                                                                                                                                                         | `rclonetest::reportsMountFailures`; `rclonetest::timesOutAndStopsRclone`; `rclonetest::reportsServeFailures`; `rclonetest::stopsMountsAtQuit`                                                                                               |
| Remote drives        | `remotemountstest::mountsThroughKioFuse` (injected mounter); `remotemountstest::mountsAtLogin`; `remotemountdialogtest::offersTheProtocolsBackends` | `remotemountstest::reportsMissingTools`; real KIO FUSE service check not covered (`remotemounts.cpp:117-126`) | `remotemountstest::keepsMountsAfterQuittingWhenAsked`                                                                                                               | `remotemountstest::mountsThroughKioFuse` ("Access denied"); `remotemountstest::reportsSshfsFailures`; `remotemountstest::refusesFoldersThatArentEmpty`; `remotemountstest::requiresUserFstabEntries`; `remotemountstest::stopsMountsAtQuit` |
| Mount manager        | `mountmanagerdialogtest::listsFileSystemsWithTheirUsage`; `mountmanagerdialogtest::windowMenuOpensAndMountsFileSystems` (fake backend)              | Not covered (`mountbackend.cpp:374-390`, `:305`)                                                              | `mounttabletest::hidesSystemMounts`; `mountmanagerdialogtest::enablesOnlyPossibleOperations`; `integrationsettingstest::mountManagerTabChoosesTheListedFileSystems` | `mountmanagerdialogtest::reportsFailures`; `mountmanagerdialogtest::describesErrors`; `mounttabletest::recognizesBusyErrors`                                                                                                                |
| Mount classification | `mounttabletest::classifiesKinds`                                                                                                                   | Not applicable                                                                                                | Not applicable                                                                                                                                                      | FUSE mounts classified as remote is planned in [#748][issue-748]                                                                                                                                                                            |

`SystemMountBackend` itself has no test: every mount manager test uses
`FakeMountBackend`.

### Plasma services

- **Activities:** `src/app/activitycontroller.cpp:18-27` treats the service
  as available only when `KActivities::Consumer` reports `Running`; otherwise
  it shows "The Plasma Activities service is not running." (`:217`) and keeps
  existing associations. `activityreporting.cpp:40-54` reports usage only when
  `reportActivityUsage` is on.
- **Tray and global shortcut:** `src/app/desktoptray.cpp:34-44` asks
  `org.kde.StatusNotifierWatcher` whether a host is registered and
  `:126-127` checks `org.kde.kglobalaccel`; `src/core/traypolicy.cpp` decides
  whether closing or starting hidden is safe.
- **KRunner:** `src/runner/opusrunner.cpp` rereads the settings on each run
  and leaves out disabled or vanished targets. `launchOpus` (`:51-71`) only
  logs a warning when `opus-file-manager` is not found.
- **Notifications:** `main.cpp:142` uses `KUiServerV2JobTracker` for file
  operations.
- **Default file manager:** `FileManager1` service, default-handler request
  and settings.
- **KDE Connect, Plasma Vault and Baloo:** each reports a missing service;
  Baloo also reports disabled indexing and a missing `baloosearch`
  (`mainwindow.cpp:2744-2753`).

| Service              | Available                                                                                                                         | Missing                                                                                                                                                                                                                                                                                                         | Disabled                                                                                                                                                                                                        | Failing                                                                                                           |
| -------------------- | --------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------- |
| Activities           | `activitycontrollertest::reportsVisitedFoldersAndOpenedFiles` (fake service)                                                      | `activitycontrollertest::keepsAssociationsOfRemovedActivities`; `activitycontrollertest::editorKeepsAssociationsWithoutTheService`; `activitycontrollertest::warnsAboutMissingParts`; `activityassociationstest::reportsMissingWorkspacesAndFolders`; `integrationsettingstest::reportsMissingActivitySettings` | `activitycontrollertest::respectsTheSettings`; `activitycontrollertest::reportsVisitedFoldersAndOpenedFiles`                                                                                                    | Not covered                                                                                                       |
| Tray                 | `desktoptraytest::trayMenuOpensCloudSync`; `desktoptraytest::trayMenuHidesCloudActivityWhenAsked`                                 | `desktoptraytest::closesWithoutTrayHostOrSetting`; `desktoptraytest::toggleMinimizesWithoutATrayHost`; `desktoptraytest::startsShownWithoutTheSettingOrATray`; `traypolicytest::hidesOnlyWithAnIconAndHost`                                                                                                     | `desktoptraytest::startsShownWithoutProbingTheTrayHost`; `desktoptraytest::closesWithoutTrayHostOrSetting`                                                                                                      | Not covered                                                                                                       |
| Global shortcut      | `traypolicytest::shortcutStatusFollowsTheSettingServiceAndKey`                                                                    | `traypolicytest::shortcutStatusFollowsTheSettingServiceAndKey`; `integrationsettingstest::reportsMissingShortcutSettings`                                                                                                                                                                                       | `desktoptraytest::globalShortcutFollowsTheSetting`                                                                                                                                                              | Not covered                                                                                                       |
| KRunner              | `opusrunnertest::runsOnlyTargetsThatStillExist` (injected launcher)                                                               | `integrationsettingstest::reportsMissingPlasmaSearchSettings`; missing `opus-file-manager` not covered (`opusrunner.cpp:57-59`)                                                                                                                                                                                 | `opusrunnertest::respectsTheSettingsAfterTeardown`; `opusrunnertest::leavesOutWhatIsTurnedOffOrHidden`; `runnermatchestest::offersOnlyWhatIsEnabled`; `integrationsettingstest::krunnerTabChoosesWhatIsOffered` | `runnermatchestest::leavesOutMissingLocalFolders`; `runnermatchestest::idsAndTextNeverExposeCredentials`          |
| Notifications        | `operationjobtest::defaultTrackerIsUsed`; `operationjobtest::cancelFromPlasmaCallsHandlerOnce`                                    | `integrationsettingstest::reportsMissingNotificationSettings`; missing job view server not covered                                                                                                                                                                                                              | `operationjobtest::reportingFollowsTheSettings`                                                                                                                                                                 | Not covered                                                                                                       |
| Default file manager | `filemanagerservicetest::exportsTheInterfaceOnTheBus` (skips without a bus); `filemanagerservicetest::claimsTheNameOnAPrivateBus` | `defaultfilemanagertest::refusesWhenPlasmaOpusIsNotInstalled`; `integrationsettingstest::cannotSetTheDefaultWhenNotInstalled`                                                                                                                                                                                   | `filemanagerrequesttest::claimsOnlyAsDefaultFolderHandler`; `defaultfilemanagertest::reportsADesktopSpecificOverride`                                                                                           | `filemanagerservicetest::showItemsReportsMissingItems`; `filemanagerservicetest::invalidUrisAreIgnoredVisibly`    |
| KDE Connect          | Not covered                                                                                                                       | `kdeconnectsharedialogtest::reportsAMissingService`                                                                                                                                                                                                                                                             | `kdeconnectsharedialogtest::windowHidesTheActionWhenSharingIsOff`                                                                                                                                               | `kdeconnectsharedialogtest::reportsNoPairedOrReachableDevice`; `kdeconnectsharedialogtest::reportsAFailedRequest` |
| Plasma Vault         | `plasmavaultstest::talksToPlasmaVault` (skips without a bus or `kded6`)                                                           | `plasmavaultmenutest::reportsAnUnavailableService`                                                                                                                                                                                                                                                              | Not covered                                                                                                                                                                                                     | `plasmavaultmenutest::failedOpeningIsReported`; `plasmavaultmenutest::closingAVaultInUseAsksFirst`                |
| Baloo                | Not covered (no Baloo in the container)                                                                                           | `indexstatustest::reportsUnavailableAndDisabled`; `integrationsettingstest::reportsMissingFileSearchSettings`; missing `baloosearch` not covered                                                                                                                                                                | `indexstatustest::reportsUnavailableAndDisabled`; `indexstatusdialogtest::warnsWhenIndexingIsOff`                                                                                                               | Not covered                                                                                                       |

### KWin

- **Entry points:** `src/app/kwinintegration.cpp`, the bundled KWin script
  and the drop-down window.
- **Detection:** `kwinintegration.cpp:56` checks that `org.kde.KWin` is
  registered. `:202-220` maps the result to `KWinUnavailable`,
  `ScriptingUnavailable`, `NotInstalled`, `Disabled` and `NotRunning`.
- **Failing:** package installation and D-Bus failures produce messages at
  `kwinintegration.cpp:49` and `:339`. The script stays passive when Plasma
  Opus is not running.

| Component   | Available                                                                                                                   | Missing                                                                                                                                                                                    | Disabled                                                                                                                             | Failing                                                                                                                                                                                         |
| ----------- | --------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| KWin script | `kwinintegrationtest::installsEnablesAndRemovesTheScript`; `kwinscriptjstest::syncsWhenANewPlasmaOpusStarts` (fake backend) | `kwinintegrationtest::reportsItsStatus`; `kwinscripttest::mapsStateToStatus`; `kwinintegrationtest::mainWindowOffersTheIntegration`; `integrationsettingstest::reportsMissingKWinSettings` | `kwinintegrationtest::requestsSyncOnlyWhenTheScriptIsEnabled`; `integrationsettingstest::kwinTabManagesTheScriptAndWindowManagement` | `kwinintegrationtest::ignoresMalformedPlacementsAndMissingWorkspaces`; `kwinscriptjstest::staysPassiveWithoutPlasmaOpus`; package and D-Bus failures not covered (`kwinintegration.cpp:49,339`) |
| Drop-down   | Not covered                                                                                                                 | Not covered                                                                                                                                                                                | `kwinintegrationtest::dropDownWindowTogglesTheWindow` (notice when disabled)                                                         | Not covered                                                                                                                                                                                     |

### System file chooser portal

- **Entry points:** `src/core/portalsetup.cpp` (setup state, portal service
  check, KDE configuration, change and restart), `src/core/filechooser.cpp`
  (start folder), `src/portal/chooserdialog.cpp` and
  `src/portal/filechooserportal.cpp`.
- **Detection:** `portalServiceAvailable` and the portal configuration state;
  the KDE configuration is read only on Plasma.
- **Missing:** a missing helper or portal service is reported and setup is
  completed or restored without it.
- **Start folder:** `filechooser.cpp:265-275` falls back to the home folder
  when the remembered folder is remote or no longer exists. A folder
  suggested by the application is used without that check (_inference_: an
  application that suggests a deleted folder gets an empty view).
- **Failing:** `chooserdialog.cpp:336-352` refuses a remote selection with
  "not a local file". A folder that cannot be listed shows "This location
  could not be listed." with the reason, and the message is hidden again on
  navigation (fixed in M32.01, see [Gaps and findings](#gaps-and-findings)).

| Component    | Available                                                                                                                   | Missing                                                                                                                                                                                                                         | Disabled                                                                                                                                                          | Failing                                                                                                                                            |
| ------------ | --------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| Portal setup | `integrationsettingstest::setsUpAndRestoresTheFileChooser`                                                                  | `portalsetuptest::reportsAMissingHelper`; `portalsetuptest::readsTheKdeConfigOnlyOnPlasma`; `integrationsettingstest::completesAndRestoresAPartialSetupWithoutThePortal`; `integrationsettingstest::notesASessionOutsidePlasma` | `portalsetuptest::keepsTheUsersChooserAsTheFallback`; `portalsetuptest::restoresAPartialSetup`; `integrationsettingstest::changesNothingWhenTheRestartIsCanceled` | `portalsetuptest::reportsPartialSetup`; `portalsetuptest::reportsAFailedChangeWithoutRestarting`; `integrationsettingstest::reportsAFailedRestart` |
| Chooser      | `chooserdialogtest::answersRequestsOnTheBus`; `chooserdialogtest::remembersTheLastFolderOnTheBus` (both skip without a bus) | `filechoosertest::choosesTheStartFolder` (missing remembered folder)                                                                                                                                                            | `integrationsettingstest::forgetsTheRememberedFolders`                                                                                                            | `chooserdialogtest::reportsALocationThatCannotBeListed` (dialog level, no bus needed); remote selection not covered (`chooserdialog.cpp:336-352`)  |
| Start folder | `filechoosertest::remembersTheLastFolderPerApplication`; `chooserdialogtest::startsInTheLastFolderWhenNoneIsSuggested`      | `filechoosertest::choosesTheStartFolder`                                                                                                                                                                                        | Not applicable                                                                                                                                                    | Missing suggested folder not covered (`filechooser.cpp:267-270`)                                                                                   |

### Nextcloud

- **Entry points:** `src/core/nextcloudclient.cpp`, `nextcloudaccount`,
  `nextcloudassets`, `nextcloudphotos`, `nextcloudshares`,
  `nextcloudorganize` and `nextclouddesktop`; the main window gates each
  feature on its setting (`mainwindow.cpp:6689-7311`).
- **Detection:** credentials come from `KPasswdServerClient`
  (`nextcloudclient.cpp:439-457`); server capabilities decide which features
  are offered. `nextclouddesktop.cpp:64-102` reads the desktop client's
  configuration and socket without changing them.
- **Missing:** `errorMessage` (`nextcloudclient.cpp:348-381`) explains a
  missing WebDAV worker (`:377`), missing sign-in, and missing server apps
  such as Photos or sharing. The desktop client reports "isn't running"
  (`nextclouddesktop.cpp:228`).
- **Disabled:** settings turn off server previews, permission checks,
  metadata, favourites and tags, shares, the desktop client menu and status,
  and Photos.
- **Failing:** unreachable servers, expired access and HTTP errors are mapped
  to messages. If the permission check fails, nothing is disabled and the
  server decides (`mainwindow.cpp:7310`).
- **Not implemented:** Calendar, Maps, Deck and Notes are only considered in
  the design, so they have no states to validate.

| Component             | Available                                                                                                                                                                              | Missing                                                                                                                                                                                             | Disabled                                                                                                                              | Failing                                                                                                                                                                                                                                                                                                                                                                        |
| --------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Accounts and sign-in  | `nextcloudaccounttest::onlineAccountsProvideNextcloudStorage`; `nextcloudaccountsdialogtest::checkShowsTheServerStatus`                                                                | `nextcloudclienttest::checkReportsExpiredAccessAndMissingSignIn`; `nextcloudaccountsdialogtest::emptyStateExplainsHowToAddAnAccount`; missing WebDAV worker not covered (`nextcloudclient.cpp:377`) | `nextcloudaccountsdialogtest::onlineAccountsAreListedButNotRemoved`; `integrationsettingstest::nextcloudTabSetsTheIntegrationChoices` | `nextcloudclienttest::unreachableServersAreReported`; `nextcloudclienttest::errorsAreMapped`; `nextcloudclienttest::loginFlowCanBeCancelledAndTimesOut`; `nextcloudclienttest::appPasswordsCanBeRevoked`; `nextcloudaccountsdialogtest::signInCanBeCancelled`; `nextcloudaccounttest::unsafeServerAddressesAreRefused`; `nextcloudaccounttest::invalidSavedAccountsAreSkipped` |
| Browsing permissions  | `nextcloudaccountsdialogtest::browsingRespectsServerPermissions`                                                                                                                       | Not covered                                                                                                                                                                                         | `nextcloudaccountsdialogtest::browsingRespectsServerPermissions`                                                                      | Not covered (`mainwindow.cpp:7310`)                                                                                                                                                                                                                                                                                                                                            |
| Previews and metadata | `nextcloudpreviewtest::mainWindowFollowsThePreviewAndMetadataSettings`                                                                                                                 | `nextcloudpreviewtest::missingServerPreviewDownloadsTheFile`                                                                                                                                        | `nextcloudpreviewtest::mainWindowFollowsThePreviewAndMetadataSettings`                                                                | `nextcloudpreviewtest::missingServerPreviewDownloadsTheFile` (falls back to the file)                                                                                                                                                                                                                                                                                          |
| Photos                | `nextcloudphotosdialogtest::mainWindowFollowsThePhotosSettings`                                                                                                                        | `nextcloudphotostest::missingPhotosAppIsReported`; `nextcloudphotosdialogtest::missingPhotosAppIsReported`                                                                                          | `nextcloudphotosdialogtest::mainWindowFollowsThePhotosSettings`                                                                       | Not covered                                                                                                                                                                                                                                                                                                                                                                    |
| Shares                | `nextcloudsharestest::creatingSendsTheFormOnce`; `nextcloudsharestest::updatingSendsAPutToTheShare`; `nextcloudsharestest::revokingDeletesOnlyTheShare` (skip without the HTTP worker) | `nextcloudsharestest::errorsAndUnavailableSharing`; `nextcloudsharesdialogtest::unavailableSharingIsReported`                                                                                       | `nextcloudsharesdialogtest::sendingALinkIsGatedAndReviewed`                                                                           | `nextcloudsharestest::errorsAndUnavailableSharing`                                                                                                                                                                                                                                                                                                                             |
| Favourites and search | Not covered against a real server                                                                                                                                                      | `nextcloudorganizedialogtest::unavailableFeaturesAreDisabled`                                                                                                                                       | `integrationsettingstest::nextcloudTabSetsTheIntegrationChoices`                                                                      | `nextcloudorganizedialogtest::searchReportsTruncatedResults` (partial results)                                                                                                                                                                                                                                                                                                 |
| Desktop client        | `nextclouddesktoptest::readsTheConfigurationWithoutChangingIt`                                                                                                                         | `nextclouddesktoptest::reportsAClientThatIsntRunning`; `nextclouddesktopmenutest::mainWindowOffersTheClientOnlyWhenConfigured` (skips when the client is installed)                                 | `nextclouddesktopmenutest::statusIsNotAskedWhenTurnedOff`                                                                             | `nextclouddesktopmenutest::emptyAndDamagedConfigurations`                                                                                                                                                                                                                                                                                                                      |

### Cloud sync

- **Entry points:** `src/core/cloudsync.cpp` (pairs, engines, error
  classification), `src/core/cloudsyncrunner.cpp` (runs and scheduling) and
  `src/app/cloudsyncdialog.cpp`.
- **Detection:** `managingEngine` recognises folders managed by the
  Nextcloud, ownCloud, Syncthing and Dropbox clients
  (`cloudsync.cpp:449,719-739`); the dialog warns about them
  (`cloudsyncdialog.cpp:356,429`).
- **Missing:** a run fails when `rclone` is missing
  (`cloudsyncrunner.cpp:795-796`) or a local or remote folder disappears
  (`:313,379`); a missing remote folder is created on the first run.
- **Disabled:** pairs can be paused and background runs turned off.
- **Failing:** `classifyError` maps `ERR_CANNOT_CONNECT` and
  `ERR_UNKNOWN_HOST` to the Offline outcome (`cloudsyncrunner.cpp:373-384,
510`). The runner refuses a folder managed by another client
  (`:300-302`).

| Component         | Available                                                                                                | Missing                                                           | Disabled                                                                                               | Failing                                                                                                                                                                                             |
| ----------------- | -------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Pairs and engines | `cloudsynctest::managingEngine`; `cloudsyncdialogtest::pairDialogValidatesTheLocations`                  | `cloudsynctest::pairErrors`                                       | `cloudsynctest::autostart`; `integrationsettingstest::syncTabManagesPairsAndBackgroundSynchronization` | `cloudsynctest::previewAndErrors` (Offline classification); `cloudsynctest::nesting`; managed-folder warning and refusal not covered (`cloudsyncdialog.cpp:356,429`, `cloudsyncrunner.cpp:300-302`) |
| Runner (KIO)      | `cloudsyncrunnertest::missingRemoteIsCreated`; `cloudsyncrunnertest::scheduler` (local `file://` remote) | `cloudsyncrunnertest::missingFoldersAfterSyncFail`                | `cloudactivitydialogtest::pausesTransfersAndBackgroundRuns`                                            | `cloudsyncrunnertest::largeDeletionNeedsReview`; `cloudsyncrunnertest::cancel`; `cloudsyncrunnertest::unreachableRemoteEndsOffline` (expected failure, [#817][issue-817])                           |
| Runner (rclone)   | Not covered                                                                                              | `cloudactivitytest::recordsFailedSyncRunsAndPausesBackgroundRuns` | `cloudactivitytest::recordsFailedSyncRunsAndPausesBackgroundRuns` (pauses background runs)             | `cloudactivitydialogtest::showsAndClearsErrors`                                                                                                                                                     |
| rsync             | Not covered                                                                                              | `rsyncsynctest::reportsMissingProgram`                            | Not covered                                                                                            | `rsyncsynctest::cancelsRuns`                                                                                                                                                                        |

### Plasma Impresario handoff

Plasma Impresario has no file handoff API
([design](../integrations/plasma-impresario.md)). Plasma Opus integrates with
it through `mailto:` and the default mail client, the `FileManager1` service
and Plasma Activities.

- **Entry points:** `src/core/mailhandoff.cpp` (`preferredClient`,
  `ignoresAttachments`, `classifyDrop`), `src/app/sendbyemaildialog.cpp`,
  the drop handler in `folderview.cpp:2617-2632` and `mailpreview.cpp`.
- **Detection:** the default mail client's desktop file;
  `io.github.mikepadiernos.plasma_impresario.desktop` is flagged as a client
  that ignores attachments.
- **Missing:** without a mail client, Send by Email reports it.
- **Disabled:** remote files are skipped when local copies are off; mail
  previews can be turned off.
- **Failing:** a failed local copy stops before the composer opens. A
  `KEMailClientLauncherJob` error finishes the dialog
  (`sendbyemaildialog.cpp:425-436`); in a sandbox the Email portal is used
  instead (`:439-460`). Drops of private mail references
  (`application/x-trojita-*`) are refused.

| Component         | Available                                                                                                                                     | Missing                                                                                                                                                      | Disabled                                                                                                                                                                                | Failing                                                                                                                                               |
| ----------------- | --------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| Send by Email     | `integrationsettingstest::mailTabChoosesTheClientAndSendByEmail` (fake Impresario); `sendbyemaildialogtest::copiesRemoteFilesOnlyWithConsent` | `sendbyemaildialogtest::reportsAMissingMailClient` (skips when a client is registered); `integrationsettingstest::reportsMissingDefaultApplicationsSettings` | `sendbyemaildialogtest::skipsRemoteFilesWhenLocalCopiesAreOff`; `mailhandofftest::skipsRemoteFilesWhenLocalCopiesAreOff`; `integrationsettingstest::mailTabSkipsOrAsksAboutRemoteFiles` | `sendbyemaildialogtest::reportsAFailedCopyWithoutOpeningTheComposer`; launcher failure and Email portal not covered (`sendbyemaildialog.cpp:425-460`) |
| Impresario client | `mailhandofftest::flagsClientsThatIgnoreAttachments`; `sendbyemaildialogtest::warnsWhenTheClientIgnoresAttachments`                           | `sendbyemaildialogtest::reportsAMissingMailClient`                                                                                                           | Not applicable                                                                                                                                                                          | Not covered                                                                                                                                           |
| Mail drops        | `mailhandofftest::classifiesDrops`                                                                                                            | Not applicable                                                                                                                                               | Not applicable                                                                                                                                                                          | `settingstest::refusesPrivateMailReferenceDrops`; `mailhandofftest::stripsPrivateMailReferences`                                                      |
| Mail previews     | Not covered                                                                                                                                   | Not applicable                                                                                                                                               | `mailpreviewtest::showsMailFilesAsTextWhenMailPreviewsAreOff`                                                                                                                           | `mailpreviewtest::reportsMessagesThatChanged`                                                                                                         |

### Conditional skips

Some tests skip when the container lacks, or unexpectedly has, a component.
A skip leaves the cell above unverified for that run.

| Test or group                                                                           | Skips when                                           |
| --------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| `nextcloudorganizedialogtest`, `nextcloudphotosdialogtest`, `nextcloudsharesdialogtest` | The WebDAV worker is missing (`SKIP_WITHOUT_WEBDAV`) |
| `nextcloudaccountsdialogtest::browsingRespectsServerPermissions`                        | The WebDAV worker is missing                         |
| `nextcloudpreviewtest` main window tests                                                | The WebDAV worker is missing                         |
| Creating, updating and revoking tests in `nextcloudsharestest`                          | The HTTP worker is missing                           |
| `onlineaccountstest::readsAccountDatabase`                                              | Built without KAccounts                              |
| `onlineaccountstest::unsupportedBuildExplains`                                          | Built with KAccounts                                 |
| `integrationsettingstest::reportsMissingWalletManager`                                  | KWalletManager is installed                          |
| `sendbyemaildialogtest::reportsAMissingMailClient`                                      | A mail client is registered                          |
| `nextclouddesktopmenutest::mainWindowOffersTheClientOnlyWhenConfigured`                 | The Nextcloud desktop client is installed            |
| `filemanagerservicetest::exportsTheInterfaceOnTheBus`, `chooserdialogtest` bus tests    | No session D-Bus                                     |
| `plasmavaultstest::talksToPlasmaVault`                                                  | No session D-Bus or `kded6`                          |

## Combined scenarios

Status: **Covered** when a named test drives both integrations together,
**Partial** when each side is tested separately, and **Not exercised**
otherwise.

| #   | Combination                                                                             | Expected behaviour (from code)                                                               | Tests                                                                                                                               | Status                                                                   |
| --- | --------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| C1  | Nextcloud share link sent by email                                                      | Link creation is gated and reviewed before the mail client opens                             | `nextcloudsharesdialogtest::sendingALinkIsGatedAndReviewed`                                                                         | Covered                                                                  |
| C2  | Online Accounts provide a Nextcloud account                                             | The account is listed as storage but cannot be removed from Plasma Opus                      | `nextcloudaccounttest::onlineAccountsProvideNextcloudStorage`; `nextcloudaccountsdialogtest::onlineAccountsAreListedButNotRemoved`  | Covered                                                                  |
| C3  | Remote KIO folder reported to Activities                                                | Visited remote folders are reported without the password                                     | `activitycontrollertest::reportsVisitedFoldersAndOpenedFiles`                                                                       | Covered                                                                  |
| C4  | KRunner offers a folder on a mount that is gone                                         | The missing folder is left out                                                               | `runnermatchestest::leavesOutMissingLocalFolders`                                                                                   | Covered                                                                  |
| C5  | Portal chooser whose remembered folder was on a missing mount                           | The chooser starts in the home folder                                                        | `filechoosertest::choosesTheStartFolder`                                                                                            | Covered                                                                  |
| C6  | Portal setup without xdg-desktop-portal or outside Plasma                               | Setup completes or restores and notes the session                                            | `integrationsettingstest::completesAndRestoresAPartialSetupWithoutThePortal`; `integrationsettingstest::notesASessionOutsidePlasma` | Covered                                                                  |
| C7  | Impresario not installed while Send by Email is triggered                               | Missing mail client is reported                                                              | `sendbyemaildialogtest::reportsAMissingMailClient`                                                                                  | Covered (skips if a client is registered)                                |
| C8  | Impresario as the default client with attachments                                       | The user is warned that attachments are ignored                                              | `sendbyemaildialogtest::warnsWhenTheClientIgnoresAttachments`                                                                       | Covered                                                                  |
| C9  | Impresario attachment dragged into a pane                                               | Private mail reference drops are refused                                                     | `settingstest::refusesPrivateMailReferenceDrops`                                                                                    | Covered                                                                  |
| C10 | KWin script running without Plasma Opus                                                 | The script stays passive and syncs when Plasma Opus starts                                   | `kwinscriptjstest::staysPassiveWithoutPlasmaOpus`; `kwinscriptjstest::syncsWhenANewPlasmaOpusStarts`                                | Covered                                                                  |
| C11 | Tray menu opens cloud sync activity                                                     | The tray menu opens or hides cloud sync entries                                              | `desktoptraytest::trayMenuOpensCloudSync`; `desktoptraytest::trayMenuHidesCloudActivityWhenAsked`                                   | Covered                                                                  |
| C12 | `rclone` missing while scheduled sync runs                                              | The run fails and background runs pause                                                      | `cloudactivitytest::recordsFailedSyncRunsAndPausesBackgroundRuns`                                                                   | Covered                                                                  |
| C13 | Remote folder of a sync pair disappears during sync                                     | The run fails with a missing-folder message                                                  | `cloudsyncrunnertest::missingFoldersAfterSyncFail`                                                                                  | Covered                                                                  |
| C14 | Sync pair inside a Nextcloud desktop client folder                                      | The dialog warns and the runner refuses the folder                                           | `cloudsynctest::managingEngine` (detection only)                                                                                    | Partial                                                                  |
| C15 | Plasma session absent, so Activities, tray, global shortcut and KRunner are unavailable | Each feature reports its missing service; the window still works                             | Per-service fakes in the Plasma services table; GUI tests run without Plasma (_inference_)                                          | Partial                                                                  |
| C16 | Nextcloud server unreachable while a sync pair to it runs                               | The run should end Offline; it currently reports a missing remote folder ([#817][issue-817]) | `cloudsynctest::previewAndErrors` classifies the error; `cloudsyncrunnertest::unreachableRemoteEndsOffline` (expected failure)      | Partial                                                                  |
| C17 | Remote KIO folder in one pane and a sync pair's local folder in the other               | Both panes list independently; transfers use KIO jobs                                        | None                                                                                                                                | Not exercised (no remote worker test fixture for panes)                  |
| C18 | Copy or move between a remote pane and a local pane                                     | KIO job with progress in Plasma notifications                                                | None                                                                                                                                | Not exercised (needs a remote worker fixture; notifications need Plasma) |
| C19 | Portal chooser on an unmounted or failing location                                      | "This location could not be listed." with the reason                                         | `chooserdialogtest::reportsALocationThatCannotBeListed`                                                                             | Partial (dialog level; end to end needs xdg-desktop-portal)              |
| C20 | Portal chooser selection on a remote location                                           | The selection is refused as not local                                                        | None                                                                                                                                | Not exercised (dialog-level test is cheap)                               |
| C21 | Workspace with a remote tab whose KIO worker is missing                                 | The tab is restored as "(no _protocol_ provider)"                                            | None                                                                                                                                | Not exercised                                                            |
| C22 | Remote drive mounted through KIO FUSE, then opened from KRunner or the chooser          | The mount point behaves as a local folder                                                    | None                                                                                                                                | Not exercised (needs `kio-fuse` and FUSE privileges)                     |
| C23 | Plasma Impresario reveals an attachment through `FileManager1`                          | Plasma Opus opens and selects the file                                                       | `filemanagerservicetest::claimsTheNameOnAPrivateBus` (Plasma Opus side only)                                                        | Not exercised (needs a real Impresario install)                          |
| C24 | Shared Activity context between Plasma Opus and Plasma Impresario                       | Both follow the current activity                                                             | None                                                                                                                                | Not exercised (needs Plasma Activities)                                  |
| C25 | Nextcloud desktop client running with Plasma Opus browsing the same account             | Status and menu come from the client; browsing uses WebDAV                                   | None                                                                                                                                | Not exercised (needs the client and a real server)                       |

## Container results

The full suite passed 213 of 213 tests in the headless container (Fedora 44,
arm64, Qt 6.11.2, KDE Frameworks 6.32, `QT_QPA_PLATFORM=offscreen`, Debug
build, running as root). Skipped functions, by cause:

| Cause                   | Skipped functions                                                                                                                |
| ----------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| No session bus          | Chooser bus tests; `FileManagerService` (2); `PlasmaVaults`; `TerminalLauncher` Yakuake                                          |
| Component not installed | kio-admin; KDE File Associations; KDE File Search settings; TIFF and ExifTool for `editsTiffMetadata`                            |
| Component present       | Online Accounts settings, mpv support and the KAccounts build, whose "missing" tests cannot run while the component is installed |
| Running as root         | `LibraryScan`; `TagLibrary` (2); `MailHandoff`; `PreviewEditing`, where permission checks do not apply to root                   |
| Subprocess probe        | `Translation` (2); the `IndexedSearch` fixture                                                                                   |
| Opt in                  | `workloadbenchmark`, see [Realistic workloads](workloads.md)                                                                     |
| Expected failure        | `cloudsyncrunnertest::unreachableRemoteEndsOffline` ([#817][issue-817])                                                          |

The Nextcloud and WebDAV tests ran without skipping.

## Not exercised

These combinations need an environment the container lacks. Each becomes a
pending task; existing [pending tasks][todo] already record related handoffs.

- **Plasma session:** real Activities, StatusNotifier host, KGlobalAccel,
  KRunner, job notifications and default file manager (C15, C18, C24). See
  [Activity associations][todo-391], [Start hidden in tray][todo-290],
  [Global shortcut][todo-291], [KRunner settings][todo-394],
  [Operation notifications][todo-392] and
  [Default file manager][todo-293].
- **KWin:** installing, enabling and syncing the script and the drop-down
  window. See [KWin script][todo-707], [KWin script settings][todo-709] and
  [Drop-down settings][todo-710].
- **xdg-desktop-portal:** the system chooser end to end, including C19 and
  C20 on a real request. See [System file chooser][todo-286],
  [File chooser settings][todo-292] and [Chooser start folder][todo-750].
- **Real remote server:** remote panes, copies and sync pairs against SFTP,
  SMB or WebDAV (C17, C18), and Nextcloud unreachable during sync (C16). See
  [Remote connection settings][todo-297] and
  [Cloud sync settings][todo-720].
- **Network mounts with privileges:** KIO FUSE, `sshfs`, `davfs2`, CIFS,
  `rclone mount` and UDisks2 mounts (C22). See [Mount manager][todo-703],
  [Remote drive settings][todo-704] and [rclone settings][todo-663].
- **Real Nextcloud server and desktop client:** sign-in, browsing,
  previews, search, Photos, shares and the client menu (C25). See
  [Nextcloud accounts][todo-588], [Nextcloud browsing][todo-365],
  [Nextcloud previews][todo-589], [Nextcloud asset search][todo-590],
  [Nextcloud Photos][todo-671], [Nextcloud shares][todo-591],
  [Nextcloud desktop client][todo-592] and
  [Nextcloud settings][todo-368].
- **Online Accounts and KWallet:** accounts from a real KAccounts database
  and stored credentials. See [Online account settings][todo-371].
- **Real Plasma Impresario install:** Send by Email, attachments, the
  `FileManager1` reveal and shared Activity context (C7 with a real client,
  C23, C24). See [Send by Email][todo-656], [Mail attachments][todo-657],
  [Shared Activity context][todo-659] and
  [Mail client settings][todo-666]. [Combined integrations on
  Plasma][todo-808] covers Impresario on its own and the combinations above.
- **Other Plasma services:** KDE Connect, Plasma Vault and Baloo. See
  [KDE Connect settings][todo-393], [Plasma Vault][todo-654] and
  [Baloo search settings][todo-443].

## Gaps and findings

Missing, disabled or failing states found without a test, in order of risk.
G1, G3 and G5 now have tests:

| #   | Gap                                                     | Code                                       | Cheap headless test or status                                                                         |
| --- | ------------------------------------------------------- | ------------------------------------------ | ----------------------------------------------------------------------------------------------------- |
| G1  | Chooser shows no message when a folder cannot be listed | `src/portal/chooserdialog.cpp:176-200`     | Fixed in M32.01; `chooserdialogtest::reportsALocationThatCannotBeListed`                              |
| G2  | Chooser refuses remote selections                       | `src/portal/chooserdialog.cpp:336-352`     | Select an `http://` or `webdav://` URL and check the "not a local file" error                         |
| G3  | Sync run against an unreachable remote ends Offline     | `src/core/cloudsyncrunner.cpp:373-384,510` | Tested: `cloudsyncrunnertest::unreachableRemoteEndsOffline`, expected failure until [#817][issue-817] |
| G4  | Runner refuses a folder managed by another sync client  | `src/core/cloudsyncrunner.cpp:300-302`     | Fake a Nextcloud client configuration in a temporary home and run a pair inside it                    |
| G5  | Pane status line for a failing listing                  | `src/app/folderview.cpp:1033-1036`         | Tested: `mainwindowtest::aFolderThatCannotBeListedIsReportedInTheStatusBar`                           |
| G6  | Workspace tab with a missing KIO worker                 | `src/app/mainwindow.cpp:1495`              | Restore a workspace with an unknown scheme                                                            |
| G7  | Mail client launcher failure                            | `src/app/sendbyemaildialog.cpp:425-436`    | Register a fake mail client whose executable is missing                                               |
| G8  | KIO FUSE service missing                                | `src/core/remotemounts.cpp:117-126`        | Call `defaultKioFuseMount` on a private bus without `org.kde.KIOFuse`                                 |
| G9  | Mount tools missing in `SystemMountBackend`             | `src/app/mountbackend.cpp:374-390`         | Run with a `PATH` that lacks `mount`, `fusermount` and `umount`                                       |
| G10 | Nextcloud with a missing WebDAV worker                  | `src/core/nextcloudclient.cpp:377`         | Map the worker error through `errorMessage`                                                           |
| G11 | KWin package installation and D-Bus failures            | `src/app/kwinintegration.cpp:49,339`       | Make `FakeKWinBackend` fail installation                                                              |
| G12 | KRunner cannot find `opus-file-manager`                 | `src/runner/opusrunner.cpp:57-59`          | Not cheap: `launchOpus` only logs a warning                                                           |

Findings:

- **Fixed:** the portal chooser did not connect `FolderView::listingFailed`
  (`src/portal/chooserdialog.cpp`), while `folderview.cpp` turns off KIO's
  own error dialogs, so a failing, unmounted or remote location listed as an
  empty folder with no explanation. The chooser now shows the reason
  (`chooserdialogtest::reportsALocationThatCannotBeListed`).
- **Defect:** the WebDAV worker reports a refused connection as "does not
  exist", so a sync run against an unreachable remote ends with a missing
  remote folder instead of Offline ([#817][issue-817]).
  `cloudsyncrunnertest::unreachableRemoteEndsOffline` records it as an
  expected failure.
- **Minor:** when KRunner cannot find `opus-file-manager`,
  `opusrunner.cpp:57-59` only logs a warning, so activating a match does
  nothing visible (_inference:_ the runner API offers no error feedback).
- **Inference:** `filechooser.cpp:267-270` uses a folder suggested by the
  application without checking that it exists, unlike the remembered folder.

[issue-748]: https://github.com/mikepadiernos/plasma-opus/issues/748
[issue-817]: https://github.com/mikepadiernos/plasma-opus/issues/817
[issue-808]: https://github.com/mikepadiernos/plasma-opus/issues/808
[todo]: ../TODO.md
[todo-808]: ../TODO.md#combined-integrations-on-plasma-808
[todo-286]: ../TODO.md#system-file-chooser-on-plasma-286
[todo-290]: ../TODO.md#start-hidden-in-tray-on-plasma-290
[todo-291]: ../TODO.md#global-shortcut-on-plasma-291
[todo-292]: ../TODO.md#file-chooser-settings-on-plasma-292
[todo-293]: ../TODO.md#default-file-manager-on-plasma-293
[todo-297]: ../TODO.md#remote-connection-settings-on-plasma-297
[todo-365]: ../TODO.md#nextcloud-browsing-on-a-real-server-365
[todo-368]: ../TODO.md#nextcloud-settings-on-plasma-368
[todo-371]: ../TODO.md#online-account-settings-on-plasma-371
[todo-391]: ../TODO.md#activity-associations-on-plasma-391
[todo-392]: ../TODO.md#operation-notifications-on-plasma-392
[todo-393]: ../TODO.md#kde-connect-settings-on-plasma-393
[todo-394]: ../TODO.md#krunner-settings-on-plasma-394
[todo-443]: ../TODO.md#baloo-search-settings-on-plasma-443
[todo-588]: ../TODO.md#nextcloud-accounts-on-a-real-server-588
[todo-589]: ../TODO.md#nextcloud-previews-on-a-real-server-589
[todo-590]: ../TODO.md#nextcloud-asset-search-on-a-real-server-590
[todo-591]: ../TODO.md#nextcloud-shares-on-a-real-server-591
[todo-592]: ../TODO.md#nextcloud-desktop-client-on-plasma-592
[todo-654]: ../TODO.md#plasma-vault-on-plasma-654
[todo-656]: ../TODO.md#send-by-email-on-plasma-656
[todo-657]: ../TODO.md#mail-attachments-on-plasma-657
[todo-659]: ../TODO.md#shared-activity-context-on-plasma-659
[todo-663]: ../TODO.md#rclone-settings-on-plasma-663
[todo-666]: ../TODO.md#mail-client-settings-on-plasma-666
[todo-671]: ../TODO.md#nextcloud-photos-on-a-real-server-671
[todo-703]: ../TODO.md#mount-manager-on-plasma-703
[todo-704]: ../TODO.md#remote-drive-settings-on-plasma-704
[todo-707]: ../TODO.md#kwin-script-on-plasma-707-708
[todo-709]: ../TODO.md#kwin-script-settings-on-plasma-709
[todo-710]: ../TODO.md#drop-down-settings-on-plasma-710
[todo-720]: ../TODO.md#cloud-sync-settings-on-plasma-720
[todo-750]: ../TODO.md#chooser-start-folder-on-plasma-750
[cav-kwin]: ../CAVEATS.md#devices-packages-and-kwin
[cav-mail]: ../CAVEATS.md#mail-and-plasma-impresario
[cav-nextcloud]: ../CAVEATS.md#nextcloud-integration
[cav-plasma]: ../CAVEATS.md#plasma-services
[cav-remote]: ../CAVEATS.md#remote-and-cloud-access
[cav-settings]: ../CAVEATS.md#integration-settings
