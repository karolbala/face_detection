#include "FaceDetector.hpp"
#include "SsdFaceDetector.hpp"
#include "YuNetFaceDetector.hpp"

#include <fstream>
#include <stdexcept>

namespace {

const char* const kYuNetModelFileName = "face_detection_yunet_2023mar.onnx";
const char* const kSsdPrototxtFileName = "deploy.prototxt";
const char* const kSsdWeightsFileName = "res10_300x300_ssd_iter_140000.caffemodel";

std::string joinPath(const std::string& directory, const std::string& fileName) {
    if (directory.empty()) {
        return fileName;
    }
    const char lastCharacter = directory.back();
    if (lastCharacter == '/' || lastCharacter == '\\') {
        return directory + fileName;
    }
    return directory + "/" + fileName;
}

void requireFileExists(const std::string& filePath) {
    std::ifstream fileStream(filePath, std::ios::binary);
    if (!fileStream.good()) {
        throw std::runtime_error("Model file not found: " + filePath +
                                 "\nRun scripts/download_models.sh (Linux/macOS) or "
                                 "scripts/download_models.ps1 (Windows), or re-run CMake.");
    }
}

}

std::unique_ptr<FaceDetector> createFaceDetector(const std::string& modelType,
                                                 const std::string& modelDirectory,
                                                 float confidenceThreshold) {
    if (modelType == "yunet") {
        const std::string onnxModelPath = joinPath(modelDirectory, kYuNetModelFileName);
        requireFileExists(onnxModelPath);
        return std::make_unique<YuNetFaceDetector>(onnxModelPath, confidenceThreshold);
    }

    if (modelType == "ssd") {
        const std::string prototxtPath = joinPath(modelDirectory, kSsdPrototxtFileName);
        const std::string caffeWeightsPath = joinPath(modelDirectory, kSsdWeightsFileName);
        requireFileExists(prototxtPath);
        requireFileExists(caffeWeightsPath);
        return std::make_unique<SsdFaceDetector>(prototxtPath, caffeWeightsPath,
                                                 confidenceThreshold);
    }

    throw std::invalid_argument("Unknown model type '" + modelType +
                                "'. Supported values: yunet, ssd");
}
