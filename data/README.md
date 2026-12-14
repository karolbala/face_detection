# Dane wejściowe

| Plik | Opis |
|------|------|
| `sample_video.mp4` | Przykładowe nagranie: scena z gali z filmu „Bękarty wojny” (2009), 4 min, 1280×720, 24 fps |
| `example_config.txt` | Konfiguracja: plik wideo, sieć YuNet, próg 0.6, zapis wideo wynikowego |
| `example_config_ssd_camera.txt` | Konfiguracja: kamera internetowa, sieć SSD, próg 0.5 |

## Przykładowe wideo

Scena dobrze sprawdza detektor w różnych warunkach:
- zbliżenia twarzy z przodu (wysokie confidence, zwykle > 0.9),
- postacie stojące bokiem / z profilu (niższe confidence),
- tłum w tle z małymi twarzami (różnica między YuNet a SSD),
- zmiany kadru i oświetlenia, napisy na obrazie.

Fragment filmu © 2009 Universal Studios – użyty wyłącznie do celów edukacyjnych
w prywatnym repozytorium projektu zaliczeniowego.

Program obsługuje każdy format, który potrafi otworzyć OpenCV (`mp4`, `avi`, `mkv`, …),
a także obraz z kamery (`--camera 0`).
