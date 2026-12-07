# Kontynuacja ISKRY na ESP32 — instrukcja dla Codexa

## Aktualizacja 2026-12-07 — pierwszeństwo przed opisem historycznym poniżej

Podłączono nowe EMOAI: USB/base MAC **84:C7:BB:3D:7A:A0**, ESP32-C6 rev 0.2, Flash 16 MB. Chronione Tamagochi ma **84:C7:BB:3D:88:08**. Każde wywołanie JTAG musi wskazywać dokładny serial EMOAI. Nie wybierać sprzętu po samym numerze COM.

Użytkownik zatwierdził implementację i zależności oficjalnego przykładu Waveshare, polecił JTAG oraz zezwolił na potrzebne dodatkowe skille/wtyczki. ESP-IDF 5.5.2 jest już zainstalowany. Natywny szkielet powstaje w `firmware/esp32c6`; jego `main.cpp` jest wyłącznie próbą uruchomienia ekranu, nie gotowym urządzeniem AI. Nie wgrywać jako ukończonego produktu.

Dwa pełne odczyty JTAG po 16777216 bajtów zakończono pomyślnie i porównano: SHA-256 obu `ABB753F769BB352300EBC5DE7488F754FE8B4089B27ECE6F8B3B0B02A4ACCB14`. Lokalny manifest znajduje się w `device-backups/emoai-84c7bb3d7aa0-20261207/manifest.json`. Kopie są prywatne i wyłączone z Git. Przed zapisem ponownie sprawdzić manifest, hash i podłączony serial. Skrypt `firmware/esp32c6/Restore.ps1` nie był sprawdzany przez rzeczywiste przywrócenie. Niczego nie wgrano. Szkielet kompiluje się w ESP-IDF 5.5.2; testy constexpr maszyny stanów przechodzą, ale integracja AI/audio/Wi-Fi i testy sprzętowe są nadal do wykonania.

Aktualne wymagania sesji są w [ESP32-VOICE-SESSION.md](ESP32-VOICE-SESSION.md), a plan w [ESP32-IMPLEMENTATION-PLAN.md](ESP32-IMPLEMENTATION-PLAN.md). **Po 10 sekundach zamykamy komendy, pozostawiamy lokalną analizę otoczenia.** Timer startuje po rzeczywistym końcu odtwarzania. Zaczepka AI nie otwiera komend. Model dostaje opis zdarzenia, nie nagranie rozmów otoczenia. Wymagania te zastępują starsze stwierdzenia o całkowitym wyłączeniu mikrofonu w czuwaniu.

Niższe sekcje opisują także historyczny symulator; twierdzenie o braku katalogu firmware jest już nieaktualne. Nadal brak potwierdzonego działania rozmowy i mimiki na płytce.

## Najpierw przeczytaj

Pracuj wyłącznie w repozytorium `PiotrM1974/EMOAI`. Ten dokument jest bieżącym handoffem dla kolejnej sesji Codexa. Przed zmianami sprawdź stan gałęzi i przeczytaj `README.md`, `docs/PRZEKAZANIE.md`, `docs/ESP32-VOICE-SESSION.md`, `docs/ANALIZA-EMO.md` oraz `contracts/iskra.json`. Informacje z symulatora traktuj jako projekt i kontrakt zachowania, nie jako działający firmware.

**Zakres kontynuacji: przygotowanie i implementacja docelowego urządzenia Waveshare ESP32-C6-Touch-AMOLED-2.16. Nie rozwijaj aplikacji tabletowej ani niezwiązanych projektów.** Nie deklaruj obsługi sprzętu, dopóki nie istnieje kod firmware’u i nie ma weryfikacji na płytce.

## Cel produktu i decyzje użytkownika

- ISKRA ma działać samodzielnie na Waveshare ESP32-C6-Touch-AMOLED-2.16 jako stacjonarny robot biurkowy. Nie dodawać chodzenia, napędu ani sterowania pozycją.
- AI przez API OpenAI jest zawsze silnikiem rozmowy. Aplikacja i firmware mogą przekazywać kontekst, narzędzia i kierunek wypowiedzi; nie zastępują odpowiedzi modelu gotowymi tekstami.
- Osobowość ma być zaczepialska, lekko żartobliwa i czasem krytyczna, lecz życzliwa. ISKRA może sama rozpoczynać krótkie rozmowy zgodnie z ustawieniami i ciszą nocną.
- O aktualnych wydarzeniach z Polski i świata wypowiadać się po sprawdzeniu źródeł; oddzielać potwierdzony fakt od opinii. Nie udawać aktualnej wiedzy bez wyszukiwania.
- Docelowa rozmowa ma działać bez komputera, tabletu, Raspberry Pi, Home Assistant ani własnego serwera pośredniczącego. Urządzenie łączy się z API przez Wi-Fi. Klucz API ma być wprowadzany w ustawieniach i chroniony na urządzeniu; nie commitować sekretów.
- Użytkownik chce przyszłego sterowania Philips Hue, telewizorem Samsung i dekoderem Play. Teraz te urządzenia są tylko symulowane. Przed wdrożeniem rzeczywistych integracji ustalić ich dostępne lokalne API, autoryzację i ograniczenia.
- Ekran ma prezentować twarz i wyraziste reakcje na wzór referencji EMO; obudowę nie projektujemy. Efekty pogodowe muszą odpowiadać zweryfikowanym danym. Reakcja na silne potrząśnięcie obejmuje dynamiczny zawrót głowy.

## Co już jest w repo

- Windowsowy symulator: `simulator/server.mjs`, `simulator/public/` i `simulator/openai.mjs`; uruchomienie opisano w `README.md`.
- Kontrakty, ustawienia, zachowania i dotychczasowe decyzje znajdują się w `contracts/iskra.json`, `simulator/behavior.mjs`, `docs/ANALIZA-EMO.md` oraz dokumentach przekazania.
- Integracja OpenAI Realtime w symulatorze wykorzystuje WebRTC. Dodano tam serwerowe VAD oraz 10-sekundowe okno na kolejną wypowiedź po finalnej odpowiedzi AI. Kolejna wypowiedź zeruje licznik. Mikrofon jest wyłączany podczas generowania odpowiedzi i zamykany po wygaśnięciu okna.
- `Conversation.startListeningSession()` i `Conversation.stopListeningSession()` są punktami integracji do późniejszego podłączenia fizycznego zdarzenia przycisku w firmware. Przycisk ekranu symulatora służy wyłącznie do demonstracji przebiegu.
- `docs/ESP32-VOICE-SESSION.md` opisuje maszynę stanów sesji głosowej oraz wymagania dla przycisku.
- To repo nadal nie zawiera firmware’u ESP32, sterownika GPIO, sterownika mikrofonu/głośnika ani weryfikacji sprzętowej. Projektu WebRTC z symulatora nie przenosić bezpośrednio na ESP32; dobrać natywny stos i transport po sprawdzeniu aktualnej dokumentacji OpenAI, Espressif i Waveshare.

## Następne kroki

1. Zbadaj dokładną rewizję płytki i oficjalny schemat: przycisk oraz pin GPIO, wyświetlacz AMOLED, kontroler dotyku, IMU, układy audio, wzmacniacz, pamięć i interfejsy. Zapisz źródła i rozbieżności w repo.
2. Wybierz natywne środowisko firmware’u (ESP-IDF albo obsługiwany wariant Arduino) na podstawie oficjalnego wsparcia dla tej płytki. Utwórz minimalny, kompilowalny szkielet w osobnym katalogu firmware, bez naruszania symulatora.
3. Rozdziel kod na moduły: ekran/twarz i animacje, dotyk i IMU, przycisk GPIO z debounce, Wi-Fi, audio, klient OpenAI, narzędzia/integracje oraz bezpieczne ustawienia. Ustal jawny kontrakt zdarzeń i stanów z `contracts/iskra.json`.
4. Zaimplementuj głos etapami: sprzętowy przycisk uruchamia sesję; AI odpowiada; urządzenie przyjmuje następną komendę przez 10 sekund po finalnej odpowiedzi; mowa w tym oknie resetuje timer; timeout zatrzymuje mikrofon i połączenie. Dobierz transport Realtime obsługiwany przez aktualne API i ograniczenia ESP32-C6. Nie przechowuj otwartego nasłuchu po timeout.
5. Zmierz pamięć, płynność obrazu, opóźnienie audio, pobór mocy, stabilność Wi-Fi i zachowanie po błędach na rzeczywistym urządzeniu. Rozróżnij wyniki symulatora od pomiarów sprzętowych.
6. Dopiero potem implementuj i weryfikuj Hue, Samsung i Play. Dla każdej akcji wymagaj jawnej intencji użytkownika, waliduj parametry i raportuj niepowodzenie urządzenia.

## Sposób pracy Codexa

- Korzystaj z oficjalnych, aktualnych źródeł, gdy sprawdzasz specyfikację płytki, GPIO, biblioteki lub API. Nie zgaduj numeru pinu, pinoutu audio ani możliwości sprzętu.
- Zanim dodasz zależność lub narzędzie, uzyskaj zgodę użytkownika. Nie instaluj niczego automatycznie.
- Trzymaj zmiany w `PiotrM1974/EMOAI`, aktualizuj dokumentację oraz synchronizuj uzgodniony kod z repozytorium. Nie przenoś plików z katalogu `EMOAITAB`.
- Nie zapisuj ani nie publikuj kluczy API, nagrań, logów prywatnych i zrzutów ekranu. Nie wpisuj sekretu do promptu ani testów.
- W raporcie jasno podawaj, co działa w symulatorze, co jest tylko przygotowane w kontrakcie, a co potwierdzono na fizycznej płytce.

## Prompt do wklejenia w nowym czacie Codexa

> Kontynuuj projekt ISKRA w repozytorium EMOAI, zgodnie z `docs/HANDOFF-CODEX-ESP32.md`. Pracuj wyłącznie nad przygotowaniem i implementacją na Waveshare ESP32-C6-Touch-AMOLED-2.16; nie rozwijaj aplikacji tabletowej ani innych projektów. Najpierw sprawdź stan repo i przeczytaj wskazane dokumenty. Zweryfikuj specyfikację sprzętu w oficjalnych źródłach, potem wykonaj następny niezależny krok w repo. AI przez API OpenAI pozostaje silnikiem każdej rozmowy; zachowaj ustalone zachowania, w tym start nasłuchu fizycznym przyciskiem i 10 sekund na kolejną komendę po odpowiedzi. Nie wymyślaj pinoutu, nie deklaruj testu sprzętowego bez płytki, nie instaluj zależności bez mojej zgody i nie zapisuj sekretów. Na końcu zsynchronizuj zmiany z EMOAI i podaj dokładnie, co zostało zweryfikowane.
