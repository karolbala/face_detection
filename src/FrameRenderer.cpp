#include "FrameRenderer.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cstdio>

namespace {

const int kFontFace = cv::FONT_HERSHEY_SIMPLEX;

cv::Scalar colorForConfidence(float confidence) {
    if (confidence >= 0.8f) {
        return cv::Scalar(0, 200, 0);
    }
    if (confidence >= 0.6f) {
        return cv::Scalar(0, 210, 255);
    }
    return cv::Scalar(0, 0, 255);
}

void drawLabelWithBackground(cv::Mat& frame, const std::string& labelText, cv::Point anchorPoint,
                             const cv::Scalar& backgroundColor, double fontScale, int thickness) {
    int textBaseline = 0;
    const cv::Size textSize = cv::getTextSize(labelText, kFontFace, fontScale, thickness, &textBaseline);

    int labelTop = anchorPoint.y - textSize.height - textBaseline - 4;
    if (labelTop < 0) {
        labelTop = anchorPoint.y;
    }
    const int labelLeft = std::clamp(anchorPoint.x, 0, std::max(0, frame.cols - textSize.width - 4));

    const cv::Rect labelBackground(labelLeft, labelTop, textSize.width + 4,
                                   textSize.height + textBaseline + 4);
    cv::rectangle(frame, labelBackground & cv::Rect(0, 0, frame.cols, frame.rows), backgroundColor,
                  cv::FILLED);
    cv::putText(frame, labelText, cv::Point(labelLeft + 2, labelTop + textSize.height + 2), kFontFace,
                fontScale, cv::Scalar(0, 0, 0), thickness, cv::LINE_AA);
}

}

void drawDetections(cv::Mat& frame,
                    const std::vector<FaceDetection>& detections,
                    const std::string& detectorName,
                    double framesPerSecond,
                    bool isPaused) {
    const double fontScale = std::max(0.45, frame.cols / 1600.0);
    const int lineThickness = std::max(1, frame.cols / 640);

    char confidenceText[32];
    for (const FaceDetection& detection : detections) {
        const cv::Scalar boxColor = colorForConfidence(detection.confidence);
        cv::rectangle(frame, detection.boundingBox, boxColor, lineThickness + 1, cv::LINE_AA);

        std::snprintf(confidenceText, sizeof(confidenceText), "face %.1f%%", detection.confidence * 100.0f);
        drawLabelWithBackground(frame, confidenceText, detection.boundingBox.tl(), boxColor, fontScale,
                                lineThickness);
    }

    char panelText[128];
    std::snprintf(panelText, sizeof(panelText), "%s | FPS: %.1f | faces: %zu%s", detectorName.c_str(),
                  framesPerSecond, detections.size(), isPaused ? " | PAUSED" : "");
    int textBaseline = 0;
    const cv::Size panelTextSize = cv::getTextSize(panelText, kFontFace, fontScale, lineThickness, &textBaseline);
    const cv::Rect panelArea(0, 0, std::min(frame.cols, panelTextSize.width + 16),
                             std::min(frame.rows, panelTextSize.height + textBaseline + 16));

    cv::Mat panelRegion = frame(panelArea);
    cv::Mat darkOverlay(panelRegion.size(), panelRegion.type(), cv::Scalar::all(0));
    cv::addWeighted(darkOverlay, 0.6, panelRegion, 0.4, 0.0, panelRegion);
    cv::putText(frame, panelText, cv::Point(8, 8 + panelTextSize.height), kFontFace, fontScale,
                cv::Scalar(255, 255, 255), lineThickness, cv::LINE_AA);
}
