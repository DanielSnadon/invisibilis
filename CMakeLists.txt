cmake_minimum_required(VERSION 3.21)
project(invisibilis VERSION 0.1.0 LANGUAGES CXX)

find_package(Qt6 6.7 REQUIRED COMPONENTS DBus Quick QuickControls2 WebEngineQuick Widgets)
find_package(KF6GlobalAccel REQUIRED)
find_package(LayerShellQt REQUIRED)

qt_standard_project_setup(REQUIRES 6.7)
add_executable(invisibilis src/main.cpp)
target_compile_features(invisibilis PRIVATE cxx_std_17)
target_link_libraries(invisibilis PRIVATE
    Qt6::DBus Qt6::Quick Qt6::QuickControls2 Qt6::WebEngineQuick Qt6::Widgets
    KF6::GlobalAccel LayerShellQt::Interface
)
qt_add_resources(invisibilis "interface"
    PREFIX "/"
    FILES qml/Browser.qml qml/Edge.qml qml/Caption.qml qml/Glyph.qml assets/invisibilis.png
)

include(GNUInstallDirs)
install(TARGETS invisibilis RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES assets/invisibilis.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/invisibilis.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/32x32/apps)
