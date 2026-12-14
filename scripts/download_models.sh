#!/usr/bin/env bash
# Downloads the neural network models used by the program into ./models
set -euo pipefail

SCRIPT_DIRECTORY="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODEL_DIRECTORY="${SCRIPT_DIRECTORY}/../models"
mkdir -p "${MODEL_DIRECTORY}"

download_file() {
    local url="$1"
    local destination="$2"
    if [[ -f "${destination}" ]]; then
        echo "already present: ${destination}"
        return
    fi
    echo "downloading ${url}"
    curl -L --fail -o "${destination}" "${url}"
}

download_file "https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx" \
              "${MODEL_DIRECTORY}/face_detection_yunet_2023mar.onnx"
download_file "https://raw.githubusercontent.com/opencv/opencv/4.x/samples/dnn/face_detector/deploy.prototxt" \
              "${MODEL_DIRECTORY}/deploy.prototxt"
download_file "https://raw.githubusercontent.com/opencv/opencv_3rdparty/dnn_samples_face_detector_20170830/res10_300x300_ssd_iter_140000.caffemodel" \
              "${MODEL_DIRECTORY}/res10_300x300_ssd_iter_140000.caffemodel"

echo "Models are in ${MODEL_DIRECTORY}"
