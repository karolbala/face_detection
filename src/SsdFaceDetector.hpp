#pragma once

#include "FaceDetector.hpp"

#include <opencv2/dnn.hpp>

class SsdFaceDetector : public FaceDetector {
public:
    SsdFaceDetector(const std::string& prototxtPath,
                    const std::string& caffeWeightsPath,
                    float confidenceThreshold);

    std::vector<FaceDetection> detectFaces(const cv::Mat& frame) override;
    std::string detectorName() const override { return "SSD ResNet-10 (Caffe)"; }

private:
    cv::dnn::Net neuralNetwork_;
    float confidenceThreshold_;
};
