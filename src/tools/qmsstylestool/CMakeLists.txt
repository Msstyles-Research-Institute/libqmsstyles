project(qmsstylestool VERSION 2.0.0 LANGUAGES CXX)

include_directories(${CMAKE_SOURCE_DIR}/src)

qt_add_executable(qmsstylestool main.cpp)
qt_add_qml_module(qmsstylestool
    URI userinterface
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        Main.qml
    SOURCES
        qmsstylesbackend.cpp
        styletreemodel.cpp styletreeitem.cpp
        propertiesmodel.cpp
        imagefileitem.cpp
    RESOURCES
        res.qrc
)

target_link_libraries(qmsstylestool
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets

        Qmsstyles
)

install(TARGETS qmsstylestool
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

configure_file(qmsstylestool.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/qmsstylestool.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/qmsstylestool.desktop DESTINATION ${CMAKE_INSTALL_PREFIX}/share/applications/)

