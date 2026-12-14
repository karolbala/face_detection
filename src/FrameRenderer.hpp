#pragma once

#include "FaceDetector.hpp"

#include <string>
#include <vector>

void drawDetections(cv::Mat& frame,
                    const std::vector<FaceDetection>& detections,
                    const std::string& detectorName,
                    double framesPerSecond,
                    bool isPaused);
