cmake_minimum_required(VERSION 3.25)

project(opus-file-manager VERSION 1.1.0 LANGUAGES CXX)

set(QT_MIN_VERSION 6.8)
set(KF_MIN_VERSION 6.20)

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(KDEClangFormat)
include(ECMAddTests)
include(ECMSetupVersion)
include(FeatureSummary)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

ecm_setup_version(${PROJECT_VERSION} VARIABLE_PREFIX OPUSFM VERSION_HEADER ${CMAKE_CURRENT_BINARY_DIR}/src/opusfm_version.h)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Concurrent Core Gui Widgets DBus Test Multimedia MultimediaWidgets Network Qml Xml)
find_package(LibArchive REQUIRED)
find_package(ZLIB REQUIRED)
find_package(KF6Baloo ${KF_MIN_VERSION} QUIET)
find_package(KF6Prison ${KF_MIN_VERSION} QUIET)
set_package_properties(KF6Prison PROPERTIES TYPE OPTIONAL PURPOSE "QR codes for links to files shared on the local network")
find_package(AccountsQt6 QUIET)
set_package_properties(AccountsQt6 PROPERTIES TYPE OPTIONAL PURPOSE "Browsing the files of accounts configured in KDE Online Accounts")
find_package(PlasmaActivities 6.0 REQUIRED)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(MPV QUIET IMPORTED_TARGET mpv)
endif()
find_package(Qt6 ${QT_MIN_VERSION} QUIET COMPONENTS OpenGL OpenGLWidgets)
if(MPV_FOUND AND Qt6OpenGLWidgets_FOUND)
    set(OPUSFM_HAVE_MPV ON)
else()
    set(OPUSFM_HAVE_MPV OFF)
endif()
add_feature_info(MpvPlayback OPUSFM_HAVE_MPV "Embedded audio and video playback through libmpv in the preview panel and gallery; needs libmpv and Qt OpenGL Widgets")

include(KDEGitCommitHooks)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS
    Archive
    Bookmarks
    ColorScheme
    Config
    ConfigWidgets
    CoreAddons
    Crash
    DBusAddons
    FileMetaData
    GlobalAccel
    GuiAddons
    I18n
    IconThemes
    ItemViews
    JobWidgets
    KIO
    NewStuff
    Notifications
    Package
    Parts
    Solid
    StatusNotifierItem
    SyntaxHighlighting
    TextEditor
    WidgetsAddons
    WindowSystem
    XmlGui
)

# Faster development builds; see docs/development/build-performance.md.
option(OPUSFM_SPLIT_DEBUG_INFO "Write debug information to .dwo files beside the objects, so linking reads less (GCC and Clang)" OFF)
add_feature_info(SplitDebugInfo OPUSFM_SPLIT_DEBUG_INFO "Debug information in .dwo files in the build tree, for faster linking; not for installed builds")
if(OPUSFM_SPLIT_DEBUG_INFO)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-gsplit-dwarf)
    else()
        message(WARNING "OPUSFM_SPLIT_DEBUG_INFO needs GCC or Clang and is ignored for ${CMAKE_CXX_COMPILER_ID}")
    endif()
endif()
option(OPUSFM_THIN_ARCHIVES "Make the internal static libraries thin archives, which refer to their objects instead of copying them" OFF)
add_feature_info(ThinArchives OPUSFM_THIN_ARCHIVES "Internal static libraries as thin archives, which are faster to update")
if(OPUSFM_THIN_ARCHIVES)
    set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> qc --thin <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_CXX_ARCHIVE_APPEND "<CMAKE_AR> q --thin <TARGET> <LINK_FLAGS> <OBJECTS>")
endif()

# Line coverage for finding untested code; see docs/testing/coverage.md.
option(OPUSFM_COVERAGE "Instrument the build for line coverage with gcov (GCC and Clang)" OFF)
add_feature_info(Coverage OPUSFM_COVERAGE "Line coverage with gcov, reported by tools/testing/coverage.sh; for test builds only")
if(OPUSFM_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(--coverage)
        add_link_options(--coverage)
    else()
        message(WARNING "OPUSFM_COVERAGE needs GCC or Clang and is ignored for ${CMAKE_CXX_COMPILER_ID}")
    endif()
endif()

# Focused sanitizer runs; see docs/testing/sanitizers.md.
option(OPUSFM_ASAN_UBSAN "Instrument test and application targets with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(OPUSFM_THREAD_SANITIZER "Instrument test and application targets with ThreadSanitizer" OFF)
if(OPUSFM_ASAN_UBSAN AND OPUSFM_THREAD_SANITIZER)
    message(FATAL_ERROR "OPUSFM_ASAN_UBSAN and OPUSFM_THREAD_SANITIZER are separate and cannot be enabled together")
endif()
if(OPUSFM_ASAN_UBSAN)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "OPUSFM_ASAN_UBSAN needs GCC or Clang")
    endif()
endif()
if(OPUSFM_THREAD_SANITIZER)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
        add_link_options(-fsanitize=thread)
    else()
        message(FATAL_ERROR "OPUSFM_THREAD_SANITIZER needs GCC or Clang")
    endif()
endif()

add_subdirectory(src)

option(OPUSFM_RUST_PROTOTYPE "Build and test the Rust prototype of the advanced search query parser" OFF)
add_feature_info(RustPrototype OPUSFM_RUST_PROTOTYPE "Rust prototype of the advanced search query parser, compared with the C++ parser in tests")
if(OPUSFM_RUST_PROTOTYPE)
    find_package(Corrosion 0.5 REQUIRED)
    add_subdirectory(rust/searchquery)
endif()

ki18n_install(po)

add_custom_target(extract-messages
    COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/scripts/extract-messages.sh ${CMAKE_CURRENT_BINARY_DIR}/opus-file-manager.pot
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

file(GLOB_RECURSE ALL_CLANG_FORMAT_SOURCE_FILES src/*.cpp src/*.h tests/*.cpp tests/*.h rust/*.h)
kde_clang_format(${ALL_CLANG_FORMAT_SOURCE_FILES})
kde_configure_git_pre_commit_hook(CHECKS CLANG_FORMAT)

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
