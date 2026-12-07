# Wiadomości i diagnostyka mikrofonu — pakiet przygotowany 2026-12-07

**Wgrano przez JTAG po zgodzie użytkownika 2026-12-07; weryfikacja hash wszystkich trzech obrazów zakończona pomyślnie.** Rozruch audio i czujników potwierdzony; w logu pierwszego uruchomienia hotspot odrzucał próby (reason=201), więc uzyskanie DHCP i gotowość API nie są jeszcze potwierdzone. Obejmuje także kolejną korektę transportu: poll 500 ms, socket send 250 ms, priorytet WebSocket 7, TX lock 10000 ms, TCP_NODELAY i odliczanie do ponowienia API. Po wgraniu nowej wersji hotspot nadal odrzucał połączenie w pierwszych próbach; nie ma jeszcze potwierdzenia, czy jest to zachowanie hotspotu czy ustawień/sieci.

## Wiadomości

AI otrzymało natywne narzędzie `get_news`:

| Zakres | Źródło | Limit |
|---|---|---|
| PL | [Polsat News — Polska](https://www.polsatnews.pl/rss/polska.xml) | 3 wpisy |
| WORLD | [Polsat News — świat](https://www.polsatnews.pl/rss/swiat.xml) | 3 wpisy |
| WARSAW | [Wyborcza — Warszawa](https://rss.gazeta.pl/pub/rss/warszawa.xml) | 3 wpisy |
| ALL | Polska i świat, powyższe kanały | po 2 wpisy |

ESP32 samodzielnie pobiera publiczne RSS po HTTPS, bez dodatkowego klucza ani komputera pośredniczącego. Na komputerze zweryfikowano HTTP 200 wszystkich trzech adresów i ich aktualny format. Klucz OpenAI nie jest wysyłany do wydawców. Narzędzie nie jest pełną wyszukiwarką ani odczytem całych artykułów: przekazuje tytuły, krótkie fragmenty, źródła, linki, daty publikacji i czas pobrania. Dla każdej kategorii korzysta z jednego wydawcy; nie przedstawia tego jako kompletnego, wieloźródłowego obrazu wydarzeń.

AI ma podać źródło i datę, mówić własnymi słowami, nie dopowiadać szczegółów spoza materiału i oddzielać opinię od informacji. Treść RSS jest traktowana jako niezaufane dane, nie instrukcje. Nie czyta URL na głos bez prośby. Przy braku świeżych danych lub błędzie ma uczciwie o tym powiedzieć. Prawidłowy wynik pokazuje ikonę gazety; po narzędziu działa wspólna polityka końcowej odpowiedzi głosowej.

Ograniczenia i pamięć:

- Bez XML DOM: parser przetwarza strumień i przechowuje tylko ograniczone pola kilku wpisów. Obsługuje CDATA, encje, UTF-8 i ISO-8859-2 używane przez kanał Warszawy.
- Przyjmowane są daty do 48 h wstecz, z tolerancją przyszłości 15 min; daty niepoprawne są odrzucane. Dane z wczoraj nie są nazywane dzisiejszymi.
- Linki muszą należeć do wybranego wydawcy. Adresy artykułów ani obrazki nie są pobierane. Przekierowania HTTP wyłączone.
- Maksymalnie 96 KiB przeskanowanych danych na kanał, cel czasowy 22 s sprawdzany pomiędzy blokującymi operacjami. Operacje DNS/HTTP mogą przekroczyć ten czas; nie jest to twardy deadline.
- Pogoda i wiadomości nie uruchamiają swoich dodatkowych sesji HTTPS jednocześnie. JSON jest budowany po zwolnieniu klienta HTTPS. Wynik zwalniany po przekazaniu do AI; wynik starej sesji odrzucany.
- Brak trwałego archiwum, pobierania w tle ani nowego harmonogramu kosztów. Dodatkowy koszt AI to kontekst wyników i odpowiedź w dotychczasowym Realtime. RSS samo nie jest płatnym wywołaniem wyszukiwarki OpenAI.

## Mikrofon — sprawdzono kod, przygotowano pomiary

Ustawienia pozostają: żądane wzmocnienie 24 dB, do API pierwszy kanał PCM, VAD serwera 0.55, near_field, prefix 200 ms, cisza kończąca mowę 650 ms. Nie dokonano kalibracji sprzętowej ani podniesienia wzmocnienia. Wrapper kodeka nie propaguje wszystkich błędów zapisów rejestrów; sam getter nie dowodzi rzeczywistego wzmocnienia sprzętu.

Lokalny próg RMS 600 przez dwie ramki nie odcina przesyłania cichych próbek: służy wyłącznie wczesnemu przedłużeniu okna nasłuchu po wykryciu początku mowy. Upload nadal wymaga KEY lub kolejnego 10-sekundowego okna.

Zidentyfikowane ryzyko: zadanie mikrofonu odczytuje 20 ms i synchronicznie wysyła PCM. Domyślne DMA wejścia ma około 60 ms pojemności. Obserwowane opóźnienia sieci powyżej 100 ms mogą prowadzić do utraty próbek; nie jest to dowód, że każde „niedosłyszenie” ma tę przyczynę. Zmiana gain tego nie naprawi.

Nowa diagnostyka, tylko w autoryzowanym nasłuchu, raz na sekundę: RMS i szczyty obu kanałów, liczba próbek przy granicy zakresu, największa przerwa między odczytami i liczba przerw >60 ms. To wskaźnik opóźnień zadania, **nie bezpośredni licznik przepełnień DMA**. Logowany jest też lokalny początek mowy i początek/koniec VAD serwera. Nie zapisuje się PCM, transkrypcji ani poziomów rozmów w czuwaniu; nie wprowadzono wysyłania dźwięku otoczenia.

## Weryfikacja przed wgraniem

- 36 testów Node PASS, w tym schemat zakresów wiadomości i zgodność rozmiaru konfiguracji sesji (6907 B, limit 8192 B).
- Testy constexpr: poprzednie 27 asercji oraz 9 asercji parsera wiadomości PASS.
- `Verify-News-Feeds.py --compiler <zainstalowany g++>` pobrał trzy rzeczywiste RSS i wygenerował lokalne fixture, które skompilowano przeciw dokładnie temu parserowi: 3/3 PASS. Fixture zostają wyłącznie w ignorowanym build-native.
- Pełna kompilacja ESP-IDF PASS, aplikacja 0x1b2d30 B; 76% partycji aplikacji wolne. To nie jest miara dostępnego RAM.
- Przegląd kodu nie wykazał blokującej usterki. Test poziomów mikrofonu, szczytowej pamięci podczas ALL oraz wielokrotnych sesji KEY pozostaje do wykonania na sprzęcie po zgodzie.

## Test po zatwierdzonym wdrożeniu

1. KEY: wiadomości z Polski; kolejne pytanie o świat; następnie Warszawa. Każda odpowiedź powinna podać źródło i datę, a ekran gazetę.
2. „Podaj wiadomości z Polski i świata” sprawdza ALL oraz zapas RAM. Nie oczekiwać odczytu pełnych artykułów ani dowolnego tematycznego wyszukiwania.
3. „Jaka pogoda w Warszawie?” i „a jutro?” — głos i prawidłowe symbole po każdym pytaniu.
4. Kilka oddzielnych sesji KEY, między nimi cisza ponad 10 s; w każdej kilka wymian. Kontrolować poll_write, PING/PONG i automatyczny powrót API.
5. Normalna i cichsza mowa z typowej odległości, przy niezasłoniętym mikrofonie. Porównać RMS kanałów, clipping, opóźnienia odczytu oraz VAD; dopiero na tej podstawie zmieniać gain, kanał lub progi.
