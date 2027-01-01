include(ECMAddTests)

ecm_add_test(applicationicontest.cpp applicationicontest.qrc
    TEST_NAME applicationicontest
    LINK_LIBRARIES Qt6::Test KF6::IconThemes
    NAME_PREFIX "opusfm-"
    GUI
)
add_test(NAME opusfm-installer COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/installtest.sh ${PROJECT_SOURCE_DIR}/install.sh)
if(OPUSFM_HAVE_MPV)
    add_test(NAME opusfm-mpv-autogen COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/mpvautogentest.sh
        ${PROJECT_SOURCE_DIR} ${Qt6_DIR} ${PKG_CONFIG_EXECUTABLE})
endif()
add_test(NAME opusfm-analysis-runner COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/analysisrunnertest.sh ${PROJECT_SOURCE_DIR}/tools/analysis/run.sh)
add_test(NAME opusfm-strip-ai-attribution COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/stripaiattributiontest.sh ${PROJECT_SOURCE_DIR}/tools/git/strip-ai-attribution.py)

set(opusfm_desktop_file ${PROJECT_BINARY_DIR}/src/app/org.kde.opusfilemanager.desktop)
set(opusfm_metainfo_file ${PROJECT_BINARY_DIR}/src/app/org.kde.opusfilemanager.metainfo.xml)
ecm_add_test(appidentitytest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
add_dependencies(appidentitytest opusfm-metadata)
ecm_add_test(brandingtest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
target_compile_definitions(brandingtest PRIVATE OPUSFM_LOGO_FILE="${PROJECT_SOURCE_DIR}/src/app/branding/plasma-opus-logo.svg")
ecm_add_test(confirmprompttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(startuppresentationtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(startupprofilertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
target_compile_definitions(appidentitytest PRIVATE
    OPUSFM_PROJECT_VERSION="${PROJECT_VERSION}"
    OPUSFM_DESKTOP_FILE="${opusfm_desktop_file}"
    OPUSFM_METAINFO_FILE="${opusfm_metainfo_file}"
)
find_program(APPSTREAMCLI_EXECUTABLE appstreamcli)
if(APPSTREAMCLI_EXECUTABLE)
    add_test(NAME opusfm-appstream-validate COMMAND ${APPSTREAMCLI_EXECUTABLE} validate --no-net --pedantic --explain ${opusfm_metainfo_file})
endif()
find_program(DESKTOP_FILE_VALIDATE_EXECUTABLE desktop-file-validate)
if(DESKTOP_FILE_VALIDATE_EXECUTABLE)
    add_test(NAME opusfm-desktop-file-validate COMMAND ${DESKTOP_FILE_VALIDATE_EXECUTABLE} ${opusfm_desktop_file})
    add_test(NAME opusfm-appimage-desktop-file-validate COMMAND ${DESKTOP_FILE_VALIDATE_EXECUTABLE}
             ${PROJECT_BINARY_DIR}/src/app/org.kde.opusfilemanager.appimage.desktop)
endif()

set(translation_test_catalog ${CMAKE_CURRENT_BINARY_DIR}/translation-locale/fa/LC_MESSAGES/opus-file-manager.mo)
add_custom_command(
    OUTPUT ${translation_test_catalog}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/translation-locale/fa/LC_MESSAGES
    COMMAND ${GETTEXT_MSGFMT_EXECUTABLE} --check -o ${translation_test_catalog} ${CMAKE_CURRENT_SOURCE_DIR}/data/translation/opus-file-manager.po
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/translation/opus-file-manager.po
    VERBATIM
)
add_custom_target(translation-test-catalog DEPENDS ${translation_test_catalog})
set(translation_production_catalog ${CMAKE_CURRENT_BINARY_DIR}/production-locale/fa/LC_MESSAGES/opus-file-manager.mo)
add_custom_command(
    OUTPUT ${translation_production_catalog}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/production-locale/fa/LC_MESSAGES
    COMMAND ${GETTEXT_MSGFMT_EXECUTABLE} --check -o ${translation_production_catalog} ${PROJECT_SOURCE_DIR}/po/fa/opus-file-manager.po
    DEPENDS ${PROJECT_SOURCE_DIR}/po/fa/opus-file-manager.po
    VERBATIM
)
add_custom_target(translation-production-catalog DEPENDS ${translation_production_catalog})
ecm_add_test(translationtest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
add_dependencies(translationtest translation-test-catalog translation-production-catalog opus-file-manager)
target_compile_definitions(translationtest PRIVATE
    OPUSFM_TEST_LOCALE_DIR="${CMAKE_CURRENT_BINARY_DIR}/translation-locale"
    OPUSFM_PRODUCTION_LOCALE_DIR="${CMAKE_CURRENT_BINARY_DIR}/production-locale"
    OPUSFM_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    OPUSFM_EXECUTABLE="$<TARGET_FILE:opus-file-manager>"
)

ecm_add_test(informationtranslationtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(mediadirmodeltest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
add_dependencies(informationtranslationtest translation-test-catalog)
target_compile_definitions(informationtranslationtest PRIVATE
    OPUSFM_TEST_LOCALE_DIR="${CMAKE_CURRENT_BINARY_DIR}/translation-locale"
)

ecm_add_tests(
    actionhelptest.cpp
    activityassociationstest.cpp
    activityusagetest.cpp
    adminauthenticationtest.cpp
    adminmodetest.cpp
    appearancedefaultstest.cpp
    appfontstest.cpp
    apppackagestest.cpp
    appimagestest.cpp
    archivestest.cpp
    arktest.cpp
    atuintest.cpp
    batchoutcometest.cpp
    batchrenametest.cpp
    batchrenamepresetstest.cpp
    checksumstest.cpp
    cloudactivitytest.cpp
    cloudsynctest.cpp
    cloudsyncrunnertest.cpp
    commandpalettetest.cpp
    contextmenulayouttest.cpp
    customcommandstest.cpp
    dbusasynctest.cpp
    diskimagestest.cpp
    downloadcapturetest.cpp
    downloaddetailstest.cpp
    downloadfolderstest.cpp
    downloadlinkstest.cpp
    downloadmanagertest.cpp
    favoritesmodeltest.cpp
    filesplittertest.cpp
    filenamedisplaytest.cpp
    filetypeplacestest.cpp
    filtersummarytest.cpp
    foldermetadatatest.cpp
    foldersizestest.cpp
    foldercolorstest.cpp
    foldergatestest.cpp
    foldercolorrulestest.cpp
    foldercomparisontest.cpp
    foldersynctest.cpp
    foldersyncprofilestest.cpp
    formatversiontest.cpp
    flatviewtest.cpp
    hiddenfolderstest.cpp
    ignorelisttest.cpp
    indexedsearchtest.cpp
    indexstatustest.cpp
    installedapplicationstest.cpp
    kdeconnectsharetest.cpp
    lansharetest.cpp
    layoutregionstest.cpp
    listfiltertest.cpp
    listingstatetest.cpp
    mailhandofftest.cpp
    mailmessagetest.cpp
    mediabackendtest.cpp
    mediacolumnstest.cpp
    onlineaccountstest.cpp
    keybindingstest.cpp
    keyboardhintstest.cpp
    keymapfiletest.cpp
    kwinscripttest.cpp
    motiontest.cpp
    mounttabletest.cpp
    libraryscantest.cpp
    libraryarchivetest.cpp
    linkednavigationtest.cpp
    localizeddatestest.cpp
    livesearchtest.cpp
    namefiltertest.cpp
    densitytest.cpp
    draftstoretest.cpp
    documentformatstest.cpp
    documentviewerstest.cpp
    duplicatefindertest.cpp
    editorproviderstest.cpp
    edittoolstest.cpp
    executablestest.cpp
    extractionspacetest.cpp
    filemanagerrequesttest.cpp
    filepublishtest.cpp
    imagecomparisontest.cpp
    imageeditingtest.cpp
    imageconversiontest.cpp
    imagedetailstest.cpp
    markdownexporttest.cpp
    metadataeditortest.cpp
    metadataimporttest.cpp
    minimapbandstest.cpp
    navigationhistorytest.cpp
    navigationshortcutstest.cpp
    nextcloudaccounttest.cpp
    nextcloudassetstest.cpp
    nextcloudclienttest.cpp
    nextclouddesktoptest.cpp
    nextcloudorganizetest.cpp
    nextcloudphotostest.cpp
    nextcloudsharestest.cpp
    notevaulttest.cpp
    officeappstest.cpp
    operationjobtest.cpp
    panelextenttest.cpp
    passwordstoretest.cpp
    previewcontenttest.cpp
    rclonetest.cpp
    remotemountstest.cpp
    remoteprofilestest.cpp
    removalselectiontest.cpp
    rsyncsynctest.cpp
    runnermatchestest.cpp
    servicemenustest.cpp
    sharedsearchtest.cpp
    shortcuthintstest.cpp
    shortcutstoragetest.cpp
    shortcuttooltiptest.cpp
    sessiontest.cpp
    savedpathfilterstest.cpp
    savedsearchestest.cpp
    searchcollectiontest.cpp
    searchhistorytest.cpp
    searchlocationstest.cpp
    searchquerytest.cpp
    searchrankingtest.cpp
    selectionquerytest.cpp
    settingspersistencetest.cpp
    settingssearchtest.cpp
    settingshelptest.cpp
    settingspagestest.cpp
    settingsimpacttest.cpp
    settingsscopetest.cpp
    settingsvalidationtest.cpp
    tabcolorstest.cpp
    startuptest.cpp
    startupprofiletest.cpp
    statusreadertest.cpp
    stylesheetstest.cpp
    symlinkstest.cpp
    systemsettingsmoduletest.cpp
    symboliciconstest.cpp
    tabmodeltest.cpp
    taglibrarytest.cpp
    temporaryartifactstest.cpp
    terminalproviderstest.cpp
    textmatchtest.cpp
    thumbnailcachetest.cpp
    themeprofilestest.cpp
    toolbaritemstest.cpp
    toolbarreferencetest.cpp
    treemaptest.cpp
    operationhistorytest.cpp
    transferqueuetest.cpp
    traypolicytest.cpp
    vaultsettingstest.cpp
    viewsettingstest.cpp
    wikilinkstest.cpp
    windowfittest.cpp
    workspaceappearancetest.cpp
    workspacecatalogtest.cpp
    workspacerestoretest.cpp
    workspacestartuptest.cpp
    vimnavigationtest.cpp
    yazimodetest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test KF6::ConfigCore
    NAME_PREFIX "opusfm-"
)
# The test reads the ui.rc files it strips.
target_link_libraries(shortcutstoragetest Qt6::Xml)
if(AccountsQt6_FOUND)
    target_compile_definitions(onlineaccountstest PRIVATE OPUSFM_HAVE_ACCOUNTS)
    target_include_directories(onlineaccountstest SYSTEM PRIVATE ${ACCOUNTSQT_INCLUDE_DIRS})
    target_link_libraries(onlineaccountstest ${ACCOUNTSQT_LIBRARIES} Qt6::Xml)
endif()

ecm_add_test(mcpservertest.cpp
    LINK_LIBRARIES opusfm_mcp Qt6::Test
    NAME_PREFIX "opusfm-"
)

ecm_add_test(mcpsettingstest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test KF6::ConfigCore
    NAME_PREFIX "opusfm-"
)
add_dependencies(mcpsettingstest opus-file-manager-mcp)
target_compile_definitions(mcpsettingstest PRIVATE OPUSFM_MCP_EXECUTABLE="$<TARGET_FILE:opus-file-manager-mcp>")

ecm_add_test(vimnavigationuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(actionconsistencytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(downloadswindowtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(passwordswindowtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
target_compile_definitions(passwordswindowtest PRIVATE OPUSFM_FAKE_PASS="${CMAKE_CURRENT_SOURCE_DIR}/data/fake-pass.sh")
target_compile_definitions(passwordstoretest PRIVATE OPUSFM_FAKE_PASS="${CMAKE_CURRENT_SOURCE_DIR}/data/fake-pass.sh")

add_dependencies(downloadcapturetest opus-fm-browser-host)
target_compile_definitions(downloadcapturetest PRIVATE
    OPUSFM_EXTENSION_DIR="${PROJECT_SOURCE_DIR}/src/browserextension"
    OPUSFM_BROWSER_HOST="$<TARGET_FILE:opus-fm-browser-host>"
)

ecm_add_test(downloadcaptureuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(applicationsuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
add_dependencies(applicationsuitest kio_opus_applications)

ecm_add_test(interactionregressiontest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(helpviewertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
target_compile_definitions(helpviewertest PRIVATE OPUSFM_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

ecm_add_test(helptopicstest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
target_compile_definitions(helptopicstest PRIVATE OPUSFM_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

ecm_add_test(workflowaccessibilitytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

# Opt-in workload measurements (#807); skipped unless OPUSFM_WORKLOADS=1.
ecm_add_test(workloadbenchmark.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(shortcuthintsuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(yazimodeuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingspersistenceuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsdismissaltest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(thumbnailcachewidgettest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsvalidationuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsdefaultstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsrepresentativepagestest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingseffecttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsrestoretest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsaccessibilitytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingssearchuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingslistfiltertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsscopeuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsconsistencytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingsfavoritestest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(foldergateuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(hiddenfoldersuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(removalselectionuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(sorthiddenlastuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(newfolderdroptest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
ecm_add_test(moveintonewfolderuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(undoredotest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(altpropertiesuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(tabwindowuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-removalselectionui-dbus COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:removalselectionuitest>)
    set_tests_properties(opusfm-removalselectionui-dbus PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

ecm_add_test(fileencryptiontest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)

ecm_add_test(fileencryptiondialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(plasmavaultstest.cpp
    LINK_LIBRARIES opusfm_core Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
)
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-plasmavaults-dbus COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:plasmavaultstest> talksToPlasmaVault)
endif()

ecm_add_test(plasmavaultmenutest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(galleryeditingtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(gallerycomparisonuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(documentviewersuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(workspacedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(workspacelocationstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(batchrenamedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(customcommanddialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(tagginguitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(metadataeditdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(foldersyncdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(cloudactivitydialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(cloudsyncdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(operationsdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(transferqueuedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(editorpaneltest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(adminmodeuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(administratorretrytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(duplicatelistingtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(previeweditingtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(listingexporttest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

# The keyboard map writes PDF references, which need a GUI application.
ecm_add_test(keyboardmaptest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(contentcharttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(duplicatefinderdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(searchwidgettest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(doubleshifttest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(filesplitdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(symlinkdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(terminalpaneltest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(terminallaunchertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-terminallauncher-dbus COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:terminallaunchertest> opensYakuakeSessionsOnTheBus)
    set_tests_properties(opusfm-terminallauncher-dbus PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

ecm_add_test(fontpreviewtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(mailpreviewtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(mediaviewtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

if(OPUSFM_HAVE_MPV)
    ecm_add_test(mpvplayertest.cpp
        LINK_LIBRARIES opusfm_core Qt6::Test
        NAME_PREFIX "opusfm-"
    )

    # A stand-in libmpv with the same soname as the real one but none of its
    # functions, found first through LD_LIBRARY_PATH.
    string(REGEX MATCH "^[0-9]+" opusfm_mpv_major "${MPV_VERSION}")
    add_library(opusfm_fakempv SHARED fakempv.cpp)
    set_target_properties(opusfm_fakempv PROPERTIES
        OUTPUT_NAME mpv
        SOVERSION ${opusfm_mpv_major}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fakempv
    )
    ecm_add_test(mpvloadfailuretest.cpp
        LINK_LIBRARIES opusfm_app Qt6::Test
        NAME_PREFIX "opusfm-"
        GUI
    )
    add_dependencies(mpvloadfailuretest opusfm_fakempv)
    target_compile_definitions(mpvloadfailuretest PRIVATE OPUSFM_FAKE_MPV_DIR="${CMAKE_CURRENT_BINARY_DIR}/fakempv")
    set_property(TEST opusfm-mpvloadfailuretest APPEND PROPERTY ENVIRONMENT_MODIFICATION
        LD_LIBRARY_PATH=path_list_prepend:${CMAKE_CURRENT_BINARY_DIR}/fakempv
    )
endif()

ecm_add_test(remotepreviewtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test Qt6::Network
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(mainwindowtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(toolbaritemseditortest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(motioneffectstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(activitylocktest.cpp
    LINK_LIBRARIES opusfm_app Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(activitycontrollertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(applicationpackagedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(indexstatusdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(kdeconnectsharedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(sendbyemaildialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(integrationsettingstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
if(AccountsQt6_FOUND)
    target_compile_definitions(integrationsettingstest PRIVATE OPUSFM_HAVE_ACCOUNTS)
    target_include_directories(integrationsettingstest SYSTEM PRIVATE ${ACCOUNTSQT_INCLUDE_DIRS})
    target_link_libraries(integrationsettingstest ${ACCOUNTSQT_LIBRARIES})
endif()

ecm_add_test(lansharedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(onlineaccountsmenutest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(mountmanagerdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(remotemountdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextcloudaccountsdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextcloudpreviewtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextcloudorganizedialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextcloudphotosdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextcloudsharesdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(nextclouddesktopmenutest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(remoteprofilesdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(kwinintegrationtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(kwinscriptjstest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test Qt6::Qml
    NAME_PREFIX "opusfm-"
)
target_compile_definitions(kwinscriptjstest PRIVATE
    OPUSFM_KWIN_SCRIPT="${PROJECT_SOURCE_DIR}/src/kwin/opusfilemanager/contents/code/main.js"
    OPUSFM_KWIN_METADATA="${PROJECT_SOURCE_DIR}/src/kwin/opusfilemanager/metadata.json"
)

ecm_add_test(opusrunnertest.cpp
    LINK_LIBRARIES opusfm_runner Qt6::Test
    NAME_PREFIX "opusfm-"
)

ecm_add_test(desktoptraytest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
# The test sends window-manager close requests through QWindowSystemInterface.
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS GuiPrivate)
target_link_libraries(desktoptraytest Qt6::GuiPrivate Qt6::DBus)
# The tray host tests need a bus without the desktop's own tray host.
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-desktoptray-dbus
             COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:desktoptraytest> startupDoesNotBlockOnTheTrayHost windowShownWhileWaitingStaysShown)
    set_tests_properties(opusfm-desktoptray-dbus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

ecm_add_test(filemanagerservicetest.cpp
    LINK_LIBRARIES opusfm_app Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-filemanagerservice-dbus COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:filemanagerservicetest> exportsTheInterfaceOnTheBus claimsTheNameOnAPrivateBus)
    set_tests_properties(opusfm-filemanagerservice-dbus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;OPUSFM_PRIVATE_SESSION_BUS=1")
endif()

ecm_add_test(filechoosertest.cpp
    LINK_LIBRARIES opusfm_core Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
)
ecm_add_test(defaultfilemanagertest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
ecm_add_test(portalsetuptest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
ecm_add_test(chooserdialogtest.cpp
    LINK_LIBRARIES opusfm_portal Qt6::DBus Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
if(DBUS_RUN_SESSION_EXECUTABLE)
    add_test(NAME opusfm-chooserdialog-dbus COMMAND ${DBUS_RUN_SESSION_EXECUTABLE} $<TARGET_FILE:chooserdialogtest> answersRequestsOnTheBus remembersTheLastFolderOnTheBus)
    set_tests_properties(opusfm-chooserdialog-dbus PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

ecm_add_test(settingsbackuptest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)

ecm_add_test(
    settingsdialogtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(combinedpaneltest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
ecm_add_test(colorschemestest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(appearancestyletest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(filtertest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(filenamedisplayuitest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(tabstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(archivebrowsingtest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test KF6::Archive
    NAME_PREFIX "opusfm-"
    GUI
)
add_dependencies(archivebrowsingtest kio_opus_compressed)

ecm_add_test(compressedfiletest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test KF6::Archive KF6::KIOCore LibArchive::LibArchive
    NAME_PREFIX "opusfm-"
)
add_dependencies(compressedfiletest kio_opus_compressed)

ecm_add_test(archivewritertest.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test KF6::Archive
    NAME_PREFIX "opusfm-"
)

ecm_add_test(flattest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(symbolicappiconstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(adaptivelayouttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(settingslayouttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
# The same checks at fractional and integer high-DPI scale factors.
foreach(scale IN ITEMS 1.5 2)
    add_test(NAME opusfm-settingslayout-scale${scale} COMMAND settingslayouttest)
    set_tests_properties(opusfm-settingslayout-scale${scale} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=${scale}")
endforeach()

ecm_add_test(fiveregionlayouttest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)

ecm_add_test(uiconventionstest.cpp
    LINK_LIBRARIES opusfm_app Qt6::Test
    NAME_PREFIX "opusfm-"
    GUI
)
target_compile_definitions(uiconventionstest PRIVATE OPUSFM_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

# Benchmarks of per-item core code. Under ctest they check their results and
# take about 2 s, without time limits; run the binary directly to compare
# timings. See docs/development/core-benchmarks.md.
ecm_add_test(corebenchmark.cpp
    LINK_LIBRARIES opusfm_core Qt6::Test
    NAME_PREFIX "opusfm-"
)
if(OPUSFM_RUST_PROTOTYPE)
    target_link_libraries(corebenchmark opus_searchquery)
    target_compile_definitions(corebenchmark PRIVATE OPUSFM_RUST_PROTOTYPE)
endif()

if(OPUSFM_RUST_PROTOTYPE)
    ecm_add_test(rustsearchquerytest.cpp
        LINK_LIBRARIES opusfm_core opus_searchquery Qt6::Test Qt6::Concurrent
        NAME_PREFIX "opusfm-"
    )
    add_test(NAME opusfm-rust-searchquery-cargo
        COMMAND ${CMAKE_COMMAND} -E env CARGO_TARGET_DIR=${CMAKE_CURRENT_BINARY_DIR}/cargo-test
            ${Rust_CARGO_CACHED} test --offline --manifest-path ${PROJECT_SOURCE_DIR}/rust/searchquery/Cargo.toml
    )
endif()

# Reproducible performance checks without time limits: the benchmark
# scripts' own tests, and one profiled start through every Preferences page,
# which fails if a step is missing, out of order or times out. See
# docs/development/performance.md#checks.
find_package(Python3 COMPONENTS Interpreter QUIET)
find_program(OPUSFM_DBUS_RUN_SESSION dbus-run-session)
if(Python3_Interpreter_FOUND)
    add_test(NAME opusfm-benchmark-tools COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/benchmark/test_benchmarks.py)
    set_tests_properties(opusfm-benchmark-tools PROPERTIES ENVIRONMENT PYTHONDONTWRITEBYTECODE=1)
    # The edge-case map in docs/EDGE.md and the tests of its check.
    add_test(NAME opusfm-edge-traceability COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/testing/edgetraceability.py)
    add_test(NAME opusfm-edge-traceability-tool COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/testing/test_edgetraceability.py)
    set_tests_properties(opusfm-edge-traceability opusfm-edge-traceability-tool PROPERTIES ENVIRONMENT PYTHONDONTWRITEBYTECODE=1)
    if(OPUSFM_DBUS_RUN_SESSION)
        add_test(NAME opusfm-startup-check
            COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/benchmark/startup.py
                --binary $<TARGET_FILE:opus-file-manager> --runs 1 --modes warm --pages --files 20
                --check --output - --label ctest
        )
        set_tests_properties(opusfm-startup-check PROPERTIES ENVIRONMENT PYTHONDONTWRITEBYTECODE=1 TIMEOUT 600)
    endif()
endif()

# Qt's test mode keeps configuration and data in $HOME/.qttest, where every test
# binary would share KDE-wide files such as kiorc, kservicemenurc, autostart
# entries and user-places.xbel. Give each test its own home, recreated at the
# start of every run, so tests that CTest runs in parallel cannot change each
# other's settings and no state carries over from earlier runs (#798). The homes
# live in the system temporary folder so that file operations between them and
# the tests' temporary folders stay on one fast local file system. Running a
# test binary directly still uses the real $HOME/.qttest. Cargo and rustup find
# their toolchains through $HOME, so the Rust test keeps it.
get_property(opusfm_tests DIRECTORY PROPERTY TESTS)
list(REMOVE_ITEM opusfm_tests opusfm-rust-searchquery-cargo)
if(DEFINED ENV{TMPDIR} AND IS_DIRECTORY "$ENV{TMPDIR}")
    set(opusfm_temp_root "$ENV{TMPDIR}")
else()
    set(opusfm_temp_root /tmp)
endif()
string(SHA1 opusfm_build_hash "${CMAKE_CURRENT_BINARY_DIR}")
string(SUBSTRING "${opusfm_build_hash}" 0 8 opusfm_build_hash)
set(opusfm_test_homes "${opusfm_temp_root}/opusfm-${opusfm_build_hash}")
list(TRANSFORM opusfm_tests REPLACE "^opusfm-" "" OUTPUT_VARIABLE opusfm_test_folders)
list(JOIN opusfm_test_folders "\n" opusfm_test_names)
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/test-homes.txt CONTENT "${opusfm_test_names}\n")
add_test(NAME opusfm-test-homes
    COMMAND ${CMAKE_COMMAND} -DROOT=${opusfm_test_homes} -DNAMES_FILE=${CMAKE_CURRENT_BINARY_DIR}/test-homes.txt
            -P ${CMAKE_CURRENT_SOURCE_DIR}/testhomes.cmake
)
add_test(NAME opusfm-test-homes-cleanup COMMAND ${CMAKE_COMMAND} -E rm -rf ${opusfm_test_homes})
set_tests_properties(opusfm-test-homes PROPERTIES FIXTURES_SETUP opusfm-test-homes)
set_tests_properties(opusfm-test-homes-cleanup PROPERTIES FIXTURES_CLEANUP opusfm-test-homes)
foreach(test IN LISTS opusfm_tests)
    string(REGEX REPLACE "^opusfm-" "" folder "${test}")
    set(home ${opusfm_test_homes}/${folder})
    set_property(TEST ${test} APPEND PROPERTY FIXTURES_REQUIRED opusfm-test-homes)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT_MODIFICATION
        HOME=set:${home}
        XDG_CONFIG_HOME=set:${home}/.config
        XDG_DATA_HOME=set:${home}/.local/share
        XDG_CACHE_HOME=set:${home}/.cache
        XDG_STATE_HOME=set:${home}/.local/state
    )
endforeach()
