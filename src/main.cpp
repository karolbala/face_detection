#include "AppConfig.hpp"
#include "ConfidenceLogger.hpp"
#include "FaceDetector.hpp"
#include "FrameRenderer.hpp"

#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>

#include <chrono>
#include <exception>
#include <iostream>
#include <memory>

namespace {

const char* const kWindowName = "Face detection";
const int kEscapeKeyCode = 27;
const double kFpsSmoothingFactor = 0.1;
const double kFallbackVideoFps = 25.0;

using SteadyClock = std::chrono::steady_clock;

double millisecondsSince(SteadyClock::time_point startTime) {
    return std::chrono::duration<double, std::milli>(SteadyClock::now() - startTime).count();
}

cv::VideoCapture openVideoSource(const AppConfig& config) {
    cv::VideoCapture videoCapture;
    if (config.useCamera) {
        videoCapture.open(config.cameraIndex);
    } else {
        videoCapture.open(config.inputVideoPath);
    }
    if (!videoCapture.isOpened()) {
        throw std::runtime_error(config.useCamera
                                     ? "Cannot open camera " + std::to_string(config.cameraIndex)
                                     : "Cannot open video file: " + config.inputVideoPath);
    }
    return videoCapture;
}

int chooseVideoCodec(const std::string& outputPath) {
    const std::string mp4Extension = ".mp4";
    const bool isMp4File = outputPath.size() >= mp4Extension.size() &&
                           outputPath.compare(outputPath.size() - mp4Extension.size(),
                                              mp4Extension.size(), mp4Extension) == 0;
    return isMp4File ? cv::VideoWriter::fourcc('m', 'p', '4', 'v')
                     : cv::VideoWriter::fourcc('M', 'J', 'P', 'G');
}

bool isWindowClosedByUser() {
    return cv::getWindowProperty(kWindowName, cv::WND_PROP_VISIBLE) < 1.0;
}

int runFaceDetection(const AppConfig& config) {
    printConfig(std::cout, config);

    std::unique_ptr<FaceDetector> faceDetector =
        createFaceDetector(config.modelType, config.modelDirectory, config.confidenceThreshold);
    std::cout << "Detector loaded: " << faceDetector->detectorName() << "\n";

    cv::VideoCapture videoCapture = openVideoSource(config);
    double sourceFps = videoCapture.get(cv::CAP_PROP_FPS);
    if (sourceFps <= 1.0 || sourceFps > 240.0) {
        sourceFps = kFallbackVideoFps;
    }

    const std::string sourceDescription =
        config.useCamera ? "camera " + std::to_string(config.cameraIndex) : config.inputVideoPath;
    ConfidenceLogger confidenceLogger(config.confidenceLogPath, sourceDescription,
                                      faceDetector->detectorName(), config.confidenceThreshold);

    cv::VideoWriter annotatedVideoWriter;
    if (config.displayWindow) {
        cv::namedWindow(kWindowName, cv::WINDOW_NORMAL);
    }

    const SteadyClock::time_point processingStartTime = SteadyClock::now();
    cv::Mat currentFrame;
    std::vector<FaceDetection> currentDetections;
    long frameIndex = 0;
    long framesSinceRewind = 0;
    double smoothedFps = 0.0;
    bool isPaused = false;

    while (true) {
        if (!isPaused) {
            const SteadyClock::time_point frameStartTime = SteadyClock::now();

            if (!videoCapture.read(currentFrame) || currentFrame.empty()) {
                const bool canRewind = config.loopVideo && !config.useCamera && framesSinceRewind > 0;
                if (canRewind) {
                    videoCapture.set(cv::CAP_PROP_POS_FRAMES, 0);
                    framesSinceRewind = 0;
                    continue;
                }
                std::cout << "End of video stream.\n";
                break;
            }
            ++framesSinceRewind;

            currentDetections = faceDetector->detectFaces(currentFrame);

            const double timestampMilliseconds = config.useCamera
                                                     ? millisecondsSince(processingStartTime)
                                                     : videoCapture.get(cv::CAP_PROP_POS_MSEC);
            confidenceLogger.logFrame(frameIndex, timestampMilliseconds, currentDetections);

            const double frameProcessingMilliseconds = millisecondsSince(frameStartTime);
            const double instantFps = frameProcessingMilliseconds > 0.0 ? 1000.0 / frameProcessingMilliseconds : 0.0;
            smoothedFps = smoothedFps == 0.0
                              ? instantFps
                              : (1.0 - kFpsSmoothingFactor) * smoothedFps + kFpsSmoothingFactor * instantFps;

            cv::Mat annotatedFrame = currentFrame.clone();
            drawDetections(annotatedFrame, currentDetections, faceDetector->detectorName(), smoothedFps, false);

            if (!config.outputVideoPath.empty()) {
                if (!annotatedVideoWriter.isOpened()) {
                    annotatedVideoWriter.open(config.outputVideoPath,
                                              chooseVideoCodec(config.outputVideoPath), sourceFps,
                                              annotatedFrame.size());
                    if (!annotatedVideoWriter.isOpened()) {
                        throw std::runtime_error("Cannot create output video: " + config.outputVideoPath);
                    }
                }
                annotatedVideoWriter.write(annotatedFrame);
            }

            if (config.displayWindow) {
                cv::imshow(kWindowName, annotatedFrame);
            } else if (frameIndex % 100 == 0) {
                std::cout << "frame " << frameIndex << ", faces: " << currentDetections.size() << "\n";
            }
            ++frameIndex;
        }

        if (config.displayWindow) {
            const int pressedKey = cv::waitKey(isPaused ? 50 : 1) & 0xFF;
            if (pressedKey == 'q' || pressedKey == kEscapeKeyCode || isWindowClosedByUser()) {
                std::cout << "Stopped by user.\n";
                break;
            }
            if (pressedKey == ' ') {
                isPaused = !isPaused;
                if (isPaused && !currentFrame.empty()) {
                    cv::Mat pausedFrame = currentFrame.clone();
                    drawDetections(pausedFrame, currentDetections, faceDetector->detectorName(), smoothedFps, true);
                    cv::imshow(kWindowName, pausedFrame);
                }
            }
        }
    }

    confidenceLogger.finish();
    std::cout << "\nSummary:\n";
    confidenceLogger.printSummary(std::cout);
    std::cout << "Confidence values written to: " << config.confidenceLogPath << "\n";
    if (!config.outputVideoPath.empty()) {
        std::cout << "Annotated video written to: " << config.outputVideoPath << "\n";
    }

    if (config.displayWindow) {
        cv::destroyAllWindows();
    }
    return 0;
}

}

int main(int argumentCount, char** argumentValues) {
    const std::string programName = argumentCount > 0 ? argumentValues[0] : "face_detection";

    AppConfig config;
    try {
        config = parseCommandLine(argumentCount, argumentValues);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n\n";
        printUsage(std::cerr, programName);
        return 2;
    }

    if (config.showHelp) {
        printUsage(std::cout, programName);
        return 0;
    }

    try {
        return runFaceDetection(config);
    } catch (const cv::Exception& error) {
        std::cerr << "OpenCV error: " << error.what() << "\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
    }
    return 1;
}
