# Recreates an empty home folder for each test listed in NAMES_FILE below ROOT.
# Run by the opusfm-test-homes fixture; see the end of tests/CMakeLists.txt.
file(REMOVE_RECURSE "${ROOT}")
file(STRINGS "${NAMES_FILE}" names)
foreach(name IN LISTS names)
    file(MAKE_DIRECTORY "${ROOT}/${name}")
endforeach()
