# EMOAI na ESP32 — bieżący stan 2026-12-07

Kontynuować wyłącznie EMOAI dla Waveshare ESP32-C6-Touch-AMOLED-2.16. Nie rozwijać tu EMOAITAB ani Tamagochi. Ten dokument i ESP32-NATIVE-RUNTIME.md mają pierwszeństwo przed starszymi opisami samego szkieletu.

## Potwierdzone

- Natywny ESP-IDF 5.5.2, bezpośredni OpenAI Realtime TLS/WebSocket, bez pośredniczącego komputera po konfiguracji.
- Konfiguracja Wi-Fi/API przez dwa duże kody QR; połączenie z hotspotem iPhone (2,4 GHz).
- Głos działa: głośność 100 na polecenie użytkownika, włączenie wzmacniacza przez ALDO2. Stos głośnika zwiększony do 8192 B po odtworzonym przepełnieniu; obserwowany później zapas 3700 B.
- Gotowa pusta sesja API przed KEY, bez wysyłania mikrofonu. Pomiar od obsłużenia KEY do gotowości na mowę: 1 ms; nie obejmuje fizycznego naciśnięcia i debounce.
- Pełne nowe 10 sekund po każdej odpowiedzi w rozmowie rozpoczętej KEY. Zaczepki nie otwierają komend. Lokalna analiza otoczenia nie wysyła podsłuchanych rozmów.
- Duże delty audio są dekodowane małymi porcjami; wcześniejszy limit 32 KB ucinał odpowiedzi. Użytkownik potwierdził pełne odpowiedzi i kolejne pytanie bez KEY po tej poprawce.
- Pogoda Warszawa/Polska, Open-Meteo: aktualne warunki, dziś i jutro. Test HTTPS na płytce i odpowiedzi głosowe potwierdzone przez użytkownika.
- Po zgodzie na konkretny pakiet wgrano JTAG rozglądanie oczu, płynne/podwójne mruganie i ikony pogodowe z podpisami okresu/temperaturą. Użytkownik potwierdził ruch oczu oraz poprawne symbole i podpisy.

## Ważne ograniczenia

Nowy pakiet źródeł: [komplet efektów i oszczędzanie energii](ESP32-EFFECTS-ENERGY.md). **Przygotowany, niewgrany**; zawiera 17 dodatkowych efektów, sterowanie nimi przez AI, kwiat przy głaskaniu i optymalizacje. Nie przypisywać tych funkcji obecnemu firmware’owi urządzenia przed nową zgodą i weryfikacją. Audyt potwierdził brak natywnego narzędzia aktualnych wiadomości; ikona gazety tego nie zastępuje.

Po potwierdzeniu nowych efektów log wykazał timeout blokady WebSocket podczas obsługi PONG, zakończony przerwaniem sesji. W tej sesji odnotowano także chwilową utratę hotspotu (beacon timeout). Nie uznawać rozmowy za długotrwale stabilną; potrzebne osobne odtworzenie i naprawa obsługi połączenia. Nie zmieniać gotowej grafiki w celu naprawiania transportu.

Brak pełnego AEC, rozpoznawania osób, trwałej pamięci rozmów, aktualnych wiadomości/poczty i integracji Hue/Samsung/Play. NVS tej wersji nie jest szyfrowane. Nie ma twardego miesięcznego limitu wydatków API. Nie deklarować idealnej kopii wszystkich animacji symulatora.

## Zasady kontynuacji

Przygotowywać i kompilować zmiany, ale **pytać przed każdym kolejnym wgrywaniem na urządzenie**. Odpowiedź „kontynuuj” zatwierdziła ostatni konkretny pakiet, nie wszystkie przyszłe wdrożenia. JTAG jest wymagany; wybierać sprzęt po zweryfikowanym serialu, nie numerze COM.

Istnieją dwie zgodne pełne kopie Flash, prywatny manifest i logi. Nie publikować ich ani identyfikatorów urządzeń. Rzeczywistego przywracania całej kopii nie testowano. Weryfikacja zapisu Flash wymaga `esp verify_bank_hash`; generic `verify_image` z surowym offsetem Flash był błędny.

Synchronizacja obecnego etapu obejmuje źródła runtime’u, konfigurację budowania i dokumentację bez prywatnych identyfikatorów. Skrypty JTAG/odtwarzania i monitor z lokalnymi identyfikatorami pozostają poza tą aktualizacją po odrzuceniu ich publikacji przez automatyczną kontrolę. **Przed użyciem skryptów z repo sprawdzić ich aktualność i metodę weryfikacji; nie zakładać, że odpowiadają najnowszym lokalnym plikom.** Przy przenoszeniu na inny komputer trzeba osobno bezpiecznie przenieść prywatną kopię/manifest i aktualne skrypty urządzenia.

Budowanie: `firmware/esp32c6/Build.ps1`. Na obecnym komputerze Q: jest aliasem katalogu projektu, omijającym problem Unicode linkera. Oficjalne komponenty pobiera Fetch-Waveshare.ps1; źródła vendor i kompilacji są ignorowane. Testy constexpr obejmują bramkę mikrofonu, kolejne okna 10 s i strumieniowy PCM; mapowanie ikon ma static_assert przy kompilacji firmware’u.

Pamięć Flash: 16 MiB, obecnie NVS 24 KiB, PHY 4 KiB, program 7 MiB; 8,94 MiB nieprzypisane. Wolny Flash nie zastępuje RAM. Ostatni pakiet mimiki/ikon ma 1750720 B. Nie zwiększać buforów bez pomiarów minimalnej wolnej sterty i największego bloku podczas TLS/audio/pogody.
