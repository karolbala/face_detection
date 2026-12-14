#pragma once

#include <opencv2/core.hpp>

#include <memory>
#include <string>
#include <vector>

struct FaceDetection {
    cv::Rect boundingBox;
    float confidence = 0.0f;
};

class FaceDetector {
public:
    virtual ~FaceDetector() = default;

    virtual std::vector<FaceDetection> detectFaces(const cv::Mat& frame) = 0;

    virtual std::string detectorName() const = 0;
};

std::unique_ptr<FaceDetector> createFaceDetector(const std::string& modelType,
                                                 const std::string& modelDirectory,
                                                 float confidenceThreshold);
