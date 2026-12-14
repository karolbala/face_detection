#pragma once

#include <iosfwd>
#include <string>

struct AppConfig {
    std::string inputVideoPath;
    int cameraIndex = 0;
    bool useCamera = false;

    std::string modelType;
    std::string modelDirectory;
    float confidenceThreshold = 0.5f;

    std::string confidenceLogPath = "confidence_log.txt";
    std::string outputVideoPath;

    bool displayWindow = true;
    bool loopVideo = false;
    bool showHelp = false;
};

AppConfig parseCommandLine(int argumentCount, char** argumentValues);

void printUsage(std::ostream& outputStream, const std::string& programName);

void printConfig(std::ostream& outputStream, const AppConfig& config);
