# Natywna ISKRA — integracja 2026-12-07

Plan bazowy: [ESP32-IMPLEMENTATION-PLAN.md](ESP32-IMPLEMENTATION-PLAN.md). Zakres: wyłącznie EMOAI na Waveshare ESP32-C6-Touch-AMOLED-2.16. Nie używać EMOAITAB ani urządzenia Tamagochi.

## Decyzje implementacyjne

- Bezpośredni WebSocket TLS do OpenAI Realtime, PCM mono 24 kHz. Bufory ograniczone: 16 KB wyjścia audio i maksymalnie 32 KB pojedynczego zdarzenia JSON. Brak zapisu nagrań do Flash i brak pośredniczącego komputera po konfiguracji.
- ESP-IDF 5.5.2, sterowniki z przypiętego oficjalnego przykładu Waveshare. Schemat potwierdza **KEY GPIO10, aktywny stan niski**. GPIO18 jest częścią obwodu PWR, nie używać go jako KEY. BOOT to GPIO9.
- Pierwsza konfiguracja i późniejsza zmiana sieci przez zabezpieczony WPA2 punkt `ISKRA-SETUP`. Losowe hasło zakodowane w dużym QR Wi-Fi; drugi QR otwiera formularz `http://192.168.4.1`. Długie przytrzymanie KEY (3 s) uruchamia konfigurację również po wcześniejszym zapisaniu ustawień. Formularz zachowuje zapisany klucz API, gdy pole klucza zostanie puste; klucz trzeba podać przy pierwszej konfiguracji albo tylko wtedy, gdy użytkownik chce go zmienić. Klucz nie jest odczytywany przez formularz ani wypisywany w logu. NVS tej wersji nie jest szyfrowane; dostęp fizyczny do Flash pozwala odzyskać klucz.
- Krótkie naciśnięcie KEY otwiera rozmowę; w aktywnej rozmowie ją przerywa. Przytrzymanie KEY przez 3 s uruchamia konfigurację. W pierwszej konfiguracji krótkie KEY przełącza formularz/podgląd oczu; nie otwiera API.
- Sterowniki audio i IMU inicjalizują się również bez klucza, dzięki czemu można testować lokalne bodźce. W trybie konfiguracji nie ma połączenia z OpenAI.
- Audio do API wyłącznie w autoryzowanym stanie komend, z kontrolą terminu także w zadaniu mikrofonu. `create_response=false` uniemożliwia automatyczną odpowiedź serwera na spóźniony VAD. Odpowiedź klient tworzy po `input_audio_buffer.committed`.
- Timer 10 s startuje po `response.done`, opróżnieniu kolejki PCM i zakończeniu oszacowanego bufora DMA z marginesem 200 ms. Kolejka odtwarzania stale podaje ciszę po danych, zamiast powtarzać ostatni bufor. Szybka odpowiedź użytkownika nie jest blokowana dodatkowym wyciszeniem 800 ms. Tłumienie 800 ms dotyczy powrotu do lokalnego czuwania.
- Zdarzenia otoczenia to opisy tekstowe, nigdy podsłuchana treść. Heurystyczna detekcja mowy może reagować na telewizor. Bez kamery nie ma widzenia osób ani pokoju.
- Samodzielne zaczepki: włączane w ustawieniach, maksymalnie 3 próby dziennie, odstępy 30 min lub 2 h po braku kontaktu; cisza 22:00–08:00 czasu Polski. Brak ustawionego czasu blokuje zaczepki. Długi brak kontaktu daje okazję po 30 min. Silny bodziec może wywołać pierwszą okazję wcześniej. Model może użyć `stay_silent`.
- Model zna oczy, osobowość i katalog 17 ekspresji. Narzędzie `set_face_expression` waliduje nazwę, natężenie, spojrzenie i czas. Lokalne odruchy pozostają natychmiastowe i nie tworzą gotowych wypowiedzi.

## Przegląd i testy

- Testy constexpr: debounce KEY, rozdzielenie krótkiego/długiego naciśnięcia, dokładna granica 10 s, kontynuacja rozpoczęta przed timeoutem, brak okna komend po zaczepce, cisza nocna i limity, walidacja tokenu przeciw wstrzyknięciu nagłówka, warunki zakończenia odtwarzania.
- Niezależny przegląd wskazał kolejność odczytu stanu bufora, pierwsze 800 ms okna oraz blokadę wysyłania WebSocket podczas odbioru audio. Poprawiono kolejność odczytów, pełne okno i włączono `CONFIG_ESP_WS_CLIENT_SEPARATE_TX_LOCK`. Zwiększono stos główny i mikrofonu do 8 KB.
- Kopia urządzenia: dwa zgodne odczyty 16 MB, lokalny manifest. `Deploy.ps1` sprawdza kopie, serial, rozmiary i układ obrazów; zapisuje tylko bootloader, tablicę partycji i aplikację, po czym weryfikuje je przez JTAG. Nie zmienia eFuse.
- Testy kompilacyjne nie zastępują odsłuchu, pomiaru RAM podczas TLS ani testów fałszywych reakcji na dźwięk. Status fizycznego wdrożenia należy uzupełnić po faktycznym odczycie logów.

## Potwierdzony pierwszy start sprzętowy

Pierwszy runtime zapisano przez JTAG, a trzy obrazy zweryfikowano `esp verify_bank_hash`. Ogólne `verify_image` nie nadaje się tutaj do surowych adresów Flash i zostało usunięte ze skryptów. JTAG CPU reset pozostawiał tryb ROM download; standardowy restart USB bez zapisu pamięci (`monitor.py --reset`) uruchomił Flash.

Log potwierdził: ESP-IDF 5.5.2, prawidłowy układ partycji, ekran, CST9220, LVGL, otwarcie ES8311/ES7210 przy 24 kHz, QMI8658 oraz DHCP punktu `ISKRA-SETUP` pod 192.168.4.1. Przed startem Wi-Fi wolny heap wyniósł 214140 B, rezerwa stosu głównego 5232 B. Bez panic w 45-sekundowym odczycie. Nie jest to jeszcze potwierdzenie jakości obrazu, odsłuchu ani rozmowy API. Prywatne logi pozostają w katalogu kopii urządzenia.

## Diagnostyka hotspotu i głosu

Hotspot iPhone połączył się po około 19 s od restartu; DHCP i późniejsza walidacja certyfikatu TLS zostały potwierdzone w logu. Nie wymagało to zmiany danych Wi-Fi. Dodano lokalny log numerycznej przyczyny rozłączenia, bez hasła ani klucza.

Użytkownik zgłosił brak dźwięku mimo napisu „Mówię…”, który jest ustawiany dopiero po odebraniu PCM z API. Schemat pokazuje ALDO2 → PA_CTRL wzmacniacza NS4150B; dotychczasowy kod nie włączał tej linii jawnie. Dodano `Axp2101_SetAldo2(1)` i na wyraźne polecenie użytkownika ustawiono głośność 100 zamiast 35. Domyślna krzywa kodeka mapuje 35 na -32,5 dB przed korektą wzmocnienia sprzętowego. Diagnostyka pierwszego bufora podaje tylko liczbę bajtów, szczyt amplitudy i wynik sterownika, bez treści rozmowy. Odsłuch po poprawce wymaga potwierdzenia użytkownika.

## Pozostałe ograniczenia

Poprawkę głośnika skompilowano i wgrano JTAG. Pierwszy test ujawnił przepełnienie stosu zadania głośnika (4096 B, w tym 2880 B buforów PCM). Zwiększono stos do 8192 B. Po kolejnym wdrożeniu sterownik przyjął PCM (wynik 0), zapas stosu wyniósł 4872 B przed logowaniem; użytkownik potwierdził słyszalny głos. Głośność 100 i jawne włączenie ALDO2 pozostają. Użytkownik zgłosił również przerwanie wypowiedzi przy odkładaniu — przyczyna nadal wymaga logu; ruch i dotyk same w sobie nie zamykają sesji.

## Skrócenie oczekiwania po KEY

Przygotowano pustą sesję Realtime w tle po połączeniu Wi-Fi i synchronizacji czasu. Stan gotowości transportu jest oddzielony od aktywnej rozmowy. W gotowości nie wysyła się mikrofonu ani response.create; KEY może od razu otworzyć bramkę komend. Po zakończeniu rozmowy nadal tworzy się nową pustą sesję. Po błędzie automatyczne ponowienie najwcześniej po 30 s; gotowe, nieużywane połączenie odświeżane po 55 minutach. Okno 10 s i blokada wysyłania po jego końcu pozostają. Przy zerwaniu sieci lub KEY zanim połączenie będzie gotowe oczekiwanie nadal jest możliwe. Pomiar „Command ready after ... ms” pozwala sprawdzić efekt na urządzeniu. Zmiana wymaga osobnego potwierdzenia wdrożenia i próby KEY.

## Dalsze testy i korekty 2026-12-07

- Użytkownik potwierdził szybki start i jedną poprawną pełną odpowiedź wraz z kolejnym pytaniem bez KEY. Log zmierzył 1 ms od obsłużenia KEY do gotowości przy przygotowanej sesji. To nie obejmuje fizycznego czasu naciśnięcia i debounce.
- Doprecyzowanie: pełne 10 s po **każdej** odpowiedzi, ale wyłącznie w rozmowie rozpoczętej KEY. Zaczepki nie otwierają komend. Test constexpr obejmuje cztery kolejne odpowiedzi i granice każdego okna.
- Nieregularne ucinanie zdiagnozowano jako przekroczenie limitu odbioru wiadomości JSON. Audio jest teraz dekodowane małymi porcjami bez kopiowania całej zakodowanej delty do cJSON i osobnego dużego bufora PCM. Test strumieniowego dekodera obejmuje 40000 znaków base64, podział próbek, padding i odrzucanie niepełnego PCM. Pełny test długiej rozmowy po tej zmianie jest nadal wymagany.
- Domyślna pogoda: **Warszawa, Polska**, potwierdzone przez użytkownika. Dodano narzędzie `get_weather_warsaw` z bezpośrednim HTTPS do Open-Meteo, warunkami bieżącymi i dwiema prognozami dobowymi, jawnymi jednostkami i czasem danych. Brak lokalizowania osoby. Praca w osobnym zadaniu zachowuje obsługę KEY; po anulowaniu stare wyniki nie trafiają do nowej rozmowy. Błędy i dane starsze niż 2 h nie są przedstawiane jako aktualna pogoda. Zapytanie z komputera dało HTTP 200 / 948 B; test TLS i odpowiedzi na płytce pozostaje odrębny. Głos formułuje AI na podstawie wyniku narzędzia.
- Życzenie pełnego wykorzystania pamięci: wykorzystywać dostępne zasoby, lecz zachować zapas RAM na TLS/audio. Nie traktować wolnego Flash jako zastępstwa RAM. Tablica partycji nadal ma NVS 24 KiB, PHY 4 KiB i aplikację 7 MiB; 8,94 MiB pozostaje nieprzypisane, a nie zajęte fikcyjnymi plikami. Ewentualny nowy podział wymaga zachowania NVS i ścieżki przywracania.

## Pozostałe funkcje

Wersję z przygotowaniem sesji skompilowano i wgrano JTAG z weryfikacją. Log startu: DHCP po 4788 ms, rozpoczęcie połączenia w tle po 4799 ms, sesja gotowa po 7195 ms. W gotowości bramka wysyłania mikrofonu pozostaje zamknięta. Późniejszy pomiar KEY wyniósł 1 ms; dalsza diagnostyka ucinania wykazała przekroczenie limitu odbioru audio, opisane wyżej.

Nie wdrożono jeszcze Hue, Samsung/Play, poczty, aktualnych wiadomości ani pełnego katalogu dodatkowych animacji z symulatora. Narzędzie pogodowe dla Warszawy dodano w tej sesji; wynik testu sprzętowego opisano wyżej. Prompt zabrania modelowi twierdzenia, że wykonał te operacje. Brak trwałej pamięci rozmów pomiędzy sesjami, rozpoznawania osób i pełnego AEC. Stosowany jest pierwszy kanał mikrofonowy; dwumikrofonowe przetwarzanie wymaga kalibracji. Domyślny głos to `marin`, nie sklonowany głos użytkownika. Nie ma jeszcze twardego miesięcznego limitu wydatków API. Ograniczenie tokenów odpowiedzi i liczby zaczepek nie zastępuje limitów konta.

## Źródła

- [Oficjalny schemat Waveshare](https://files.waveshare.com/wiki/ESP32-C6-Touch-AMOLED-2.16/ESP32-C6-Touch-AMOLED-2.16-Schematic.pdf), strona 1, sekcja KEYS: sprawdzono wizualnie GPIO10 i obwód GPIO18.
- [Oficjalny przykład](https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16/tree/294543798f1a44e2f2c4d2976522323f2beee11d): 07_Audio_Test, 02_I2C_QMI8658 i 09_LVGL_V9_Test.
- [OpenAI Realtime — zdarzenia klienta](https://developers.openai.com/api/reference/resources/realtime/client-events) i [rozmowy](https://developers.openai.com/api/docs/guides/realtime-conversations): format sesji GA i PCM24k.
