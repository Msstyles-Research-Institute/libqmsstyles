set(qmsstyles_SRCS
    styleloader.cpp
    style.cpp
    class.cpp
    part.cpp
    state.cpp
    property.cpp
    definitions.cpp

    # because of Q_NAMESPACE
    symbols.h

    transitiondurations.cpp
)

# library
add_library(Qmsstyles SHARED ${qmsstyles_SRCS})
set_target_properties(Qmsstyles PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)
target_compile_definitions(Qmsstyles PRIVATE QMSSTYLES_LIBRARY)
target_link_libraries(Qmsstyles
    PRIVATE
        Qt${QT_MAJOR_VERSION}::Core
        Qt${QT_MAJOR_VERSION}::Widgets
        Qt${QT_MAJOR_VERSION}::Quick
        wres
)

if(BUILD_TOOLS)
    add_subdirectory(tools)
endif()

# installation
install(
    FILES
        qmsstyles_global.h
        styleloader.h
        style.h
        class.h
        part.h
        state.h
        property.h
        symbols.h
        transitiondurations.h
    DESTINATION
        ${CMAKE_INSTALL_INCLUDEDIR}/qmsstyles
)

# cmake package config
install(
    TARGETS
        Qmsstyles
    EXPORT
        Qmsstyles-targets
    LIBRARY DESTINATION
        ${CMAKE_INSTALL_LIBDIR}
)

install(
    EXPORT
        Qmsstyles-targets
    DESTINATION
        ${CMAKE_INSTALL_LIBDIR}/cmake/Qmsstyles
)
configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/QmsstylesConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/QmsstylesConfig.cmake"

    INSTALL_DESTINATION
        ${CMAKE_INSTALL_LIBDIR}/cmake/Qmsstyles
)
install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/QmsstylesConfig.cmake"
    DESTINATION
        ${CMAKE_INSTALL_LIBDIR}/cmake/Qmsstyles
)
