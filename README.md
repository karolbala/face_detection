# Face Detection – detekcja twarzy w strumieniu wideo (C++ / OpenCV DNN)

Projekt zaliczeniowy C++ IGP 2026.

Program wczytuje strumień wideo (plik lub kamerę), w każdej klatce wykrywa twarze przy pomocy
sieci neuronowej dostępnej w OpenCV i **w czasie rzeczywistym** wyświetla wynik w oknie OpenCV:
ramkę wokół twarzy oraz **confidence value** zwróconą przez sieć. Wszystkie otrzymane wartości
confidence są **logowane do pliku tekstowego**.

**Autorzy:** Karol Bała, Mikołaj Etrych

---

## Funkcje

- detekcja twarzy z pliku wideo (`mp4`, `avi`, …) lub z kamery internetowej,
- dwie sieci neuronowe do wyboru:
  - **YuNet** (`cv::FaceDetectorYN`, model ONNX z OpenCV Model Zoo) – szybka i dokładna, OpenCV ≥ 4.8,
  - **SSD ResNet-10** (`cv::dnn`, model Caffe z przykładów OpenCV) – działa na każdym OpenCV 4.x,
- wyświetlanie w czasie rzeczywistym: ramka + `face 97.3%`, kolor zależny od confidence
  (zielony ≥ 0.8, żółty ≥ 0.6, czerwony poniżej), panel z nazwą sieci, FPS i liczbą twarzy,
- log confidence do pliku tekstowego + podsumowanie (liczba detekcji, średnia / min / max),
- opcjonalny zapis wideo z naniesionymi wynikami (`--output`),
- konfiguracja z linii poleceń lub z pliku tekstowego (`--config`),
- tryb wsadowy bez okna (`--no-display`), pauza (spacja), zapętlanie (`--loop`).

## Struktura repozytorium

```
├── CMakeLists.txt              # budowanie + automatyczne pobranie modeli
├── src/
│   ├── main.cpp                # pętla przetwarzania wideo
│   ├── AppConfig.*             # parametry z linii poleceń / pliku konfiguracyjnego
│   ├── FaceDetector.hpp        # wspólny interfejs detektora + struktura FaceDetection
│   ├── FaceDetectorFactory.cpp # tworzenie detektora na podstawie nazwy modelu
│   ├── YuNetFaceDetector.*     # detektor YuNet (ONNX)
│   ├── SsdFaceDetector.*       # detektor SSD ResNet-10 (Caffe)
│   ├── ConfidenceLogger.*      # zapis confidence do pliku + statystyki
│   └── FrameRenderer.*         # rysowanie ramek, etykiet i panelu informacyjnego
├── data/                       # przykładowe dane wejściowe (wideo + pliki konfiguracyjne)
├── models/                     # modele sieci (pobierane automatycznie, nie są w git)
└── scripts/download_models.*   # ręczne pobranie modeli (bash / PowerShell)
```

## Wymagania

- kompilator C++17 (GCC ≥ 9, Clang ≥ 10, MSVC 2019+)
- CMake ≥ 3.16
- OpenCV ≥ 4.5.4 z modułami `dnn`, `objdetect`, `videoio`, `highgui`
  (dla sieci YuNet: OpenCV ≥ 4.8; w OpenCV 5 działa tylko YuNet)

Instalacja OpenCV:

| System | Polecenie |
|--------|-----------|
| Ubuntu / Debian | `sudo apt install build-essential cmake libopencv-dev` |
| macOS | `brew install cmake opencv` |
| Windows | `vcpkg install opencv4[dnn]:x64-windows` lub [oficjalna paczka](https://opencv.org/releases/) |

## Budowanie

```bash
git clone https://github.com/<login>/face-detection.git
cd face-detection
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

Podczas `cmake -S . -B build` modele sieci są automatycznie pobierane do katalogu `models/`.
Gdyby pobieranie się nie powiodło (brak internetu, proxy), można je pobrać ręcznie:

```bash
./scripts/download_models.sh            # Linux / macOS
powershell scripts\download_models.ps1  # Windows
```

**Windows + vcpkg:** dodaj do konfiguracji
`-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`.
Plik wykonywalny znajdzie się w `build\Release\face_detection.exe`.

## Uruchamianie

Wszystkie przykłady uruchamiamy z głównego katalogu repozytorium.

```bash
# przykładowe wideo z repozytorium, domyślne ustawienia
./build/face_detection --input data/sample_video.mp4

# to samo, ale z pliku konfiguracyjnego
./build/face_detection --config data/example_config.txt

# kamera internetowa, sieć SSD, próg 0.7
./build/face_detection --camera 0 --model ssd --threshold 0.7

# tryb wsadowy: bez okna, zapis wideo z ramkami i własny plik logu
./build/face_detection --input data/sample_video.mp4 --no-display --output result.avi --log wyniki.txt
```

### Parametry wiersza poleceń

| Parametr | Opis | Domyślnie |
|----------|------|-----------|
| `--input <ścieżka>` | plik wideo do analizy | – |
| `--camera <nr>` | kamera zamiast pliku (zwykle `0`) | – |
| `--model <yunet\|ssd>` | wybór sieci neuronowej | `yunet` (OpenCV ≥ 4.8), inaczej `ssd` |
| `--model-dir <ścieżka>` | katalog z plikami modeli | `<repo>/models` |
| `--threshold <0..1>` | minimalne confidence, aby uznać detekcję | `0.5` |
| `--log <ścieżka>` | plik logu z wartościami confidence | `confidence_log.txt` |
| `--output <ścieżka>` | zapis wideo z wynikami (MJPG, np. `.avi`) | brak |
| `--config <ścieżka>` | plik konfiguracyjny `klucz = wartość` | brak |
| `--no-display` | bez okna (np. na serwerze) | okno włączone |
| `--loop` | odtwarzaj plik w pętli | wyłączone |
| `-h`, `--help` | pomoc | |

Parametry z linii poleceń nadpisują wartości z pliku `--config`.
Klucze w pliku konfiguracyjnym: `input`, `camera`, `model`, `model-dir`, `threshold`, `log`,
`output`, `display` (`true/false`), `loop` (`true/false`) – patrz `data/example_config.txt`.

### Sterowanie w oknie

| Klawisz | Akcja |
|---------|-------|
| `q` / `Esc` | zakończenie |
| `spacja` | pauza / wznowienie |

## Przykładowy wynik

Plik `data/wynik_detekcji.mp4` to minuta nagrania (2:30–3:30 z `data/sample_video.mp4`)
przetworzona przez program z siecią YuNet i progiem 0.5. W scenie wykrywanych jest
jednocześnie do 15 twarzy – główne postacie z confidence ~0.85–0.95 (zielone ramki)
oraz twarze z tła z niższym confidence (żółte i czerwone ramki).

Wynik dla całego nagrania (5788 klatek): twarze wykryte w 5654 klatkach,
46 084 detekcji, średnie confidence 0.833 (min 0.500, max 0.956).

Wideo wygenerowano poleceniem:

```
face_detection --input data/sample_video.mp4 --output wynik.mp4 --no-display
```

## Plik logu confidence

Każda wykryta twarz to jedna linia (separator `;`). Linie zaczynające się od `#` to metadane
i podsumowanie, więc plik łatwo wczytać np. do Excela lub pandas (`comment='#'`, `sep=';'`).

```
# Face detection confidence log
# started   : 2026-12-12 14:03:51
# source    : data/sample_video.mp4
# detector  : YuNet (ONNX)
# threshold : 0.6
frame_index;timestamp_ms;face_index;confidence;x;y;width;height
0;0.0;0;0.9312;512;188;143;181
0;0.0;1;0.8127;901;240;118;149
1;40.0;0;0.9298;514;189;142;180
...
# ---- summary ----
# finished  : 2026-12-12 14:04:12
# frames processed     : 512
# frames with faces    : 498
# total detections     : 917
# average confidence   : 0.8841
# minimum confidence   : 0.6012
# maximum confidence   : 0.9534
```

(Wartości powyżej są ilustracyjne – format jest taki, jak w pliku generowanym przez program.)

| Kolumna | Znaczenie |
|---------|-----------|
| `frame_index` | numer klatki (od 0) |
| `timestamp_ms` | czas w nagraniu (dla kamery: czas od startu) |
| `face_index` | numer twarzy w klatce (sortowane malejąco po confidence) |
| `confidence` | wartość zwrócona przez sieć, 0–1 |
| `x;y;width;height` | ramka twarzy w pikselach |

## Jak to działa

1. `AppConfig` łączy wartości domyślne, plik konfiguracyjny i parametry wiersza poleceń.
2. `createFaceDetector()` tworzy wybrany detektor za wspólnym interfejsem `FaceDetector`.
3. W pętli `main.cpp` każda klatka z `cv::VideoCapture` trafia do `detectFaces()`:
   - **SSD:** klatka jest skalowana do 300×300 i normalizowana (`blobFromImage`), sieć zwraca
     tablicę `[1, 1, N, 7]` z confidence i znormalizowanymi współrzędnymi ramek;
   - **YuNet:** `cv::FaceDetectorYN` przetwarza klatkę w pełnej rozdzielczości i zwraca dla każdej
     twarzy ramkę, 5 punktów charakterystycznych i wynik (confidence).
4. Detekcje poniżej progu są odrzucane, a pozostałe trafiają do `ConfidenceLogger` i `FrameRenderer`.
5. Klatka z naniesionymi wynikami jest wyświetlana przez `cv::imshow` (opcjonalnie zapisywana do pliku).

## Konwencje kodu (coding guidelines)

| Element | Konwencja | Przykład |
|---------|-----------|----------|
| typy (klasy, struktury) | `PascalCase` | `ConfidenceLogger`, `FaceDetection` |
| funkcje i metody | `camelCase` | `detectFaces()`, `parseCommandLine()` |
| zmienne lokalne i parametry | `camelCase`, opisowe nazwy | `confidenceThreshold`, `frameIndex` |
| pola prywatne klas | `camelCase_` (podkreślnik na końcu) | `neuralNetwork_` |
| stałe | `k` + `PascalCase` | `kFallbackVideoFps` |
| pliki | nazwa klasy, `.hpp` / `.cpp` | `SsdFaceDetector.cpp` |

Nazwy są celowo długie i opisowe (bez skrótów typu `img`, `cnt`, `thr`). Formatowanie: `.clang-format`
w repozytorium (`clang-format -i src/*`).

## Modele i licencje

- YuNet: [OpenCV Model Zoo – face_detection_yunet](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet) (MIT)
- SSD ResNet-10: [OpenCV samples/dnn/face_detector](https://github.com/opencv/opencv/tree/4.x/samples/dnn/face_detector)
