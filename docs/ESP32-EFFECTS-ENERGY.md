# ESP32: komplet efektów i optymalizacja — wdrożony pakiet

Data: 2026-12-07. Wyłącznie EMOAI, Waveshare ESP32-C6-Touch-AMOLED-2.16.
**Wgrano przez JTAG 2026-12-07 po zgodzie „ok implementujmy razem z resztą poprawek”.** Zapis i sprawdzenie hash bootloadera, tabeli partycji i aplikacji zakończone poprawnie. Nowa pełna kopia 16 MiB została sprawdzona z układem przed zapisem; nie publikować jej ani logów zawierających identyfikatory sieci.

Test startu: audio i IMU gotowe, hotspot połączony, API gotowe. W logu wystąpiła samodzielna reakcja na lokalny bodziec, pierwsze PCM oddano do sterownika głośnika z wynikiem 0, po czym sesja prawidłowo się zamknęła bez otwierania komend. To potwierdza ścieżkę programową; nie zastępuje odsłuchu użytkownika. Głos i efekty wymagają oceny na urządzeniu. Zestaw 35 testów Node i natywne testy kompilowane przeszły. Znany wcześniejszy problem PONG nie jest uznany za rozwiązany na podstawie krótkiego startu.

Test użytkownika po wdrożeniu: **uśmiech i kwiatek przy przesunięciu palca potwierdzone**. Użytkownik zgłosił powrót do KEY po około czwartej swojej wypowiedzi. Log kolejnego monitorowania zawiera `Could not lock ws-client within 2000 timeout for PONG`, błędy wysyłania i zamknięcie sesji. Po około 30 s urządzenie odtworzyło gotowe połączenie. Nie ma limitu czterech tur w `Interaction`; nie usuwać bramki 10 s w celu maskowania błędu transportu. Na końcu obserwacji: proaktywność włączona, poza ciszą nocną, Wi-Fi/API gotowe, jedna samodzielna wypowiedź, czas do kolejnej okazji 823 s. Minimum sterty 54140 B, wolne w czuwaniu około 72,7 KB. To krótki pomiar, nie najgorszy możliwy przypadek.

Do dalszej diagnostyki: PONG w esp_websocket_client 1.8.0 nie uzyskał `tx_lock` w 2 s. Aplikacja używa osobnego TX lock i wysyła ramki mikrofonu co 20 ms z limitem pojedynczego wywołania 500 ms. Odbiór audio może czekać na pierścień głośnika. Sama inspekcja nie dowodzi, czy źródłem jest przeciążenie wysyłania, blokada TLS, czy opóźnienie hotspotu; nie nazywać żadnej z tych hipotez potwierdzoną przyczyną. Potrzebny pomiar czasu wysyłania i test wielu kolejnych tur. Nie wdrożono dodatkowej poprawki transportu.

## Wiadomości z Polski i świata

Powyższy opis braku aktualności jest historyczny i został zastąpiony natywnym narzędziem `get_news` w firmware ESP32. Urządzenie pobiera ograniczone nagłówki RSS przez HTTPS dla Polski, świata i Warszawy; nie ma pełnych artykułów ani wyszukiwarki dowolnych tematów. Szczegóły źródeł, filtrów i weryfikacji są w [ESP32-NEWS-MICROPHONE.md](ESP32-NEWS-MICROPHONE.md). Ikona gazety nadal nie oznacza dostępu do poczty.

## Audyt i uzupełnienie emotek

Na wcześniej wgranym urządzeniu kwiatka nie było: dotyk uruchamiał tylko uśmiech, bez rozpoznawania przesuwania palca. Brakowało wszystkich dziesięciu niepogodowych nakładek z kontraktu. Nowy `FaceEffects` rysuje je proceduralnie, bez bitmap, nowych bibliotek i karty pamięci.

| Efekt | Przygotowana realizacja |
|---|---|
| flower | Obracające się płatki, środek, łodyga i liść; delikatne kołysanie |
| laugh | Trzy oddzielne HI, malejące i unoszące się niezależnie, bez dymku |
| music | Trzy poruszające się nuty |
| news | Ikona gazety |
| sleep | Unoszące się Z/z/z |
| wake | Pulsujące promienie |
| celebrate | Trzy przesunięte w fazie wybuchy fajerwerków |
| stars | Pięć orbitujących gwiazdek |
| professor | Fioletowe profesorskie nakrycie głowy z chwostem |
| mail | Koperta |
| weather-sun | Słońce |
| weather-clouds | Chmury |
| weather-rain | Chmury i deszcz po bokach oczu |
| weather-wind | Chmury i oznaczenia wiatru |
| weather-storm | Deszcz, chmury i błyskawica |
| weather-snow | Chmury i płatki śniegu |
| weather-mixed | Demonstracja słońca, chmur, deszczu i wiatru |

`none` usuwa nakładkę efektu, nie aktywną pogodę. Demonstracyjne efekty pogody są oznaczone „Animacja / nie pomiar pogody”. Rzeczywista pogoda nadal używa zweryfikowanego wyniku Open-Meteo oraz właściwego okresu i temperatury. Zwykłe słońce nie włącza deszczu. Dostępne też księżyc i mgła dobierane z danych pogodowych. Krótki efekt twarzy może czasowo przykryć elementy sceny pogodowej; po zakończeniu efektu prawdziwa wizualizacja pogody wraca do widoku. Dotyk i gesty nie kasują już pobranego wyniku pogody.

Oczy: neutral, curious, happy, surprised, annoyed, sad, sleepy, dizzy, fear, skeptical, thinking, amused, embarrassed, disbelief, playful, bored, wink. Wcześniej trzy pary wyglądały identycznie: amused/happy, skeptical/annoyed i bored/sleepy; teraz różnią się geometrią lub ruchem. Dizzy zachowuje kołysanie, dodaje orbitę 20% szybszą od poprzedniego natywnego ruchu i kończy poziomym otrząśnięciem. Nie jest to dowód zgodności 1:1 z komercyjnym EMO.

## Reakcje i dostęp AI

- Kliknięcie i głaskanie: uśmiech + kwiat. Głaskanie wymaga przesuwania palca przez co najmniej 300 ms i sumy drogi 65 jednostek po osiach; nieruchomy dotyk nie jest głaskaniem. Powtórki ograniczone odstępem 1,8 s.
- Przechylenie w lewo/prawo: spojrzenie w stronę przechylenia.
- Potrząśnięcie: zaskoczenie; dwie mocne składowe przyspieszenia: zawrót głowy i gwiazdki, z ograniczeniem powtórek.
- Ruch i późniejsze uspokojenie: reakcja na możliwe podniesienie/odłożenie. IMU nie potwierdza pewnie kontaktu z podłożem. Orientację osi i progi trzeba sprawdzić na fizycznym egzemplarzu.
- Głośny dźwięk: strach. Aktywność podobna do mowy i długa bezczynność zachowują dotychczasowe zasady samodzielnych zaczepek, limitów i ciszy nocnej.
- Reakcje czujników nie zatrzymują strumienia głosu i nie otwierają mikrofonu komend.

AI otrzymuje `set_face_expression` i `set_face_effect` z zamkniętymi listami nazw, walidacją i czasem 500–8000 ms. Instrukcje podają zastosowania wszystkich efektów. Przed odpowiedzią po wypowiedzi użytkownika i przed zaczepką wysyłany jest stan mimiki, aktywności pogody oraz ostatni bodziec. Ostatni bodziec może być dawny; prompt mówi o tym wprost. Model dostaje informację o interfejsie, nie wzrok ani ludzką świadomość. Efekty lokalne działają bez oczekiwania na sieć, a słowa dobiera AI. Model może odmówić zaczepki przez `stay_silent`.

## Brak zaczepek — diagnoza i wybrana częstotliwość

Użytkownik wybrał **okazję do zaczepki co około 15–30 minut**. Poprzedni kod liczył rozpoczęcie próby, nawet `stay_silent` lub błąd sieci, jako jedną z zaledwie trzech dziennych wypowiedzi. Dodatkowo po długiej bezczynności ustawiał przerwę 2 h. To potwierdzony błąd logiki, ale nie dowód jedynej przyczyny na urządzeniu: pasywny odczyt USB przez 20 s nie zwrócił nowych logów pozwalających ustalić zapisane ustawienie proaktywności lub aktualną blokadę.

Nowa wersja liczy pierwsze audio zaczepki, raz na samodzielną sesję. Milczenie/błąd nie zużywa licznika. Kolejna próba po milczeniu najwcześniej za 15 min; po rozpoczęciu audio losowy odstęp 15–30 min. Pierwsza okazja z bezczynności po 15 min od kontaktu. Limit 56 wypowiedzi odpowiada maksymalnie jednej na 15 min w 14-godzinnym oknie dziennym; AI nadal może milczeć. Wciąż obowiązują: włączona opcja, cisza nocna 22–08, gotowe połączenie, brak rozmowy i brak odtwarzania. Nie wysyłamy próby do niegotowej sesji. Log diagnostyczny pokazuje ustawienie, ciszę nocną, Wi-Fi, gotowość, licznik i czas blokady, bez sekretów. Rzeczywista częstotliwość zależy też od decyzji AI i dostępności sieci. Licznik jest w RAM, nie przetrwa restartu.

## Optymalizacje szybkości i energii

- Pozostaje gotowa pusta sesja API przed KEY, bez wysyłania nagrań w czuwaniu.
- Wi-Fi bez usypiania modemu podczas rozmowy; po jej zamknięciu wraca `WIFI_PS_MIN_MODEM`. To kompromis między opóźnieniem audio a poborem w czuwaniu. Wymaga testu z hotspotem.
- Niezakłócone czuwanie: timer rysowania 66 ms zamiast 33 ms. Aktywne emocje i nakładki: 33 ms. To około połowy wywołań timera, **nie połowa zużycia energii całego urządzenia**.
- Ekran po 2 minutach bez interakcji przygasa do 35%; KEY, rozmowa, dotyk lub wykryty bodziec przywracają 100%. Dotyczy też zasilania USB; ekran nie jest całkowicie wyłączany.
- Pula 40 prostych obiektów i 3 etykiet, bez tworzenia/usuwania elementów w każdej klatce. Buforowanie stylów zapobiega wielokrotnemu odrysowywaniu niezmienionych kolorów, promieni i obrotów. Teksty stałe nie są alokowane co klatkę.
- Analiza otoczenia kończy się przed obliczeniami, gdy jest wyłączona, a suma energii próbek używa arytmetyki całkowitej zamiast kosztownych operacji double na każdej próbce.
- Log raz na minutę podaje wolną stertę, minimum od startu, jasność i tryb; bez transkrypcji i sekretów.

Nie wprowadzono deep sleep, wyłączania mikrofonu w czuwaniu ani eksperymentalnego odłączania wzmacniacza: mogłoby to wyłączyć wymagane reakcje lub opóźnić głos. Nie zmieniano ładowania, partycji ani eFuse. Bez baterii i pomiaru prądu nie ma wiarygodnej deklaracji mA, procentowej oszczędności ani godzin pracy. Znany wcześniejszy timeout PONG/WebSocket nie jest uznany za naprawiony przez tę optymalizację.

## Dopiski po audycie kodu — 2026-12-07

- Efekty twarzy są teraz czasową warstwą nad prawdziwą wizualizacją pogody. Jej stan i czas wygaśnięcia pozostają aktywne, więc efekt dotyku lub AI nie kasuje danych pogodowych.
- Przy braku sterty na roboczy parser newsów zadanie kończy się kontrolowanym błędem i pozwala aplikacji zwolnić moduł, zamiast pozostawiać oczekiwanie bez wyniku.
- Te poprawki są zmianami źródłowymi. Nie były wgrywane na urządzenie; potrzebują kompilacji i testu po osobnej zgodzie na flash.
- Stan długiego czuwania z gazetą został zaimplementowany w źródłach symulatora i firmware po zgodzie użytkownika. Po 2 minutach bezczynności ekran pokazuje gazetę zasłaniającą oczy; co 14 s oczy unoszą się, rozglądają i wracają za gazetę. Dotyk, KEY lub inne wykryte zdarzenie aktywności kończy ten stan. Animacja jest lokalna, nie korzysta z AI, mikrofonu ani sieci. Zmiany źródłowe nie były budowane ani wgrywane; urządzenie nadal ma poprzednią wersję. Osobna [makieta ekranu](ESP32-NEWSPAPER-PREVIEW.html) pozostaje podglądem projektu.

## Weryfikacja i test po zgodzie na wgranie

Testy natywne kompilowane: reguły KEY i kolejnych 10 s, opróżnianie audio, dekoder PCM, głaskanie (ruch/hold/jitter/cooldown) i mocne potrząśnięcie. Test Node sprawdza zgodność list efektów z kontraktem i narzędziami AI. To nie są testy obrazu na panelu ani pomiary energii. W zestawie testów symulatora poprawiono istniejącą asercję ignorującą wielkość litery na początku zdania; nie zmieniano działania symulatora.

Po zatwierdzeniu konkretnego pakietu i weryfikacji kopii/JTAG:

1. Sprawdzić kolejno każdy efekt z tabeli, prosząc AI o pokazanie nazwy efektu na 5 sekund; dla pogody odróżnić demonstrację od prawdziwego odczytu.
2. Sprawdzić wszystkie 17 emocji oczu i kierunki spojrzenia, powrót do rozglądania oraz brak starych nakładek.
3. Przesunąć palcem, przytrzymać nieruchomo, przechylić, podnieść/odłożyć i ostrożnie potrząsnąć; sprawdzić kwiat, orbitę i finał lewo–prawo.
4. Podczas pełnej odpowiedzi odłożyć urządzenie. Głos ma dojść do końca. Po każdej odpowiedzi w sesji KEY ma działać pełne 10 s; po zaczepce — brak komend.
5. Odczekać 2 minuty, ocenić przygaszenie i płynność czuwania; KEY ma szybko rozjaśnić ekran i uruchomić nasłuch.
6. Obserwować minimum sterty i stabilność przez dłuższą rozmowę, pogodę, efekty i utratę/powrót hotspotu. Nie deklarować gotowości produkcyjnej przed tym testem.
