#include "YuNetFaceDetector.hpp"

#include <algorithm>
#include <stdexcept>

namespace {
const float kNonMaximumSuppressionThreshold = 0.3f;
const int kMaximumCandidatesBeforeNms = 5000;
const int kScoreColumnIndex = 14;
}

YuNetFaceDetector::YuNetFaceDetector(const std::string& onnxModelPath, float confidenceThreshold)
    : currentInputSize_(320, 320) {
    faceDetectorYuNet_ = cv::FaceDetectorYN::create(onnxModelPath, "", currentInputSize_,
                                                    confidenceThreshold,
                                                    kNonMaximumSuppressionThreshold,
                                                    kMaximumCandidatesBeforeNms);
    if (!faceDetectorYuNet_) {
        throw std::runtime_error("Could not load YuNet model from " + onnxModelPath);
    }
}

std::vector<FaceDetection> YuNetFaceDetector::detectFaces(const cv::Mat& frame) {
    std::vector<FaceDetection> detectedFaces;
    if (frame.empty()) {
        return detectedFaces;
    }

    if (frame.size() != currentInputSize_) {
        currentInputSize_ = frame.size();
        faceDetectorYuNet_->setInputSize(currentInputSize_);
    }

    cv::Mat detectionRows;
    faceDetectorYuNet_->detect(frame, detectionRows);

    const cv::Rect frameArea(0, 0, frame.cols, frame.rows);

    for (int rowIndex = 0; rowIndex < detectionRows.rows; ++rowIndex) {
        const cv::Rect rawBox(static_cast<int>(detectionRows.at<float>(rowIndex, 0)),
                              static_cast<int>(detectionRows.at<float>(rowIndex, 1)),
                              static_cast<int>(detectionRows.at<float>(rowIndex, 2)),
                              static_cast<int>(detectionRows.at<float>(rowIndex, 3)));
        const cv::Rect clippedBox = rawBox & frameArea;
        if (clippedBox.area() <= 0) {
            continue;
        }
        const float confidence = detectionRows.at<float>(rowIndex, kScoreColumnIndex);
        detectedFaces.push_back({clippedBox, confidence});
    }

    std::sort(detectedFaces.begin(), detectedFaces.end(),
              [](const FaceDetection& first, const FaceDetection& second) {
                  return first.confidence > second.confidence;
              });
    return detectedFaces;
}
