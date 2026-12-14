#include "AppConfig.hpp"

#include <opencv2/core/version.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <ostream>
#include <stdexcept>
#include <vector>

#ifndef DEFAULT_MODEL_DIRECTORY
#define DEFAULT_MODEL_DIRECTORY "models"
#endif

namespace {

std::string trimWhitespace(const std::string& text) {
    const auto isNotSpace = [](unsigned char character) { return !std::isspace(character); };
    const auto firstCharacter = std::find_if(text.begin(), text.end(), isNotSpace);
    const auto lastCharacter = std::find_if(text.rbegin(), text.rend(), isNotSpace).base();
    return firstCharacter < lastCharacter ? std::string(firstCharacter, lastCharacter) : std::string();
}

std::string toLowerCase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text;
}

bool parseBoolean(const std::string& optionName, const std::string& rawValue) {
    const std::string value = toLowerCase(rawValue);
    if (value == "true" || value == "1" || value == "yes" || value == "on") {
        return true;
    }
    if (value == "false" || value == "0" || value == "no" || value == "off") {
        return false;
    }
    throw std::invalid_argument("Option '" + optionName + "' expects true/false, got '" + rawValue + "'");
}

int parseInteger(const std::string& optionName, const std::string& rawValue) {
    try {
        std::size_t parsedCharacters = 0;
        const int value = std::stoi(rawValue, &parsedCharacters);
        if (parsedCharacters != rawValue.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw std::invalid_argument("Option '" + optionName + "' expects an integer, got '" + rawValue + "'");
    }
}

float parseConfidence(const std::string& optionName, const std::string& rawValue) {
    float value = 0.0f;
    try {
        std::size_t parsedCharacters = 0;
        value = std::stof(rawValue, &parsedCharacters);
        if (parsedCharacters != rawValue.size()) {
            throw std::invalid_argument("trailing characters");
        }
    } catch (const std::exception&) {
        throw std::invalid_argument("Option '" + optionName + "' expects a number, got '" + rawValue + "'");
    }
    if (value < 0.0f || value > 1.0f) {
        throw std::invalid_argument("Option '" + optionName + "' must be in range 0.0 - 1.0");
    }
    return value;
}

void applySetting(AppConfig& config, const std::string& key, const std::string& value) {
    if (key == "input") {
        config.inputVideoPath = value;
        config.useCamera = false;
    } else if (key == "camera") {
        config.cameraIndex = parseInteger(key, value);
        config.useCamera = true;
    } else if (key == "model") {
        config.modelType = toLowerCase(value);
        if (config.modelType != "yunet" && config.modelType != "ssd") {
            throw std::invalid_argument("Option 'model' must be 'yunet' or 'ssd', got '" + value + "'");
        }
    } else if (key == "model-dir") {
        config.modelDirectory = value;
    } else if (key == "threshold") {
        config.confidenceThreshold = parseConfidence(key, value);
    } else if (key == "log") {
        config.confidenceLogPath = value;
    } else if (key == "output") {
        config.outputVideoPath = value;
    } else if (key == "display") {
        config.displayWindow = parseBoolean(key, value);
    } else if (key == "loop") {
        config.loopVideo = parseBoolean(key, value);
    } else {
        throw std::invalid_argument("Unknown option '" + key + "'");
    }
}

void loadConfigFile(const std::string& configFilePath, AppConfig& config) {
    std::ifstream configFile(configFilePath);
    if (!configFile.is_open()) {
        throw std::invalid_argument("Cannot open config file: " + configFilePath);
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(configFile, line)) {
        ++lineNumber;
        const std::string trimmedLine = trimWhitespace(line);
        if (trimmedLine.empty() || trimmedLine[0] == '#') {
            continue;
        }
        const std::size_t separatorPosition = trimmedLine.find('=');
        if (separatorPosition == std::string::npos) {
            throw std::invalid_argument(configFilePath + ":" + std::to_string(lineNumber) +
                                        ": expected 'key = value'");
        }
        const std::string key = trimWhitespace(trimmedLine.substr(0, separatorPosition));
        const std::string value = trimWhitespace(trimmedLine.substr(separatorPosition + 1));
        try {
            applySetting(config, key, value);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(configFilePath + ":" + std::to_string(lineNumber) + ": " +
                                        error.what());
        }
    }
}

AppConfig createDefaultConfig() {
    AppConfig config;
    config.modelDirectory = DEFAULT_MODEL_DIRECTORY;
#if CV_VERSION_MAJOR >= 5 || (CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR >= 8)
    config.modelType = "yunet";
#else
    config.modelType = "ssd";
#endif
    return config;
}

}

AppConfig parseCommandLine(int argumentCount, char** argumentValues) {
    AppConfig config = createDefaultConfig();
    const std::vector<std::string> arguments(argumentValues + 1, argumentValues + argumentCount);

    for (std::size_t argumentIndex = 0; argumentIndex < arguments.size(); ++argumentIndex) {
        if (arguments[argumentIndex] == "--config") {
            if (argumentIndex + 1 >= arguments.size()) {
                throw std::invalid_argument("Option '--config' requires a file path");
            }
            loadConfigFile(arguments[argumentIndex + 1], config);
        }
    }

    for (std::size_t argumentIndex = 0; argumentIndex < arguments.size(); ++argumentIndex) {
        const std::string& argument = arguments[argumentIndex];

        if (argument == "-h" || argument == "--help") {
            config.showHelp = true;
        } else if (argument == "--no-display") {
            config.displayWindow = false;
        } else if (argument == "--loop") {
            config.loopVideo = true;
        } else if (argument == "--config") {
            ++argumentIndex;
        } else if (argument.rfind("--", 0) == 0) {
            const std::string key = argument.substr(2);
            if (argumentIndex + 1 >= arguments.size()) {
                throw std::invalid_argument("Option '" + argument + "' requires a value");
            }
            applySetting(config, key, arguments[++argumentIndex]);
        } else {
            applySetting(config, "input", argument);
        }
    }

    if (!config.showHelp && !config.useCamera && config.inputVideoPath.empty()) {
        throw std::invalid_argument("No input given. Use --input <video file> or --camera <index>.");
    }
    return config;
}

void printUsage(std::ostream& outputStream, const std::string& programName) {
    outputStream
        << "Real-time face detection in a video stream (OpenCV DNN)\n\n"
        << "Usage:\n"
        << "  " << programName << " --input <video file> [options]\n"
        << "  " << programName << " --camera <index> [options]\n"
        << "  " << programName << " --config <config file> [options]\n\n"
        << "Options:\n"
        << "  --input <path>        Video file to process (mp4, avi, ...)\n"
        << "  --camera <index>      Use a camera instead of a file (usually 0)\n"
        << "  --model <name>        Neural network: yunet | ssd\n"
        << "  --model-dir <path>    Directory with model files (default: " << DEFAULT_MODEL_DIRECTORY << ")\n"
        << "  --threshold <0..1>    Minimum confidence to accept a face (default: 0.5)\n"
        << "  --log <path>          Confidence log file (default: confidence_log.txt)\n"
        << "  --output <path>       Also save the annotated video (e.g. result.avi)\n"
        << "  --config <path>       Read options from a 'key = value' text file\n"
        << "  --no-display          Do not open a window (batch processing)\n"
        << "  --loop                Restart the video file when it ends\n"
        << "  -h, --help            Show this help\n\n"
        << "Keys in the window: q / Esc - quit, space - pause/resume\n";
}

void printConfig(std::ostream& outputStream, const AppConfig& config) {
    outputStream << "Configuration:\n"
                 << "  source      : "
                 << (config.useCamera ? "camera " + std::to_string(config.cameraIndex) : config.inputVideoPath)
                 << "\n"
                 << "  model       : " << config.modelType << "\n"
                 << "  model dir   : " << config.modelDirectory << "\n"
                 << "  threshold   : " << config.confidenceThreshold << "\n"
                 << "  log file    : " << config.confidenceLogPath << "\n"
                 << "  output video: " << (config.outputVideoPath.empty() ? "(none)" : config.outputVideoPath) << "\n"
                 << "  display     : " << (config.displayWindow ? "yes" : "no") << "\n"
                 << "  loop        : " << (config.loopVideo ? "yes" : "no") << "\n";
}
