#pragma once

#include "FaceDetector.hpp"

#include <opencv2/objdetect.hpp>

class YuNetFaceDetector : public FaceDetector {
public:
    YuNetFaceDetector(const std::string& onnxModelPath, float confidenceThreshold);

    std::vector<FaceDetection> detectFaces(const cv::Mat& frame) override;
    std::string detectorName() const override { return "YuNet (ONNX)"; }

private:
    cv::Ptr<cv::FaceDetectorYN> faceDetectorYuNet_;
    cv::Size currentInputSize_;
};
