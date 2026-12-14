#pragma once

#include "FaceDetector.hpp"

#include <fstream>
#include <iosfwd>
#include <string>
#include <vector>

class ConfidenceLogger {
public:
    ConfidenceLogger(const std::string& logFilePath,
                     const std::string& sourceDescription,
                     const std::string& detectorName,
                     float confidenceThreshold);
    ~ConfidenceLogger();

    ConfidenceLogger(const ConfidenceLogger&) = delete;
    ConfidenceLogger& operator=(const ConfidenceLogger&) = delete;

    void logFrame(long frameIndex, double timestampMilliseconds,
                  const std::vector<FaceDetection>& detections);

    void finish();

    void printSummary(std::ostream& outputStream) const;

private:
    std::ofstream logFile_;
    std::string logFilePath_;
    bool isFinished_ = false;

    long processedFrameCount_ = 0;
    long framesWithFacesCount_ = 0;
    long totalDetectionCount_ = 0;
    double confidenceSum_ = 0.0;
    float minimumConfidence_ = 1.0f;
    float maximumConfidence_ = 0.0f;
};
