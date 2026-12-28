cmake_minimum_required(VERSION 3.16)
project(hyperion_lean VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.4)

set(LEAN_SOURCES
    src/main.cpp
    src/nativewebview.cpp
)

if(APPLE)
    enable_language(OBJCXX)
    list(APPEND LEAN_SOURCES src/nativewebview_mac.mm)
elseif(UNIX)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WEBKIT REQUIRED IMPORTED_TARGET webkit2gtk-4.1 gtk+-3.0 x11)
    list(APPEND LEAN_SOURCES src/nativewebview_linux.cpp)
endif()

qt_add_executable(hyperion-lean ${LEAN_SOURCES})

target_include_directories(hyperion-lean PRIVATE src)
target_link_libraries(hyperion-lean PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
)

if(APPLE)
    target_link_libraries(hyperion-lean PRIVATE "-framework WebKit" "-framework Cocoa")
    set_target_properties(hyperion-lean PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "HyperionLean"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.hyperion.lean"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
        MACOSX_BUNDLE_COPYRIGHT "Hyperion Lean prototype"
        CMAKE_OSX_DEPLOYMENT_TARGET "13.0"
    )
elseif(UNIX)
    target_link_libraries(hyperion-lean PRIVATE PkgConfig::WEBKIT)
endif()

qt_add_resources(hyperion-lean "lean_qml"
    PREFIX "/"
    FILES qml/main.qml
)

install(TARGETS hyperion-lean
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)
