# ISKRA — plan wdrożenia bez płytki

**Cel** — uruchomić na Windowsie symulator ISKRY z twarzą 480 × 480, rozmową po polsku, spontanicznymi komentarzami i symulacją sterowania domem. Wersja na Waveshare ma działać samodzielnie i łączyć się bezpośrednio z OpenAI oraz urządzeniami domowymi.

**Zakres** — ten dokument opisuje implementację. Aplikacja, firmware i połączenia z kontem OpenAI zostaną wykonane w osobnym etapie.

**Stan startowy** — katalog projektu zawiera dokumentację, a w Windows jest dostępny Node.js `v26.13.0`. Projekt symulatora powstaje w tym katalogu. Z projektu pieska można zaczerpnąć wiedzę o płytce, gdy zacznie się etap firmware.

## Jak będzie wyglądać wersja na teraz

- **Twarz** zajmuje logiczny obszar 480 × 480. Na grafitowej szybie są dwie bursztynowe plamki w kształcie kropli i małe animowane usta. Mruganie, ruch oczu i mimika wykorzystują stany, które później odtworzy ekran AMOLED. Pod twarzą można włączyć krótkie napisy. Na mniejszym oknie twarz skaluje się proporcjonalnie.
- **Przytrzymaj, aby mówić** działa myszą, dotykiem i spacją. Przycisk zastępuje fizyczny KEY. Obok jest pole tekstowe do testów bez mikrofonu. Kliknięcie twarzy symuluje dotyk. ISKRA pozostaje stacjonarnym towarzyszem biurkowym i nie ma symulacji przechyłu, chodzenia ani samodzielnej zmiany położenia. Inspiracją z podanego filmu EMO są ekspresyjna twarz, reagowanie na dotyk i głos, osobowość, spontaniczne zaczepki oraz drobne zabawne zachowania.
- **Panel symulatora** pokazuje status głosu, ustawienia charakteru i ciszy nocnej, dane użycia API oraz stan wirtualnego domu. Panel jest przeznaczony dla wersji Windows. Na urządzenie przechodzi twarz i menu mieszczące się na 480 × 480. Do pierwszego wydania wejdą też zegar i minutnik. Alarm, gry oraz pamięć preferencji na polecenie są kolejnym etapem funkcjonalnym.
- **Wirtualny salon** zawiera lampę Hue, telewizor Samsung oraz dekoder Play. Można zobaczyć zmianę jasności, głośności, wejścia HDMI lub kanału i zasymulować brak łączności z każdym urządzeniem.

## Dwa tryby uruchomienia

| Tryb | Dostępne funkcje |
| --- | --- |
| **Demo. Domyślne** | Twarz, scenariusze rozmowy po polsku, odzywki, przykładowe wiadomości oznaczone jako demonstracyjne, ustawienia i wirtualny salon. Działa bez klucza i internetu. |
| **OpenAI. Włączany świadomie** | Prawdziwy głos, wpisywanie pytania, aktualne wiadomości i dane użycia. Hue, Samsung i Play nadal są symulowane w wersji na teraz. |

## Konstrukcja aplikacji

- **Windows** — lokalna strona HTML/CSS/JavaScript na `http://127.0.0.1:4173`, uruchamiana przez już dostępny Node.js. Pierwsza wersja użyje wbudowanego `node:http`, `fetch`, `FormData` i `node:test` oraz API przeglądarki. Plan nie zakłada instalatora aplikacji ani dodatkowych pakietów npm.
- **Głos i tekst** — przeglądarka używa WebRTC do rozmowy z `gpt-realtime-2.1-mini`. Lokalny proces tworzy sesję przez `/v1/realtime/calls`, odczytując klucz z `OPENAI_API_KEY`. Po zestawieniu połączenia audio płynie między przeglądarką i OpenAI. Tekst wpisany w symulatorze trafia do tej samej sesji Realtime i pojawia się w napisach. Mikrofon może pozostać wyłączony. [OpenAI Realtime przez WebRTC](https://developers.openai.com/api/docs/guides/voice-webrtc?voice-api=realtime)
- **Wiadomości** — lokalna aplikacja używa Responses API z `web_search`. Zachowuje datę sprawdzenia, krótki opis faktu, osobną opinię i odnośniki do źródeł. Przechowuje ostatni wynik i nie powtarza tego samego tematu w kolejnych odzywkach. Po wygaśnięciu wpisu prezentuje jego datę lub czeka na świeży wynik. Po wcześniejszym włączeniu dźwięku może odczytać komentarz przez sesję Realtime z zamkniętym mikrofonem i wyłączonymi akcjami domowymi. [Wyszukiwanie i źródła w OpenAI API](https://developers.openai.com/api/docs/guides/tools-web-search)
- **Polityka zachowania** — logika zna stany `idle`, `listening`, `thinking`, `speaking`, `offline` i `muted`. Zegar i czujniki są dostarczane z zewnątrz, aby zachowanie dało się odtwarzać w testach. Po przeniesieniu na Waveshare ten sam zestaw scenariuszy uruchomimy dla implementacji w C++.
- **Klucz i rozliczenia** — tryb OpenAI startuje po świadomym włączeniu. Proces nasłuchuje wyłącznie na `127.0.0.1`, a jego trasy API sprawdzają pochodzenie lokalnego żądania. Klucz nie trafia do przeglądarki, repozytorium ani logów. Aplikacja nie przechowuje nagrań ani archiwum rozmów. Testy automatyczne używają odpowiedzi testowych i nie wykonują płatnych zapytań. [Przechowywanie kluczy API](https://help.openai.com/en/articles/5112595-best-practices-for-api-key-safety)

### Zachowanie, które da się przenieść

- Po świadomej aktywacji głosu przytrzymanie przycisku włącza wysyłanie mikrofonu, a puszczenie kończy turę. Naciśnięcie podczas odpowiedzi przerywa odtwarzanie. Utrata aktywności okna albo anulowanie dotyku zamyka wejście mikrofonu. [Obsługa push-to-talk w OpenAI](https://developers.openai.com/api/docs/guides/realtime-conversations#push-to-talk)
- W domyślnym profilu rozmowy robot jest ciekawski, lekko zaczepialski i krótko uzasadnia krytyczne oceny. Proponowane ustawienia startowe to do trzech samodzielnych odzywek dziennie, przerwa co najmniej 45 minut i cisza od 22.00 do 8.00 czasu `Europe/Warsaw`. W trybie demonstracyjnym panel pozwala przesunąć zegar i sprawdzić te reguły od razu.
- Spontaniczna odzywka czeka na gotowość robota i aktywne okno symulatora. Wyciszenie, komenda użytkownika lub odebranie uprawnienia do dźwięku może ją anulować. Odzywki i przegląd wiadomości mają osobne przełączniki. Proponowany limit automatycznych odświeżeń wiadomości to dwa dziennie po włączeniu tej funkcji.
- Model może zgłosić tylko zdefiniowane akcje. Aplikacja sprawdza urządzenie i wartość oraz zwraca przyczynę błędu. Polecenia spontaniczne i wyniki wyszukiwania nie mają dostępu do akcji domowych. Identyfikator wywołania chroni przed ponownym wykonaniem tej samej komendy w ramach sesji.
- Dane użycia pokazują zużycie odnotowane przez klienta i stan ostatniej próby. Panel ma oznaczać wyliczenie kwoty jako szacunek. Źródłem rozliczenia pozostaje panel OpenAI dla osobnego projektu ISKRA.

## Mapa plików do implementacji

| Ścieżka w projekcie | Odpowiedzialność |
| --- | --- |
| `simulator/server.mjs` | Serwer lokalny, pliki interfejsu i trasy `GET /api/status`, `POST /api/realtime/session` oraz `POST /api/news`. |
| `simulator/openai.mjs` | Wywołania Realtime i Responses, limity długości żądań, klasyfikacja błędów oraz odczyt metadanych użycia. |
| `simulator/public/index.html`, `styles.css`, `app.mjs` | Podgląd 480 × 480, sterowanie, napisy, wirtualny salon i diagnostyka. |
| `simulator/public/conversation.mjs` | Sesja WebRTC, obsługa mikrofonu, przerwania i sygnalizacja stanu odtwarzania. |
| `simulator/public/behavior.mjs`, `home.mjs` | Reguły odzywek i wykonanie dozwolonych poleceń w wirtualnym salonie. |
| `contracts/iskra.json` | Identyfikatory stanów, domyślne ustawienia oraz opisy i parametry akcji domowych. |
| `tests/fixtures/iskra-scenarios.json`, `tests/*.test.mjs` | Dane wejściowe i oczekiwane wyniki scenariuszy oraz testy lokalne bez klucza. |
| `README.md` | Uruchomienie na Windowsie, zmiana trybu, obsługa klucza i polecenia weryfikacyjne. |

## Kontrakty i ustawienia startowe

### Sterowanie robotem

`contracts/iskra.json` jest wspólnym opisem stanów, scenariuszy i komend dla symulatora oraz późniejszego firmware. Przeglądarka pobiera go lokalnie. Oprogramowanie płytki zastosuje ten sam kontrakt we własnej implementacji C++.

| Interfejs | Ustalenie |
| --- | --- |
| Stan twarzy | `idle`, `listening`, `thinking`, `speaking`, `offline`, `muted`. Brak internetu nie blokuje animacji i zegara. Gdy połączenie nie działa, `offline` jest stanem informacyjnym, a aplikacja nadal przyjmuje lokalne gesty i polecenia. |
| Zdarzenia | Dotyk twarzy, początek i koniec przytrzymania, anulowanie, tekst użytkownika, początek i koniec odpowiedzi, błąd połączenia, zmiana wyciszenia i upłynięcie czasu. Utrata aktywności, `pointercancel` i puszczenie spacji podczas zamykania karty kończą nasłuch również bez zwykłego zdarzenia puszczenia przycisku. Robot jest stacjonarny. |
| Wejście mikrofonu | Przekazywanie mowy ma się rozpocząć po świadomej aktywacji i podczas przytrzymania. Puszczenie kończy turę. Anulowanie porzuca nagraną turę. Wyciszenie mikrofonu pozostawia pole tekstowe aktywne. Do jednej tury należy najwyżej jedno zatwierdzenie audio. |
| Dobór odpowiedzi | Domyślnie jedna lub dwie krótkie polskie wypowiedzi. Na pytanie użytkownika można odpowiedzieć szerzej. Komentarz do wiadomości przedstawia fakt z datą, następnie opinię z uzasadnieniem. ISKRA może krytykować decyzję lub pomysł bez obrażania rozmówcy. |
| Cisza i limity | `Europe/Warsaw`, cisza automatycznych odzywek od 22.00 włącznie do 8.00, maksymalnie trzy zaczepki w lokalnym dniu i 45 minut przerwy od poprzedniej. Licznik rośnie po rozpoczęciu odtwarzania. Ręczna rozmowa pozostaje dostępna w godzinach ciszy. |
| Ustawienia | Zapisuj lokalnie głośność, napisy, częstotliwość odzywek, ciszę nocną i stan ich przełączników. Po ponownym uruchomieniu tryb demo jest bezpiecznym domyślnym wejściem. Klucz ani historia rozmów nie należą do utrwalanych ustawień przeglądarki. |

Limity i godziny są proponowanymi ustawieniami pierwszego wydania. W demo akcja „Przesuń czas” pozwala sprawdzić granice bez czekania. Przy zmianie daty i czasu stan należy obliczać z bieżącego momentu, także po uśpieniu Windowsa.

### Polecenia domu

| Polecenie | Parametry i efekt w symulatorze |
| --- | --- |
| `hue_set` | `room=salon`, co najmniej jedno z pól `on` i `brightness`. Jasność to liczba całkowita od 1 do 100. Stan włączenia jest osobną właściwością. |
| `tv_set` | `device=samsung`, jedno z pól `power`, `volume` albo `input`. Głośność to liczba całkowita od 0 do 100, a wejście to `TV`, `HDMI1` lub `HDMI2`. |
| `play_set` | `device=play`, jedno z pól `power` albo `channel`. Numer kanału to liczba całkowita od 1 do 999. To zakres symulatora, który na sprzęcie zastąpi sprawdzony zakres konkretnego dekodera. |
| `cinema_scene` | Bez parametrów. Przy włączonej lampie ustawia 20% jasności, włącza telewizor i wybiera `HDMI1`. Każdy krok ma osobny wynik, a kanał dekodera jest zachowany. |

Wynik wykonania zawiera `ok`, `action`, `changes` i opcjonalne `error`. Stany błędów to `invalid_command`, `device_offline` i `not_allowed`. Przy częściowym powodzeniu lista `changes` zawiera wyłącznie kroki, które się udały. Automatyczna odzywka ani pobrana wiadomość nie może zainicjować akcji domowej. Polecenia z tej samej sesji są rozpoznawane po `call_id`, aby wznowienie transmisji nie powtórzyło już wykonanej akcji.

### Lokalne API i dane wiadomości

| Trasa | Żądanie i wynik |
| --- | --- |
| `GET /api/status` | Zwraca `apiConfigured`. Wartość mówi wyłącznie o obecności konfiguracji, bez walidacji klucza przez płatne żądanie. |
| `POST /api/realtime/session` | Przyjmuje ofertę `application/sdp`, zwraca odpowiedź SDP albo bezpieczny opis błędu. Model, głos, narzędzia i instrukcje są definiowane przez aplikację. |
| `POST /api/news` | Przyjmuje `{ region }` z `PL` albo `WORLD`. Zwraca `title`, `fact`, `opinion`, `checkedAt`, `topicKey`, `sources` i `usage`, jeśli są dostępne. |

Dla wiadomości użyj modelu `gpt-6.2-sol` z `web_search`. Za źródła uznawaj odnośniki z metadanych wyszukiwania i cytowań API. Gdy wynik nie ma żadnego prawidłowego źródła, aplikacja nie ogłasza nowej informacji. Zachowuj tylko potrzebne dane ostatniego tekstowego wyniku. Proponowana ważność do automatycznej odzywki to 12 godzin, dwa planowane odświeżenia w dzień po włączeniu funkcji, maksymalnie jedno naraz. Pierwsze otwarcie programu nie uruchamia zapytań do OpenAI. [Model GPT-6.2 Sol](https://developers.openai.com/api/docs/models/gpt-6.2-sol) · [Źródła w wynikach wyszukiwania](https://developers.openai.com/api/docs/guides/tools-web-search)

Nieprawidłowe wejście zwraca kontrolowany błąd 400, zbyt duże 413, brak konfiguracji 503 i przekroczenie czasu 504. Odróżnij 401 i 429 z OpenAI w komunikacie aplikacji, w tym brak kredytów, jeśli API zwraca taki kod. Nie ponawiaj automatycznie rozliczanego żądania, którego wyniku nie da się ustalić. Domyślnym ograniczeniem czasu jest 15 sekund dla zestawiania sesji i 45 sekund dla wiadomości. Użycie zbieraj raz na identyfikator odpowiedzi, jeśli API zwraca metadane. Brak danych pokaż jako „brak danych”, a przeliczoną kwotę jako szacunkową.

## Kolejność wdrożenia i punkty odbioru

- [ ] **Symulator i twarz.** Uruchamianie poleceniem `node simulator/server.mjs`. Zobaczyć twarz 480 × 480, sześć stanów, reakcję na dotyk oraz czytelne napisy. Sprawdzić tabulację, spację, utratę aktywności oraz obsługę przycisku myszą. ISKRA jest stacjonarna; nie oferuje sterowania przechyłem ani zmianą położenia. Inspiracja EMO dotyczy mimiki, osobowości, dotyku i spontanicznych mikroreakcji.
  - [ ] Utworzyć serwer z lokalnymi plikami oraz odczytem kontraktu. W teście sprawdzić stronę główną, status, brak publicznego nasłuchu i poprawne odpowiedzi dla nieznanych tras.
  - [ ] Zbudować twarz i panel. Pokazać zmianę mimiki, obraz w małym oknie, widoczny stan mikrofonu i tekstowy komunikat dla błędu. Dotyk wywołuje reakcję, a ruch głowy, chodzenie i zmiana położenia nie należą do interfejsu. Demo sprawdzić też przy zablokowanych żądaniach zewnętrznych. Klawisz spacji musi nadal pozwalać wpisywać tekst w polu rozmowy.
- [ ] **Charakter, zegar i minutnik.** Wprowadzić scenariusze testowe przed implementacją harmonogramu. Testy zegara ustawionego na 21.59, 22.00 i 8.00 sprawdzają ciszę nocną. Czwarta odzywka tego samego dnia nie następuje. Odzywka wyzwolona w trakcie rozmowy czeka albo przepada po zmianie warunków. Minutnik ustawiony na trzy minuty odlicza po zmianie widoku i sygnalizuje zakończenie dokładnie raz.
  - [ ] Dodać sprawdzenie przejścia przez północ w Warszawie, minimalnego odstępu 45 minut oraz powrotu po uśpieniu komputera. Stan obliczać z aktualnego czasu.
  - [ ] Dodać lokalne preferencje i przywrócenie ustawień domyślnych. Po uszkodzeniu lub ręcznej edycji zapisanych danych aplikacja startuje z bezpiecznymi ustawieniami.
- [ ] **Rozmowa i mikrofon.** Najpierw adapter demonstracyjny, później połączenie Realtime. Sprawdzić co najmniej pięć tur po polsku, jedno dopowiedzenie zależne od kontekstu, przerwanie odpowiedzi, odmowę dostępu do mikrofonu, zamknięcie okna podczas nadawania oraz odpowiedzi API 401, 429 i timeout. Wykonać próbę live z kluczem skonfigurowanym lokalnie, jeśli jest dostępny.
  - [ ] Użyć `input_text` do ręcznego pytania oraz instrukcji głosowej krótkiej odzywki. Weryfikować osobno, że tekst działa przy odmowie dostępu do mikrofonu.
  - [ ] Zweryfikować WebRTC przy dwóch następujących po sobie wywołaniach, przerwaniu odtwarzania przez naciśnięcie przycisku i zmianie trybu na demo. Opóźniona odpowiedź z poprzedniej sesji nie może zmienić stanu twarzy ani uruchomić narzędzia.
- [ ] **Wiadomości.** Najpierw test z danymi demonstracyjnymi, następnie zapytanie o aktualny temat z Polski i ze świata. Sprawdzić klikalne źródła, datę, różnicę między faktem a oceną, limit odświeżeń, brak ponownej odzywki o tym samym temacie i brak nowych twierdzeń po błędzie wyszukiwania.
  - [ ] Przetestować brak źródeł, wynik przeterminowany i równoczesne żądanie. Przy odczytywaniu komentarza mikrofon ma pozostać zamknięty. Na ekranie źródła pozostają dostępne również przy wyciszonym głośniku.
- [ ] **Wirtualny dom.** Zweryfikować scenę „wieczór filmowy”. Lampa otrzymuje 20% jasności, TV przełącza się na wejście przypisane dekoderowi, a aplikacja potwierdza tylko czynności zakończone sukcesem. Sprawdzić też błędną jasność, nieznane urządzenie, dekoder poza siecią i zduplikowane wywołanie.
  - [ ] Sprawdzić udaną zmianę kanału, częściowe wykonanie sceny przy niedostępnym TV i wynik `not_allowed` dla próby wywołania akcji z automatycznej odzywki. Przerwanie sesji po przyjęciu polecenia nie cofa działania już wykonanego.
- [ ] **Odbiór wersji Windows.** `node --test` ma przejść bez klucza, a ręczna próba sprawdzi przejście od mikrofonu do odpowiedzi, wiadomości i symulowanej sceny. Dostarczymy jedno polecenie uruchomienia i krótką instrukcję przełączenia trybu demo na OpenAI. Po nieudanej próbie live opiszemy przyczynę w odbiorze.
  - [ ] Uruchomić `node --test`, otworzyć aplikację z czystym profilem przeglądarki i przejść scenariusz demo od pierwszego startu do sceny filmowej. Sprawdzić brak błędów konsoli i brak połączeń do OpenAI w trybie demo.
  - [ ] W wykonanej próbie live zmierzyć czas od puszczenia przycisku do pierwszego dźwięku i sprawdzić panel zużycia po kilku turach. Podsumować wyniki jako potwierdzone lokalnie, potwierdzone z OpenAI albo oczekujące na płytkę.

## Przejście na nową płytkę

Po dostawie nowego Waveshare wdrożyć w ESP-IDF i LVGL stany twarzy, reguły odzywek, ustawienia oraz komendy opisane w kontrakcie. Wejście z przeglądarki zastąpić dotykiem, fizycznym KEY i IMU. Głos obsłużyć przez I²S i bezpośredni WebSocket do OpenAI, a wiadomości przez HTTPS. Wersja na Waveshare nie wymaga procesu Node.js działającego na komputerze. [OpenAI Realtime przez WebSocket](https://developers.openai.com/api/docs/guides/voice-websockets?voice-api=realtime)

Odbiór sprzętowy obejmie pomiar minimalnej wolnej pamięci i największego wolnego bloku podczas rozmowy z animacją, pomiar czasu do pierwszego dźwięku, powrót po zerwaniu Wi-Fi, odsłuch z głośnika oraz próby z konkretnymi modelami Hue, Samsung i Play. Na tym etapie zapadnie decyzja o ewentualnym nadajniku IR i wykorzystaniu microSD.

