#include "SsdFaceDetector.hpp"

#include <algorithm>
#include <stdexcept>

namespace {
const cv::Size kNetworkInputSize(300, 300);
const cv::Scalar kTrainingMeanValues(104.0, 177.0, 123.0);
}

SsdFaceDetector::SsdFaceDetector(const std::string& prototxtPath,
                                 const std::string& caffeWeightsPath,
                                 float confidenceThreshold)
    : confidenceThreshold_(confidenceThreshold) {
#if CV_VERSION_MAJOR >= 5
    (void)prototxtPath;
    (void)caffeWeightsPath;
    throw std::runtime_error(
        "The SSD (Caffe) model is not supported in OpenCV 5. Use --model yunet.");
#else
    neuralNetwork_ = cv::dnn::readNetFromCaffe(prototxtPath, caffeWeightsPath);
    if (neuralNetwork_.empty()) {
        throw std::runtime_error("Could not load SSD model from " + prototxtPath + " and " +
                                 caffeWeightsPath);
    }
#endif
}

std::vector<FaceDetection> SsdFaceDetector::detectFaces(const cv::Mat& frame) {
    std::vector<FaceDetection> detectedFaces;
    if (frame.empty()) {
        return detectedFaces;
    }

    const cv::Mat inputBlob = cv::dnn::blobFromImage(frame, 1.0, kNetworkInputSize,
                                                     kTrainingMeanValues, false, false);
    neuralNetwork_.setInput(inputBlob);
    cv::Mat networkOutput = neuralNetwork_.forward();

    const int numberOfDetections = networkOutput.size[2];
    const int valuesPerDetection = networkOutput.size[3];
    const cv::Mat detectionRows(numberOfDetections, valuesPerDetection, CV_32F,
                                networkOutput.ptr<float>());

    const cv::Rect frameArea(0, 0, frame.cols, frame.rows);

    for (int detectionIndex = 0; detectionIndex < numberOfDetections; ++detectionIndex) {
        const float confidence = detectionRows.at<float>(detectionIndex, 2);
        if (confidence < confidenceThreshold_) {
            continue;
        }

        const int left = static_cast<int>(detectionRows.at<float>(detectionIndex, 3) * frame.cols);
        const int top = static_cast<int>(detectionRows.at<float>(detectionIndex, 4) * frame.rows);
        const int right = static_cast<int>(detectionRows.at<float>(detectionIndex, 5) * frame.cols);
        const int bottom = static_cast<int>(detectionRows.at<float>(detectionIndex, 6) * frame.rows);

        const cv::Rect clippedBox = cv::Rect(cv::Point(left, top), cv::Point(right, bottom)) & frameArea;
        if (clippedBox.area() <= 0) {
            continue;
        }

        detectedFaces.push_back({clippedBox, confidence});
    }

    std::sort(detectedFaces.begin(), detectedFaces.end(),
              [](const FaceDetection& first, const FaceDetection& second) {
                  return first.confidence > second.confidence;
              });
    return detectedFaces;
}
