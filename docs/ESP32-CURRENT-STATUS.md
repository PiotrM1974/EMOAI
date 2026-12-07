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

**Najnowszy pakiet wgrano JTAG po zgodzie użytkownika 2026-12-07; trzy obrazy zweryfikowano hashami.** Użytkownik później potwierdził, że połączenie działa. Natywne wiadomości są w źródle i pakiecie firmware, ale pobranie newsów z urządzenia nie zostało osobno potwierdzone. Szczegóły źródeł, limitów i weryfikacji: [wiadomości PL/WORLD/WARSAW/ALL, korekta transportu i pomiary mikrofonu](ESP32-NEWS-MICROPHONE.md). Build 0x1b2d30 B, 36 testów Node, 36 asercji constexpr i 3 rzeczywiste fixture RSS PASS. Wzmocnienie i VAD mikrofonu niezmienione; dodano beznagranową diagnostykę w autoryzowanych oknach. Bieżący deployment-manifest opisuje wersję wgraną przed najnowszym pakietem wiadomości.

**Niewgrana korekta po regresji:** przywrócono poll wysyłki do 500 ms, dodano TCP_NODELAY, zachowano socket send timeout 250 ms i priorytet WS 7, a oczekiwanie na blokadę TX zwiększono do 10000 ms. Dodano czytelniejszy status oczekiwania na ponowienie API. Wymaga nowej zgody na JTAG. Testować kilka nowych sesji KEY — pierwsza poprzednio przechodziła, dopiero kolejne ujawniły regresję. Na urządzeniu nadal poprzednia wersja z poll=100 ms.

**Historyczny wynik: transport nadal wymaga długiej próby.** Po pierwszej udanej rozmowie wcześniejsza wersja dwukrotnie zerwała kolejne sesje z `transport_poll_write(0)` po około 103 ms przy wysyłaniu mikrofonu. Nowszy log pojedynczej sesji zakończył się bez błędu, ale nie potwierdza stabilności wielogodzinnej. Natywne narzędzie newsów dodano później; jego odpowiedź głosowa i pobieranie z urządzenia nadal wymagają osobnego potwierdzenia.

**Najnowszy test po poprawce transportu i głosu:** użytkownik potwierdził „już było dobrze”. Log pokazuje odpowiedzi audio po pogodzie, kontynuację po trzecim narzędziu, sesję KEY około 96,5 s zakończoną zwyczajnie po ciszy, bez wpisów błędu PING/PONG w tej próbie. Utrwalono pięć zakończeń z audio, odczyt miał krótką przerwę. Nie deklarować dziesięciu tur ani długotrwałej stabilności. Szczegóły w ESP32-RESPONSE-TRANSPORT-FIX.md. Opisane niżej niepowodzenia dotyczą poprzedniej wersji i pozostają historią diagnostyki.

Wgrano **JTAG po osobnej zgodzie 2026-12-07** [pakiet poprawki głosu po narzędziach i transportu](ESP32-RESPONSE-TRANSPORT-FIX.md): do czterech kontynuacji narzędzi, potem jedna próba odpowiedzi audio bez narzędzi, osobny limit pogody; ograniczenie blokującego zapisu TLS i wyższy priorytet WebSocket. Testy nowej polityki i kompilacja przechodzą. Log startu potwierdza ustawienie timeoutu socketu 250 ms, priorytet WebSocket 7 i gotowość API po około 7,1 s. Błędy z ostatniego testu sprzętowego pozostają niepotwierdzone jako naprawione do czasu powtórzenia dłuższej rozmowy i pogody. deployment-manifest.json opisuje nowo wgraną wersję.

Użytkownik w najnowszym teście nie zauważył ucinania mowy, ale dwie pierwsze prośby o pogodę pokazały jedynie ikonę; dopiero trzecia dała głos. Log potwierdza trzy wyniki pogody i pierwsze zalogowane PCM po trzecim. To osobny niezaliczony test kontynuacji odpowiedzi po narzędziu, niezależny od późniejszych błędów transportu.

Najnowsza runda [testów 2026-12-07](ESP32-TESTS-2026-12-07.md): 35 testów Node oraz 23 asercje constexpr PASS, w tym dodany test 100 tur. **Test rozmowy na urządzeniu FAIL**: odtworzono timeouty blokady TX dla PING i PONG oraz zamknięcie sesji po około 101 s od KEY, bez zarejestrowanego rozłączenia Wi-Fi. Nie uznawać poprawki Wi-Fi za naprawę transportu API. W tej rundzie nie wgrywano firmware.

Poprawka po kolejnym zgłoszeniu użytkownika (**wgrana JTAG 2026-12-07 po zgodzie „zgadzam się”**): kontrolowane ponawianie Wi-Fi po 2/4/8/16/30 s, bez limitu prób; sprawdzanie wyniku `esp_wifi_connect`, obsługa utraty IP i 60-sekundowy limit próby połączenia/oczekiwania DHCP. Po limicie rozłączenie i następna próba bez kasowania ustawień. Poprzedni kod ignorował wynik ponownego łączenia. To wykryta luka, nie potwierdzona przyczyna konkretnego zerwania hotspotu. Odczyt konsoli przez 25 s nie dostarczył nowych wpisów. Po wgraniu sprawdzono hash wszystkich trzech obrazów. Log nowego startu: pierwsza próba Wi-Fi ESP_OK, DHCP gotowe po około 4,2 s, sesja API gotowa po około 7,1 s. Użytkownik potwierdził płynniejsze oczy oraz automatyczny powrót do AI gotowa po wyłączeniu hotspotu na około 15 s. Log potwierdza rozłączenie przy uptime 79,613 s, próby z odstępami 2/4/8 s, DHCP przy 99,650 s i gotową sesję API przy 112,192 s: około 32,6 s od wykrytego rozłączenia, bez restartu i ponownej konfiguracji. To jeden potwierdzony test odzyskania sieci, nie dowód długotrwałej stabilności.

W tym samym wgranym pakiecie rozglądanie i mruganie bezczynnych oczu korzysta z okresu 33 ms zamiast 66 ms. Pomiędzy ruchami pozostaje oszczędniejszy okres 66 ms. Dotychczas `active()` rozpoznawało tylko zadaną ekspresję, więc autonomiczne ruchy były traktowane jako bezruch. Jest już interpolacja smoothstep; nie zmieniono czasu ruchu ani prędkości zawrotów głowy. Okres timera nie gwarantuje zmierzonej liczby klatek ekranu, szczególnie podczas odtwarzania dźwięku.

Błąd PONG/TX lock pozostaje osobną, **nierozwiązaną** usterką. Poprawka Wi-Fi nie jest dowodem jego usunięcia. Prywatny deployment-manifest.json został odtworzony dla aktualnie wgranego pakietu; nie publikować go ani kopii Flash i logów sieciowych.

Weryfikacja przygotowanego pakietu: pełna kompilacja ESP-IDF zakończona kodem 0; aplikacja 0x1af920 bajtów, 76% partycji aplikacji wolne. Testy constexpr odzyskiwania Wi-Fi (odrzucenie próby, brak zdarzenia/DHCP, długotrwały brak sieci, reset opóźnienia po sukcesie) i wcześniejsze testy constexpr przeszły. 35 testów Node przeszło. Nie jest to potwierdzenie płynności ani ponownego łączenia na sprzęcie.

Nowy pakiet: [komplet efektów i oszczędzanie energii](ESP32-EFFECTS-ENERGY.md) oraz [zaakceptowany profil głosu](ESP32-VOICE-STYLE.md). **Historyczna wersja wgrana i zweryfikowana przez JTAG 2026-12-07 po osobnej zgodzie**; zawiera 17 dodatkowych efektów, narzędzie AI, kwiat przy głaskaniu, optymalizacje i zaczepki 15–30 minut. W tamtej wersji nie było jeszcze natywnego narzędzia newsów; dodano je w późniejszym pakiecie opisanym w ESP32-NEWS-MICROPHONE.md.

Po potwierdzeniu nowych efektów log wykazał timeout blokady WebSocket podczas obsługi PONG, zakończony przerwaniem sesji. W tej sesji odnotowano także chwilową utratę hotspotu (beacon timeout). Nie uznawać rozmowy za długotrwale stabilną; potrzebne osobne odtworzenie i naprawa obsługi połączenia. Nie zmieniać gotowej grafiki w celu naprawiania transportu.

Brak pełnego AEC, rozpoznawania osób, trwałej pamięci rozmów, aktualnych wiadomości/poczty i integracji Hue/Samsung/Play. NVS tej wersji nie jest szyfrowane. Nie ma twardego miesięcznego limitu wydatków API. Nie deklarować idealnej kopii wszystkich animacji symulatora.

## Stan gazety — źródła przygotowane 2026-12-07

Po 2 minutach bezczynności, gdy urządzenie jest w stanie czuwania, ekran pokazuje lokalną animację czytania gazety. Oczy są zasłonięte i co około 14 s unoszą się nad gazetę, spoglądają w lewo i prawo, po czym chowają się. Aktywność kończy ten stan. Zmiana jest obecna w źródłach firmware i symulatora; nie była budowana ani wgrywana na płytkę. Bieżące firmware urządzenia pozostaje bez tej funkcji. Klucza API nie dodano do dokumentacji ani synchronizacji.

## Zasady kontynuacji

## Kompilacja po błędzie DLL — 2026-12-07

Standardowy toolchain GCC nie uruchamia się na Windows: `g++`, `gcc`, `objdump` i `gcc-ar` zgłaszają „nieprawidłową relokację biblioteki DLL systemu”, również z odizolowanym `PATH`. Nie zmieniano systemowych ustawień ani instalacji GCC. Pełny firmware ESP32-C6 udało się zbudować w osobnym katalogu istniejącym Espressif Clang 19.1.2 oraz ESP-IDF 5.5.2; obraz ma 0x1ae840 B, 76% partycji aplikacji pozostaje wolne. ESP-IDF ostrzega, że Clang jest eksperymentalny i nieoficjalnie wspierany. W wyłącznie tym buildzie osobno złagodzono kilka ostrzeżeń z zewnętrznych komponentów audio/LVGL; źródeł tych komponentów nie zmieniano. To potwierdza kompilację Clangiem, nie naprawę GCC ani gotowość obrazu do wgrania. Testów nie uruchamiano i niczego nie flashowano. Trwałe przywrócenie standardowego budowania wymaga naprawy lub ponownej instalacji toolchainu GCC.

Zmiana Wi-Fi: przytrzymanie fizycznego KEY przez 3 s uruchamia `ISKRA-SETUP`; skan QR prowadzi do `http://192.168.4.1`. W aktualnym źródle formularz zachowuje klucz API, gdy pole pozostaje puste. Klucz wpisuje się przy pierwszej konfiguracji albo tylko przy chęci jego zmiany. Ta poprawka formularza nie została zbudowana ani wgrana na urządzenie.

Po najnowszym wdrożeniu użytkownik potwierdził kwiatek i uśmiech przy głaskaniu. Zgłosił jednak zakończenie rozmowy po około czterech swoich wypowiedziach; log potwierdził ponowne wystąpienie błędu PONG/TX lock i automatyczny powrót połączenia po 30 s. Nie uznawać tej usterki za naprawioną ani mylić z limitem tur (takiego limitu nie ma). Szczegóły w ESP32-EFFECTS-ENERGY.md.

Przygotowywać i kompilować zmiany, ale **pytać przed każdym kolejnym wgrywaniem na urządzenie**. Odpowiedź „kontynuuj” zatwierdziła ostatni konkretny pakiet, nie wszystkie przyszłe wdrożenia. JTAG jest wymagany; wybierać sprzęt po zweryfikowanym serialu, nie numerze COM.

## Kompilacja GCC naprawiona — 2026-12-07

Po zgodzie użytkownika ponownie zainstalowano oficjalny toolchain RISC-V GCC 14.2.0 z lokalnego archiwum Espressif. Błąd Windows 623 nadal występuje przy uruchamianiu kompilatora wewnątrz ograniczonego procesu Codexa; kompilator działa poprawnie poza tym ograniczeniem. W `firmware/esp32c6/Build.ps1` poprawiono `IDF_TOOLS_PATH`, które musi wskazywać katalog bazowy `C:/Espressif`, nie podkatalog `tools`. Pierwszy pełny build wykrył też błąd `-Werror=misleading-indentation` w ograniczaniu ruchu oczu nad gazetą; warunki rozdzielono na osobne linie.

Weryfikacja po poprawkach: sprawdzenia kompilacyjne C++ PASS i pełny build ESP-IDF GCC PASS. `emoai.bin` ma 0x1b3770 B, partycja aplikacji 0x700000 B, wolne 0x54c890 B (76%). Pojawiają się ostrzeżenia z zależności Waveshare/LVGL i brak `ESP_IDF_VERSION` w środowisku, ale kompilacja kończy się kodem 0. To potwierdza kompilację, nie test działania na płytce. Niczego nie wgrywano; klucz API nie był odczytywany ani zmieniany.

Istnieją dwie zgodne pełne kopie Flash, prywatny manifest i logi. Nie publikować ich ani identyfikatorów urządzeń. Rzeczywistego przywracania całej kopii nie testowano. Weryfikacja zapisu Flash wymaga `esp verify_bank_hash`; generic `verify_image` z surowym offsetem Flash był błędny.

Synchronizacja obecnego etapu obejmuje źródła runtime’u, konfigurację budowania i dokumentację bez prywatnych identyfikatorów. Skrypty JTAG/odtwarzania i monitor z lokalnymi identyfikatorami pozostają poza tą aktualizacją po odrzuceniu ich publikacji przez automatyczną kontrolę. **Przed użyciem skryptów z repo sprawdzić ich aktualność i metodę weryfikacji; nie zakładać, że odpowiadają najnowszym lokalnym plikom.** Przy przenoszeniu na inny komputer trzeba osobno bezpiecznie przenieść prywatną kopię/manifest i aktualne skrypty urządzenia.

Budowanie: `firmware/esp32c6/Build.ps1`. Na obecnym komputerze Q: jest aliasem katalogu projektu, omijającym problem Unicode linkera. Oficjalne komponenty pobiera Fetch-Waveshare.ps1; źródła vendor i kompilacji są ignorowane. Testy constexpr obejmują bramkę mikrofonu, kolejne okna 10 s i strumieniowy PCM; mapowanie ikon ma static_assert przy kompilacji firmware’u.

Pamięć Flash: 16 MiB, obecnie NVS 24 KiB, PHY 4 KiB, program 7 MiB; 8,94 MiB nieprzypisane. Wolny Flash nie zastępuje RAM. Ostatni pakiet mimiki/ikon ma 1750720 B. Nie zwiększać buforów bez pomiarów minimalnej wolnej sterty i największego bloku podczas TLS/audio/pogody.
