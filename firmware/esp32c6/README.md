# EMOAI — natywny firmware ESP32-C6 (w przygotowaniu)

To szkielet uruchomienia ekranu, nie gotowa ISKRA. Kod zawiera oczy LVGL, maszynę stanów przycisk/10 s/czuwanie i heurystyczny detektor dźwięku. Główna funkcja uruchamia tylko ekran. Wi-Fi, konfiguracja klucza, OpenAI, rzeczywiste audio, przycisk i IMU nie są jeszcze połączone z tym kodem. Nie deklarować ich działania na podstawie symulatora.

## Odtworzenie środowiska

1. Zainstalowany ESP-IDF 5.5.2 w `C:/Espressif`, narzędzia wskazane w `Build.ps1`.
2. Uruchom `./firmware/esp32c6/Fetch-Waveshare.ps1`: oficjalny przykład przypięty do rewizji `294543798f1a44e2f2c4d2976522323f2beee11d`. Źródła trafiają do ignorowanego `vendor`.
3. Na Windows użyj ścieżki bez znaków spoza ASCII. Dla obecnego katalogu utworzono `subst Q: "C:\Users\lordd\Documents\ChatGPT\AI w pudełku"`. Przed wykonaniem sprawdź, czy litera Q nie jest zajęta. `subst` nie kopiuje plików.
4. Uruchom `./firmware/esp32c6/Build.ps1 -ProjectDirectory 'Q:/firmware/esp32c6'`. Pierwsza konfiguracja pobiera zależności zgodnie z manifestem i `dependencies.lock`.
5. Wyniki w `build-native` pozostają poza Git. Po zakończeniu wszystkich procesów można usunąć mapowanie przez `subst Q: /D`.

Nie przekazuj klucza API w repo, logach ani argumentach kompilacji. Nie kopiuj katalogu EMOAITAB. Nie przenoś prywatnych kopii urządzenia na GitHub.

## Kopia i odzyskanie

Właściwe EMOAI ma USB serial `84:C7:BB:3D:7A:A0`; Tamagochi `84:C7:BB:3D:88:08` jest wyłączone z zakresu. OpenOCD zawsze musi otrzymać `adapter serial` EMOAI.

Przed zapisem potrzebne są dwa pełne zgodne odczyty Flash po 16 MB i logi JTAG. `Verify-Backup.ps1 -BackupDirectory <katalog>` sprawdza zakończenie odczytów, identyfikator, długość i SHA-256, następnie tworzy prywatny manifest. Różne obrazy nie uprawniają do zapisu; oryginalny program mógł zmienić NVS po ponownym uruchomieniu. Wtedy zachowaj obrazy i wykonaj dwa odczyty w jednym zatrzymaniu CPU.

`Restore.ps1 -BackupDirectory <katalog> -Restore` jest operacją ZAPISU całej pamięci. Skrypt sprawdza identyfikator, manifest i hash, następnie zapisuje oraz weryfikuje obraz przez JTAG. Nie był dotąd testowany rzeczywistym przywracaniem. Nie uruchamiać go w ramach zwykłego sprawdzania kopii.

Wymagania i bieżące etapy: [plan wdrożenia](../../docs/ESP32-IMPLEMENTATION-PLAN.md).
