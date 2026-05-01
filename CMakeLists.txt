cmake_minimum_required(VERSION 3.16)
project(v_piano_cpp LANGUAGES CXX)

# Enforce a minimum C++ standard for all targets if desired
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(inc)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALSA REQUIRED alsa)
pkg_check_modules(FFTW3 REQUIRED fftw3)
pkg_check_modules(SNDFILE REQUIRED sndfile)
pkg_check_modules(MPG123 REQUIRED libmpg123)
pkg_check_modules(X11 REQUIRED x11)

add_executable(v_piano_app
    src/main.cpp
    src/audio_capture_alsa.cpp
    src/file_audio_capture.cpp
    src/fft_processor_fftw3.cpp
    src/note_detector.cpp
    src/ui_x11.cpp
    src/fft_filter.cpp
)

target_include_directories(v_piano_app PRIVATE
    ${ALSA_INCLUDE_DIRS}
    ${FFTW3_INCLUDE_DIRS}
    ${SNDFILE_INCLUDE_DIRS}
    ${MPG123_INCLUDE_DIRS}
    ${X11_INCLUDE_DIRS}
)

target_link_libraries(v_piano_app PRIVATE
    ${ALSA_LIBRARIES}
    ${FFTW3_LIBRARIES}
    ${SNDFILE_LIBRARIES}
    ${MPG123_LIBRARIES}
    ${X11_LIBRARIES}
)

add_executable(v_piano_test
    src/main_test.cpp
    src/file_audio_capture.cpp
    src/fft_processor_fftw3.cpp
    src/note_detector.cpp
)

target_include_directories(v_piano_test PRIVATE
    ${FFTW3_INCLUDE_DIRS}
    ${SNDFILE_INCLUDE_DIRS}
    ${MPG123_INCLUDE_DIRS}
)

target_link_libraries(v_piano_test PRIVATE
    ${FFTW3_LIBRARIES}
    ${SNDFILE_LIBRARIES}
    ${MPG123_LIBRARIES}
)

install(TARGETS v_piano_app v_piano_test DESTINATION bin)
