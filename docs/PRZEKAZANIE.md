# Przekazanie projektu ISKRA

## Stan projektu

Repo zawiera symulator Windows ISKRY, dokumentację referencji EMO, plan wykonawczy, kontrakt zdarzeń i odpowiedzi oraz testy. To jest wersja desktopowa do dalszego rozwijania; nie jest firmware'em Waveshare.

Gotowe: twarz i animacje w przeglądarce, tryb Demo i integracja OpenAI Realtime, lokalne przechowywanie klucza po stronie serwera, zachowania proaktywne z ograniczeniami czasu/licznika, wizualne reakcje sytuacyjne (w tym śmiech, biret, koperta, pogoda i fajerwerki), symulowany salon Hue/Samsung/Play oraz testy jednostkowe.

W trybie OpenAI pytanie o bieżące wydarzenie uruchamia teraz wyszukiwanie źródeł. Odpowiedź oddziela fakt od opinii; opinia może być krytyczna, lecz ma być rzeczowa i uzasadniona. Automatyczne wiadomości nadal wymagają osobnego włączenia w ustawieniach.

Niepodłączone: fizyczne mikrofon/wejście dotykowe/IMU Waveshare, rzeczywiste urządzenia domowe, rzeczywista skrzynka pocztowa i kompletne odtworzenie animacji EMO. Własny głos Realtime wymaga zatwierdzonego ID głosu; domyślnie używany jest `marin`.

## Wymagania i uruchomienie

- Windows, Node.js 20 lub nowszy; nie są wymagane zewnętrzne pakiety.
- W katalogu projektu uruchom `node simulator/server.mjs`, potem otwórz `http://127.0.0.1:4173`.
- Tryb Demo działa bez klucza i dostępu do OpenAI.
- Dla trybu OpenAI ustaw `OPENAI_API_KEY` w środowisku procesu przed uruchomieniem serwera. Opcjonalnie ustaw `ISKRA_REALTIME_VOICE_ID` i `ISKRA_PORT`.
- Testy: `node --test`.

## Następny etap

1. Uruchomić symulator w docelowym środowisku i ręcznie obejrzeć aktualne efekty wizualne.
2. Sprawdzić połączenie OpenAI Realtime i wyszukiwanie pogody z lokalnie skonfigurowanym kluczem.
3. Rozszerzyć testy przeglądarkowe, gdy będzie dostępne środowisko UI.
4. Zaprojektować firmware dla ESP32-C6-Touch-AMOLED-2.16 z uwzględnieniem pamięci, audio, dotyku i QMI8658; zmierzyć zużycie RAM/flash na rzeczywistej płytce.
5. Zintegrować Hue, Samsung i Play z ich lokalnymi interfejsami po oddzielnym sprawdzeniu dostępności i metod autoryzacji.

## Bezpieczeństwo i publikacja

Nie commituj kluczy API, nagrań, lokalnych logów ani zrzutów urządzenia. `.gitignore` wyklucza typowe sekrety, logi i zrzuty; `.env.example` zawiera wyłącznie puste wartości. Przed wypchnięciem zmian wykonaj `git status --short` i przejrzyj zawartość staged files.

