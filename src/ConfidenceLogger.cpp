#include "ConfidenceLogger.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace {

std::string currentDateTime() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    std::ostringstream formattedTime;
    formattedTime << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return formattedTime.str();
}

}

ConfidenceLogger::ConfidenceLogger(const std::string& logFilePath,
                                   const std::string& sourceDescription,
                                   const std::string& detectorName,
                                   float confidenceThreshold)
    : logFile_(logFilePath, std::ios::out | std::ios::trunc), logFilePath_(logFilePath) {
    if (!logFile_.is_open()) {
        throw std::runtime_error("Cannot open log file for writing: " + logFilePath);
    }
    logFile_ << "# Face detection confidence log\n"
             << "# started   : " << currentDateTime() << "\n"
             << "# source    : " << sourceDescription << "\n"
             << "# detector  : " << detectorName << "\n"
             << "# threshold : " << confidenceThreshold << "\n"
             << "frame_index;timestamp_ms;face_index;confidence;x;y;width;height\n";
    logFile_ << std::fixed;
}

ConfidenceLogger::~ConfidenceLogger() {
    try {
        finish();
    } catch (...) {
    }
}

void ConfidenceLogger::logFrame(long frameIndex, double timestampMilliseconds,
                                const std::vector<FaceDetection>& detections) {
    ++processedFrameCount_;
    if (detections.empty()) {
        return;
    }
    ++framesWithFacesCount_;

    for (std::size_t faceIndex = 0; faceIndex < detections.size(); ++faceIndex) {
        const FaceDetection& detection = detections[faceIndex];
        logFile_ << frameIndex << ';'
                 << std::setprecision(1) << timestampMilliseconds << ';'
                 << faceIndex << ';'
                 << std::setprecision(4) << detection.confidence << ';'
                 << detection.boundingBox.x << ';' << detection.boundingBox.y << ';'
                 << detection.boundingBox.width << ';' << detection.boundingBox.height << '\n';

        ++totalDetectionCount_;
        confidenceSum_ += detection.confidence;
        minimumConfidence_ = std::min(minimumConfidence_, detection.confidence);
        maximumConfidence_ = std::max(maximumConfidence_, detection.confidence);
    }
}

void ConfidenceLogger::printSummary(std::ostream& outputStream) const {
    const double averageConfidence =
        totalDetectionCount_ > 0 ? confidenceSum_ / static_cast<double>(totalDetectionCount_) : 0.0;

    outputStream << "frames processed     : " << processedFrameCount_ << "\n"
                 << "frames with faces    : " << framesWithFacesCount_ << "\n"
                 << "total detections     : " << totalDetectionCount_ << "\n";
    if (totalDetectionCount_ > 0) {
        outputStream << std::fixed << std::setprecision(4)
                     << "average confidence   : " << averageConfidence << "\n"
                     << "minimum confidence   : " << minimumConfidence_ << "\n"
                     << "maximum confidence   : " << maximumConfidence_ << "\n";
        outputStream.unsetf(std::ios::floatfield);
    }
}

void ConfidenceLogger::finish() {
    if (isFinished_) {
        return;
    }
    isFinished_ = true;

    std::ostringstream summaryText;
    printSummary(summaryText);

    logFile_ << "# ---- summary ----\n"
             << "# finished  : " << currentDateTime() << "\n";
    std::istringstream summaryLines(summaryText.str());
    std::string summaryLine;
    while (std::getline(summaryLines, summaryLine)) {
        logFile_ << "# " << summaryLine << "\n";
    }
    logFile_.close();
}
