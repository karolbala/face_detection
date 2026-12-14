# Downloads the neural network models used by the program into .\models
$ErrorActionPreference = "Stop"

$modelDirectory = Join-Path $PSScriptRoot "..\models"
New-Item -ItemType Directory -Force -Path $modelDirectory | Out-Null

$modelFiles = @{
    "face_detection_yunet_2023mar.onnx"        = "https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx"
    "deploy.prototxt"                          = "https://raw.githubusercontent.com/opencv/opencv/4.x/samples/dnn/face_detector/deploy.prototxt"
    "res10_300x300_ssd_iter_140000.caffemodel" = "https://raw.githubusercontent.com/opencv/opencv_3rdparty/dnn_samples_face_detector_20170830/res10_300x300_ssd_iter_140000.caffemodel"
}

foreach ($fileName in $modelFiles.Keys) {
    $destination = Join-Path $modelDirectory $fileName
    if (Test-Path $destination) {
        Write-Host "already present: $destination"
        continue
    }
    Write-Host "downloading $($modelFiles[$fileName])"
    Invoke-WebRequest -Uri $modelFiles[$fileName] -OutFile $destination
}

Write-Host "Models are in $modelDirectory"
