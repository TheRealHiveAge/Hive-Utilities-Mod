file(GLOB_RECURSE HIVE_UTILITIES_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

add_library(hive_utilities SHARED ${HIVE_UTILITIES_SOURCES})
target_include_directories(hive_utilities PUBLIC "${PROJECT_SOURCE_DIR}/include")
add_dependencies(hive_utilities hive_api_PACKAGE)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/resources")
configure_file(
    "${PROJECT_SOURCE_DIR}/src/assets/uti.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/logo.png"
    COPYONLY
)
configure_file(
    "${PROJECT_SOURCE_DIR}/src/assets/tin.wav"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/tin.wav"
    COPYONLY
)
setup_geode_mod(hive_utilities)