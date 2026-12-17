cmake_minimum_required(VERSION 3.28)
project(obs-plugin-utils VERSION 1.0.0 DESCRIPTION "OBS Utils" LANGUAGES CXX)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/VERSION" CONTENT "${PROJECT_VERSION}\n")

find_package(libobs 32.2.1 EXACT CONFIG REQUIRED)
find_package(obs-frontend-api 32.2.1 EXACT CONFIG REQUIRED)
if(UNIX AND NOT APPLE)
    find_package(Qt6 6.4.2 EXACT REQUIRED COMPONENTS Widgets)
else()
    find_package(Qt6 6.11.1 EXACT REQUIRED COMPONENTS Widgets)
endif()

add_library(obs-plugin-utils MODULE
    src/module.cpp src/hotkeys.cpp src/groups.cpp src/history.cpp src/separators.cpp)
target_compile_features(obs-plugin-utils PRIVATE cxx_std_20)
target_link_libraries(obs-plugin-utils PRIVATE OBS::libobs OBS::obs-frontend-api Qt6::Widgets)
set_target_properties(obs-plugin-utils PROPERTIES PREFIX "")

set(locale_files data/locale/en-US.ini data/locale/fr-FR.ini)
if(APPLE)
    if(NOT OBS_UTILS_BUNDLE_ID)
        message(FATAL_ERROR "Set OBS_UTILS_BUNDLE_ID to an identifier assigned by the owner.")
    endif()
    set_target_properties(obs-plugin-utils PROPERTIES
        BUNDLE TRUE BUNDLE_EXTENSION plugin MACOSX_BUNDLE_GUI_IDENTIFIER "${OBS_UTILS_BUNDLE_ID}"
        MACOSX_BUNDLE_BUNDLE_NAME "${PROJECT_DESCRIPTION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_MARKETING_VERSION "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${OBS_UTILS_BUNDLE_ID}")
    target_sources(obs-plugin-utils PRIVATE ${locale_files})
    set_source_files_properties(${locale_files} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/locale)
    set_target_properties(obs-plugin-utils PROPERTIES
        INSTALL_RPATH "@executable_path/../Frameworks")
    install(TARGETS obs-plugin-utils LIBRARY DESTINATION . BUNDLE DESTINATION .)
elseif(WIN32)
    enable_language(RC)
    configure_file(cmake/version.rc.in version.rc @ONLY)
    target_sources(obs-plugin-utils PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
    install(TARGETS obs-plugin-utils RUNTIME DESTINATION "obs-plugin-utils"
                                     LIBRARY DESTINATION "obs-plugin-utils")
else()
    install(TARGETS obs-plugin-utils LIBRARY DESTINATION "obs-plugin-utils")
endif()
if(NOT APPLE)
    install(FILES ${locale_files} DESTINATION "obs-plugin-utils/data/locale")
endif()
install(FILES LICENSE README.md CHANGELOG.md "${CMAKE_CURRENT_BINARY_DIR}/VERSION" DESTINATION .)
install(DIRECTORY docs DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_executable(separator-test tests/separator.cpp)
    target_compile_features(separator-test PRIVATE cxx_std_20)
    target_link_libraries(separator-test PRIVATE Qt6::Core)
    add_test(NAME separators COMMAND separator-test)
    add_executable(selection-test tests/selection.cpp)
    target_compile_features(selection-test PRIVATE cxx_std_20)
    add_test(NAME selection-order COMMAND selection-test)
endif()
