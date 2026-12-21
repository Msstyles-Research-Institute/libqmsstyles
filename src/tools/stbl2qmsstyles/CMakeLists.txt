project(stbl2qmsstyles VERSION 1.0.0 LANGUAGES CXX)

include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

configure_file(
	${CMAKE_CURRENT_SOURCE_DIR}/version.h.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/version.h
    @ONLY
)

add_executable(stbl2qmsstyles main.cpp)
target_link_libraries(stbl2qmsstyles PRIVATE Qt${QT_VERSION_MAJOR}::Core wres)
install(TARGETS stbl2qmsstyles DESTINATION ${CMAKE_INSTALL_BINDIR}/)
