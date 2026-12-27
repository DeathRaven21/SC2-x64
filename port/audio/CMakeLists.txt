cmake_minimum_required(VERSION 3.20)
project(SC2Audio VERSION 1.0.0 LANGUAGES C CXX)
include(CTest)
include(GNUInstallDirs)
option(BUILD_SHARED_LIBS "Build a shared audio library" ON)
set(moho "${CMAKE_CURRENT_SOURCE_DIR}/../src/moho")
add_library(SC2Audio
    SC2Audio.cpp
    "${moho}/AudioBank.cpp"
    "${moho}/AudioProject.cpp"
    "${moho}/WaveVoice.cpp"
    "${moho}/EventMixer.cpp"
    "${moho}/EventMixerVoice.cpp"
    "${moho}/EventMixerProjects.cpp")
target_compile_features(SC2Audio PRIVATE cxx_std_17)
target_include_directories(SC2Audio PRIVATE ../include "${moho}"
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(SC2Audio PROPERTIES
    CXX_EXTENSIONS OFF CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES
    PUBLIC_HEADER SC2Audio.h POSITION_INDEPENDENT_CODE ON)
if(BUILD_SHARED_LIBS)
    target_compile_definitions(SC2Audio PUBLIC SC2_AUDIO_SHARED PRIVATE SC2_AUDIO_BUILD)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(SC2Audio PRIVATE -ffp-contract=off)
endif()
if(MINGW AND BUILD_SHARED_LIBS)
    target_link_options(SC2Audio PRIVATE -static -Wl,--no-insert-timestamp)
    set_target_properties(SC2Audio PROPERTIES PREFIX "")
endif()
install(TARGETS SC2Audio
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    PUBLIC_HEADER DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
if(BUILD_TESTING)
    find_package(Python3 3.9 COMPONENTS Interpreter REQUIRED)
    add_executable(sc2_audio_test test_audio.c)
    add_executable(sc2_audio_projects check_projects.c)
    foreach(tool IN ITEMS sc2_audio_test sc2_audio_projects)
        target_compile_features(${tool} PRIVATE c_std_99)
        target_link_libraries(${tool} PRIVATE SC2Audio)
        if(MINGW)
            target_link_options(${tool} PRIVATE -static -Wl,--no-insert-timestamp)
        elseif(UNIX)
            target_link_libraries(${tool} PRIVATE m)
        endif()
    endforeach()
    set(data_dir "${CMAKE_CURRENT_BINARY_DIR}/synthetic")
    add_test(NAME make_test_tone COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/test_tone.py" "${data_dir}")
    set_tests_properties(make_test_tone PROPERTIES FIXTURES_SETUP tone)
    add_test(NAME playback COMMAND sc2_audio_test "${data_dir}" "${data_dir}/fade")
    set_tests_properties(playback PROPERTIES FIXTURES_REQUIRED tone)
endif()
