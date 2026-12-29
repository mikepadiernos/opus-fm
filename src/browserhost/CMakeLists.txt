# The native messaging host of the browser extension (M39). Browsers start it
# and talk to it over stdin and stdout.
add_executable(opus-fm-browser-host main.cpp)
target_include_directories(opus-fm-browser-host PRIVATE ${PROJECT_BINARY_DIR}/src)
target_link_libraries(opus-fm-browser-host PRIVATE opusfm_core Qt6::DBus)

install(TARGETS opus-fm-browser-host ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# The extension itself, to load in Firefox or a Chromium-based browser.
install(DIRECTORY ${PROJECT_SOURCE_DIR}/src/browserextension/ DESTINATION ${KDE_INSTALL_DATADIR}/opus-file-manager/browser-extension)
