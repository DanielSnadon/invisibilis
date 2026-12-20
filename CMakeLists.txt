cmake_minimum_required(VERSION 3.21)
project(invisibilis VERSION 0.2.0 LANGUAGES CXX)

find_package(Qt6 6.7 REQUIRED COMPONENTS Quick QuickControls2 WebEngineQuick Widgets)
if(NOT WIN32)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    find_package(KF6GlobalAccel REQUIRED)
    find_package(LayerShellQt REQUIRED)
endif()

qt_standard_project_setup(REQUIRES 6.7)
if(WIN32)
    qt_add_executable(invisibilis WIN32 src/main.cpp)
else()
    add_executable(invisibilis src/main.cpp)
endif()
target_compile_features(invisibilis PRIVATE cxx_std_17)
target_compile_definitions(invisibilis PRIVATE INVISIBILIS_VERSION="${PROJECT_VERSION}")
target_link_libraries(invisibilis PRIVATE
    Qt6::Quick Qt6::QuickControls2 Qt6::WebEngineQuick Qt6::Widgets
)
if(WIN32)
    find_package(Qt6 REQUIRED COMPONENTS Network)
    target_sources(invisibilis PRIVATE src/WindowsShortcut.h)
    target_compile_options(invisibilis PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(invisibilis PRIVATE Qt6::Network user32)
else()
    target_link_libraries(invisibilis PRIVATE Qt6::DBus KF6::GlobalAccel LayerShellQt::Interface)
endif()
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.9)
    set(browser_profile qml/BrowserProfilePrototype.qml)
else()
    set(browser_profile qml/BrowserProfileLegacy.qml)
endif()
set_source_files_properties(${browser_profile} PROPERTIES QT_RESOURCE_ALIAS qml/BrowserProfile.qml)

qt_add_resources(invisibilis "interface"
    PREFIX "/"
    FILES qml/Browser.qml qml/FrameEditor.qml qml/Edge.qml qml/Caption.qml qml/Glyph.qml
          ${browser_profile} assets/invisibilis.png
)

if(WIN32)
    install(TARGETS invisibilis RUNTIME DESTINATION .)
else()
    include(GNUInstallDirs)
    install(TARGETS invisibilis RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES assets/invisibilis.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/invisibilis.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/32x32/apps)

    set(CPACK_PACKAGE_NAME invisibilis)
    set(CPACK_PACKAGE_CONTACT "DanielSnadon")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Navigator discretus")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtwayland, qt6-qtdeclarative, qt6-qtwebengine")
    include(CPack)
endif()
