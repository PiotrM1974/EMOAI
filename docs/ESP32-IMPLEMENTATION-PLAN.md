# EMOAI na fizycznym ESP32 — plan wdrożenia

Cel: natywny firmware Waveshare ESP32-C6-Touch-AMOLED-2.16 z mimiką, lokalną detekcją otoczenia i rozmową przez OpenAI. Użytkownik zatwierdził implementację, komponenty Waveshare oraz korzystanie z JTAG.

## Bezpieczeństwo urządzenia

- EMOAI: USB/base MAC 84:C7:BB:3D:7A:A0, ESP32-C6 rev 0.2, 16 MB Flash.
- Chronione Tamagochi: 84:C7:BB:3D:88:08. Nigdy nie wybierać urządzenia po samym numerze COM.
- OpenOCD zawsze z `adapter serial 84:C7:BB:3D:7A:A0`.
- Przed zapisem dwa pełne odczyty Flash przez JTAG, identyczne SHA-256, lokalny manifest i procedura przywracania. Kopie mogą zawierać dane prywatne i pozostają poza Git.
- Bez modyfikacji eFuse, Secure Boot i szyfrowania podczas pierwszego wdrożenia.

## Przyjęte zachowania

- Mikrofon w czuwaniu analizowany lokalnie: nagły hałas i aktywność podobna do mowy. Brak transkrypcji i wysyłania nagrania z czuwania do API.
- Rozmowę otwiera fizyczny KEY. Po faktycznym zakończeniu odtwarzania odpowiedzi: 10 s na rozpoczęcie następnej wypowiedzi. Potem ponownie czuwanie.
- Zaczepka po zdarzeniu nie otwiera przyjmowania komend. Treść zaczepki generuje AI; może też wybrać ciszę.
- Hałas wywołuje natychmiastową mimikę strachu; AI dostaje wyłącznie opis zdarzenia i może skomentować.
- Dłuższa aktywność podobna do mowy daje okazję do pytania AI, bez twierdzenia, że zna temat albo liczbę rozmówców.
- Ograniczenia: cisza nocna, odstęp między zaczepkami, limit dzienny, wydłużenie odstępu po braku kontaktu, tłumienie detekcji podczas własnego odtwarzania.
- Model zna ekranowe oczy, katalog emocji i gestów; polecenia mimiki waliduje firmware. Nie przypisujemy urządzeniu wzroku bez kamery.

## Etapy i weryfikacja

- [x] Dwie zgodne kopie i instrukcja odzyskania, weryfikacja ID urządzenia.
- [x] Przypięte źródła Waveshare, natywny szkielet ESP-IDF, kompilacja.
- [ ] Maszyna stanów komend/czuwania, progi i limity; testy hosta: hałas nie otwiera komend, mowa przed upływem 10 s kontynuuje turę, własny głos nie inicjuje zdarzeń.
- [ ] Oczy: katalog ekspresji, kierunek spojrzenia, mruganie i gesty, lokalne przejścia.
- [ ] Sterowniki audio, KEY, dotyk i IMU; lokalne wykrywanie zdarzeń, kalibracja na sprzęcie.
- [ ] Konfiguracja Wi-Fi/API bez sekretów w repo; połączenie TLS z OpenAI, tekstowe zdarzenia otoczenia, narzędzia mimiki i audio poleceń wyłącznie w otwartym oknie.
- [ ] Kompilacja całości, kontrola Flash/RAM, kontrola błędów sieci i odtwarzania.
- [ ] Wgranie przez JTAG po kopii; odczyt zwrotny, logi startu, potwierdzenie użytkownika dotyczące obrazu i audio.
- [ ] Dokumentacja rzeczywistego stanu, synchronizacja EMOAI bez kopii urządzenia i sekretów.

Źródła sprzętowe: https://docs.waveshare.com/ESP32-C6-Touch-AMOLED-2.16 oraz oficjalne repo https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16, rewizja 294543798f1a44e2f2c4d2976522323f2beee11d.

Weryfikacja końcowa musi odróżniać implementację od pomiarów sprzętowych. Detektor aktywności dźwiękowej nie gwarantuje odróżnienia ludzi od telewizora. Sam `response.done` nie dowodzi końca lokalnego odtwarzania audio.

## Potwierdzone 2026-12-07

- ESP-IDF 5.5.2: pełna kompilacja szkieletu zakończona kodem 0; `emoai.bin` ma 0x9ae70 bajtów (634480). Nie zawiera jeszcze działającej integracji OpenAI/audio/Wi-Fi.
- Testy constexpr `main/interaction_test.cpp`: PASS. Sprawdzają granicę 10 s przed okresowym tickiem, brak uprawnień komend po zaczepce, czas tłumienia echa, ciszę nocną, brak sieci i limity dzienne. Test granicy najpierw wykazał błąd; po poprawce przeszedł.
- Składnia skryptów PowerShell: PASS. Nie jest to dowód wykonanego odzyskania firmware’u.
- Dwa odczyty JTAG zakończone kodem 0: każdy 16777216 bajtów. SHA-256 obu: `ABB753F769BB352300EBC5DE7488F754FE8B4089B27ECE6F8B3B0B02A4ACCB14`. Lokalny manifest utworzony przez `Verify-Backup.ps1`; oba logi potwierdzają serial EMOAI. Kopie i manifest pozostają poza Git. Rzeczywiste przywracanie nie było wykonywane.
- Niczego nie wgrano. Nie wykonano pomiaru płynności, zużycia RAM podczas rozmowy ani kalibracji mikrofonu.
