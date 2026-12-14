cmake_minimum_required(VERSION 3.16)

project(FaceDetection
    VERSION 1.0.0
    DESCRIPTION "Real-time face detection in a video stream using OpenCV DNN"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(OpenCV REQUIRED)

if(OpenCV_VERSION VERSION_LESS "4.5.4")
    message(FATAL_ERROR "OpenCV >= 4.5.4 is required (found ${OpenCV_VERSION})")
endif()
message(STATUS "Found OpenCV ${OpenCV_VERSION}")

add_executable(face_detection
    src/main.cpp
    src/AppConfig.cpp
    src/ConfidenceLogger.cpp
    src/FaceDetectorFactory.cpp
    src/FrameRenderer.cpp
    src/SsdFaceDetector.cpp
    src/YuNetFaceDetector.cpp
)

target_include_directories(face_detection PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(face_detection PRIVATE ${OpenCV_LIBS})

set(FACE_DETECTION_MODEL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/models")
target_compile_definitions(face_detection PRIVATE
    DEFAULT_MODEL_DIRECTORY="${FACE_DETECTION_MODEL_DIR}")

if(MSVC)
    target_compile_options(face_detection PRIVATE /W4 /utf-8)
else()
    target_compile_options(face_detection PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(FACE_DETECTION_DOWNLOAD_MODELS "Download face detection models during configuration" ON)

function(download_model_file url destination)
    if(EXISTS "${destination}")
        message(STATUS "Model already present: ${destination}")
        return()
    endif()
    message(STATUS "Downloading ${url}")
    file(DOWNLOAD "${url}" "${destination}" STATUS downloadStatus TLS_VERIFY ON)
    list(GET downloadStatus 0 downloadErrorCode)
    if(NOT downloadErrorCode EQUAL 0)
        list(GET downloadStatus 1 downloadErrorMessage)
        file(REMOVE "${destination}")
        message(WARNING "Could not download ${url}: ${downloadErrorMessage}\n"
                        "Run scripts/download_models.sh (or .ps1) manually.")
    endif()
endfunction()

if(FACE_DETECTION_DOWNLOAD_MODELS)
    download_model_file(
        "https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx"
        "${FACE_DETECTION_MODEL_DIR}/face_detection_yunet_2023mar.onnx")
    download_model_file(
        "https://raw.githubusercontent.com/opencv/opencv/4.x/samples/dnn/face_detector/deploy.prototxt"
        "${FACE_DETECTION_MODEL_DIR}/deploy.prototxt")
    download_model_file(
        "https://raw.githubusercontent.com/opencv/opencv_3rdparty/dnn_samples_face_detector_20170830/res10_300x300_ssd_iter_140000.caffemodel"
        "${FACE_DETECTION_MODEL_DIR}/res10_300x300_ssd_iter_140000.caffemodel")
endif()
