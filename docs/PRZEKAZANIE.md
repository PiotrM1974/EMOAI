# Przekazanie projektu ISKRA

## Stan projektu

Repo zawiera symulator Windows ISKRY, dokumentację referencji EMO, plan wykonawczy, kontrakt zdarzeń i odpowiedzi oraz testy. To jest wersja desktopowa do dalszego rozwijania; nie jest firmware'em Waveshare.

**Instrukcja kontynuacji na innym komputerze:** zacznij od [`HANDOFF-CODEX-ESP32.md`](HANDOFF-CODEX-ESP32.md). Projekt ma być dalej rozwijany wyłącznie w repozytorium EMOAI z celem wdrożenia na ESP32; nie kontynuuj aplikacji tabletowej.

Gotowe: twarz i animacje w przeglądarce, tryb Demo i integracja OpenAI Realtime, lokalne przechowywanie klucza po stronie serwera, zachowania proaktywne z ograniczeniami czasu/licznika, wizualne reakcje sytuacyjne (w tym śmiech, biret, koperta, pogoda i fajerwerki), symulowany salon Hue/Samsung/Play oraz testy jednostkowe.

W trybie OpenAI pytanie o bieżące wydarzenie uruchamia teraz wyszukiwanie źródeł. Odpowiedź oddziela fakt od opinii; opinia może być krytyczna, lecz ma być rzeczowa i uzasadniona. Automatyczne wiadomości nadal wymagają osobnego włączenia w ustawieniach.

Niepodłączone: fizyczne mikrofon/wejście dotykowe/IMU Waveshare, rzeczywiste urządzenia domowe, rzeczywista skrzynka pocztowa i kompletne odtworzenie animacji EMO. Własny głos Realtime wymaga zatwierdzonego ID głosu; domyślnie używany jest `marin`.

Przygotowano w symulatorze kontrakt nasłuchu: `server_vad`, osobne `startListeningSession()` / `stopListeningSession()` oraz 10 sekund na następną komendę po odpowiedzi AI. To nie jest jeszcze obsługa GPIO ani firmware. Szczegóły przejścia na Waveshare opisuje [`ESP32-VOICE-SESSION.md`](ESP32-VOICE-SESSION.md).

## Wymagania i uruchomienie

- Windows, Node.js 20 lub nowszy; nie są wymagane zewnętrzne pakiety.
- W katalogu projektu uruchom `node simulator/server.mjs`, potem otwórz `http://127.0.0.1:4173`.
- Tryb Demo działa bez klucza i dostępu do OpenAI.
- Dla trybu OpenAI ustaw `OPENAI_API_KEY` w środowisku procesu przed uruchomieniem serwera. Opcjonalnie ustaw `ISKRA_REALTIME_VOICE_ID` i `ISKRA_PORT`.
- Testy: `node --test`.

## Następny etap

1. Sprawdzić oficjalny schemat i dokładną rewizję Waveshare ESP32-C6-Touch-AMOLED-2.16, zwłaszcza GPIO przycisku, audio, wyświetlacz, dotyk, IMU i pamięć.
2. Utworzyć osobny, kompilowalny szkielet natywnego firmware’u i przenieść kontrakty ekranu, ruchu oraz głosu; nie traktować WebRTC z symulatora jako gotowego klienta ESP32.
3. Na płytce zmierzyć RAM/flash, płynność animacji, opóźnienie audio, pobór mocy i stabilność Wi-Fi. Oznaczać oddzielnie wyniki symulatora i sprzętu.
4. Sprawdzić połączenie OpenAI i aktualne wydarzenia z wiarygodnymi źródłami na ścieżce docelowej urządzenia.
5. Zintegrować Hue, Samsung i Play po potwierdzeniu dostępnych lokalnych interfejsów oraz autoryzacji.

## Bezpieczeństwo i publikacja

Nie commituj kluczy API, nagrań, lokalnych logów ani zrzutów urządzenia. `.gitignore` wyklucza typowe sekrety, logi i zrzuty; `.env.example` zawiera wyłącznie puste wartości. Przed wypchnięciem zmian wykonaj `git status --short` i przejrzyj zawartość staged files.

