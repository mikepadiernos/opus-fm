kcoreaddons_add_plugin(kio_opus_compressed
    SOURCES
        compressedworker.cpp
        ../core/compressedfile.cpp
        ../core/compressedfile.h
    INSTALL_NAMESPACE "kf6/kio"
)
target_include_directories(kio_opus_compressed PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core)
target_link_libraries(kio_opus_compressed PRIVATE Qt6::Core KF6::I18n KF6::KIOCore LibArchive::LibArchive ZLIB::ZLIB)

# The Applications place (M35).
kcoreaddons_add_plugin(kio_opus_applications
    SOURCES
        applicationsworker.cpp
        ../core/installedapplications.cpp
        ../core/installedapplications.h
    INSTALL_NAMESPACE "kf6/kio"
)
target_include_directories(kio_opus_applications PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../core)
target_link_libraries(kio_opus_applications PRIVATE Qt6::Core KF6::ConfigCore KF6::CoreAddons KF6::I18n KF6::KIOCore)
