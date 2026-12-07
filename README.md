# ISKRA — symulator Windows

**Aktualny kierunek: samodzielny firmware ESP32 w `firmware/esp32c6`.** Zacznij kontynuację od [bieżącego stanu urządzenia](docs/ESP32-CURRENT-STATUS.md) i [pakietu mimiki/pogody](docs/ESP32-PENDING-RELEASE.md). Poniższe instrukcje opisują wcześniejszy symulator Windows, nie sposób uruchomienia firmware’u.

Lokalny symulator stacjonarnego towarzysza biurkowego. Wygląd nawiązuje do ekspresyjnego robota EMO z [podanego filmu](https://www.youtube.com/watch?v=abqUMxj-1WI): mimika, reakcje na dotyk i głos, osobowość oraz krótkie zaczepki. ISKRA nie chodzi, nie przechyla się i nie zmienia położenia.

Docelowym urządzeniem jest samodzielny Waveshare ESP32-C6-Touch-AMOLED-2.16. Symulator nie jest firmware’em; aktualne decyzje, stan techniczny i prompt do kontynuacji na innym komputerze są w [`docs/HANDOFF-CODEX-ESP32.md`](docs/HANDOFF-CODEX-ESP32.md).

## Uruchomienie

Wymagany jest Node.js 20 lub nowszy; projekt używa wbudowanych modułów, bez instalowania pakietów.

```powershell
node simulator/server.mjs
```

Otwórz `http://127.0.0.1:4173`. Zmienna `$env:ISKRA_PORT = "4174"` pozwala wskazać inny port.

## Tryby

- **Podgląd** działa lokalnie i służy do oglądania animowanej twarzy, mimiki, reakcji na dotyk i symulowanych zdarzeń IMU. Rozmowa, opinie i spontaniczne zaczepki nie są odgrywane gotowymi tekstami — generuje je wyłącznie model AI po połączeniu z OpenAI.
- Twarz ma krótkie ekspresje oczu (ciekawość, radość, zaskoczenie, irytacja, smutek, senność i zawrót głowy); w trybie OpenAI model może dobrać ekspresję do wypowiedzi. Sterowanie symulatorem IMU pozwala sprawdzić przechylenie w lewo/prawo, zwykłe i mocne potrząśnięcie, podniesienie oraz odłożenie urządzenia. Mocne potrząśnięcie zachowuje kołysanie oczu, dodaje ich ruch po przeciwnych półokręgach z krótką zamianą miejsc i zostawia na chwilę oszołomioną minę.
- Sytuacyjne obrazki: kwiat po dotyku, komiksowe „HI HI HI” przy żarcie, nuty przy muzyce, news przy wiadomości, zzz i pobudka, fajerwerki, gwiazdki po mocnym potrząśnięciu, profesorski biret przy wyjaśnianiu i koperta przy pytaniu o pocztę. Efekty pozostawiają oczy widoczne.
- W trybie OpenAI można zapytać o aktualną pogodę. ISKRA poprosi o miejscowość, gdy jej nie podano, odczyta aktualne dane z wyszukanych źródeł i dobierze animację: słońce, chmury, wiatr, deszcz, burza, śnieg albo zmienne warunki.
- W trybie OpenAI można też zapytać głosem lub tekstem o bieżące wydarzenia z Polski albo ze świata. ISKRA pobierze źródła, oddzieli potwierdzony fakt od własnej opinii i może rzeczowo skrytykować decyzję lub jej skutki. Bez wyników wyszukiwania nie przedstawia aktualności jako faktów.
- Symulator Windows nie odczytuje fizycznych czujników. Docelowa Waveshare ESP32-C6-Touch-AMOLED-2.16 ma ekran 480×480, dotyk pojemnościowy CST9220 i 6-osiowy IMU QMI8658 (akcelerometr i żyroskop). W firmware zdarzenia dotyku i ruchu trzeba podłączyć do tych układów; obecne przyciski ruchu są demonstracją reakcji i przyszłego kontraktu zdarzeń.
- **OpenAI** konfiguruje się w Ustawieniach ISKRY: wklej klucz API i wybierz „Zapisz klucz”. Przeglądarka wysyła go wyłącznie do lokalnego serwera pod `127.0.0.1`; Windows szyfruje go przez DPAPI w pomijanym przez Git katalogu `.local-secrets`. Klucz nie jest zapisywany w `localStorage` ani repozytorium. Zapis jest dostępny dla tego konta Windows; na innym komputerze trzeba dodać klucz ponownie. Zmienna `$env:OPENAI_API_KEY` nadal działa jako opcjonalna konfiguracja środowiskowa. [Dokumentacja Microsoft: DPAPI w `ConvertFrom-SecureString`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.security/convertfrom-securestring?view=powershell-5.1).
- **Głos** domyślnie używa `marin`. Jeśli konto ma zatwierdzony własny głos do Realtime, ustaw jego ID przed startem serwera: `$env:ISKRA_REALTIME_VOICE_ID = "voice_…"`. Własny głos użyty w Realtime musi pochodzić z nagrania z wymaganym potwierdzeniem zgody. Głosy tworzone wyłącznie z opisu tekstowego działają w GPT-Live, ale nie są obsługiwane w używanym tutaj Realtime.
- Rzeczywista rozmowa wymaga dostępu do mikrofonu po naciśnięciu przycisku. Wpisywanie tekstu działa w sesji OpenAI bez otwierania mikrofonu.
- Automatyczne wiadomości wymagają osobnego włączenia i połączenia z OpenAI. W ustawieniach można wybrać 0, 1 lub 2 sprawdzenia dziennie oraz czas ważności tematu od 1 do 168 godzin. Samodzielne zaczepki generuje model AI; mają osobny przełącznik, ciszę nocną i limit.
- Hue, Samsung i Play są wyłącznie symulowane. Sterowanie rzeczywistymi urządzeniami i firmware Waveshare nie są częścią tej wersji.
- Koperta pocztowa jest na razie tylko reakcją ekranową. Symulator nie łączy się jeszcze z żadną skrzynką.

## Weryfikacja

```powershell
node --test tests
```

Testy są lokalne i nie wykonują rozliczanych zapytań API.
