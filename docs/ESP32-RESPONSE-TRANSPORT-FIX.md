# Poprawki głosu po narzędziach i transportu — 2026-12-07

Status: **wgrano JTAG 2026-12-07 po osobnej zgodzie „zgadzam się”**. Poprzedni test sprzętowy i zaobserwowane błędy: [raport](ESP32-TESTS-2026-12-07.md). Zapis trzech obrazów zweryfikowany hashami. Start potwierdził DHCP po około 3,8 s, ustawienie SO_SNDTIMEO 250 ms i priorytetu 7 oraz gotowość API po około 7,1 s. Testy rozmowy po wdrożeniu w toku.

## Odpowiedź głosowa po narzędziach

Poprzedni limit dwóch kontynuacji wspólnie obejmował pogodę i mimikę. Model mógł wykonać narzędzia i zakończyć turę bez głosu. Nowa `ResponsePolicy`:

- pozwala na maksymalnie cztery kontynuacje narzędzi;
- jeśli wciąż nie ma audio, żąda jeszcze jednej odpowiedzi z `tool_choice: none` i `output_modalities: [audio]`, zachowując osobowość, głos i kontekst sesji;
- jeśli ta próba także jest niema, pokazuje błąd zamiast udawać poprawne zakończenie odpowiedzi lub ponawiać bez końca;
- po świeżym wyniku pogody wymaga kontynuacji, nawet jeżeli wcześniej model powiedział tylko zapowiedź „sprawdzam”;
- zachowuje prawo do milczenia dla samodzielnych zaczepek oraz reguły KEY i 10 s;
- limit pobrań pogody wynosi osobno dwa na pytanie. Każde następne pytanie zeruje oba liczniki.

Wynik pogody i `response.done` mogą nadejść w dowolnej kolejności; wysłanie wyniku poprzedza kontynuację. Diagnostyka zapisuje nazwę narzędzia, obecność audio i numer kontynuacji, bez argumentów i treści rozmów.

Konfiguracja odpowiedzi bez narzędzi jest opisana w [oficjalnym API Realtime](https://developers.openai.com/api/reference/resources/realtime/client-events). Nie tworzymy lokalnej gotowej wypowiedzi pogodowej: treść nadal generuje AI.

## Transport

W lokalnym SDK timeout przekazany do wysłania WebSocket nie ograniczał czasu całego zapisu TLS. Zmieniono:

- własne uchwyty standardowego transportu SSL i WS przekazywane przez wspierane `ext_transport`; bez modyfikowania globalnego SDK ani komponentów dostawcy;
- `SO_SNDTIMEO` 250 ms ustawiane po zestawieniu połączenia. Handshake i odczyt zachowują dotychczasowe 10 s; weryfikacja certyfikatu pozostaje włączona;
- okres oczekiwania `poll_write` 100 ms oraz limit wiadomości wysyłanej 8192 B; konfiguracja sesji ma kontrolę rozmiaru podczas kompilacji;
- priorytet obsługi WebSocket 7, wyższy od przechwytywania mikrofonu (6), równy odtwarzaniu (7), aby kolejne porcje mikrofonu nie wypierały oczekującej obsługi sterującej;
- limit oczekiwania na blokadę TX zwiększony z 2 do 5 s, z uwzględnieniem kilku fragmentów dużej wiadomości; nie wyłączono PING/PONG;
- log wolnej wysyłki zawiera jedynie rozmiar, czas i wynik. Transport jest niszczony dopiero po zatrzymaniu klienta, a wrapper WS przed rodzicem TLS.

Timeout socketu dotyczy pojedynczego blokującego zapisu, nie jest gwarancją czasu rzeczywistego całej transmisji. To usunięcie zidentyfikowanych niekorzystnych warunków oraz dodatkowa diagnostyka, **nie dowód usunięcia błędu na sprzęcie**. Zbyt wolne łącze może teraz wcześniej zgłosić błąd wysyłki zamiast blokować ją przez wiele sekund. Potrzebny test długiej rozmowy i powrotu hotspotu.

Na innym komputerze przy istniejącym `sdkconfig` trzeba także ustawić `CONFIG_ESP_WS_CLIENT_TX_LOCK_TIMEOUT_MS=5000`; same defaults nie nadpisują zapisanych wartości. Nowa kompilacja ma static_assert wykrywający pozostawione 2000 ms. Nie publikować lokalnego sdkconfig ani manifestów urządzenia.

## Test odbiorczy po osobnej zgodzie na JTAG

Weryfikacja przed wdrożeniem: pełna kompilacja ESP-IDF zakończona kodem 0; aplikacja 0x1aff40 B, 76% partycji aplikacji wolne. 35 testów Node PASS, wcześniejsze 23 asercje constexpr PASS i cztery nowe scenariusze polityki odpowiedzi PASS. Kompilacja sprawdza też rozmiar konfiguracji sesji względem limitu wiadomości oraz konfigurację blokady TX. Po osobnej zgodzie zweryfikowano uruchomienie nowego transportu na sprzęcie; ocena dłuższej rozmowy i pogody pozostaje do wykonania.

1. Start na hotspocie: gotowość API, brak błędów konfiguracji timeoutu, mikrofon wyłączony przed KEY.
2. Przez KEY pogoda teraz, „a jutro?”, ponownie dziś: każda odpowiedź z głosem i właściwą ikoną.
3. Co najmniej 10 wymian przez kilka minut, kolejne pytania w 10 s; nie wciskać KEY ponownie.
4. Sprawdzić brak błędów PING/PONG, pełne audio, czas wolnych wysyłek i minimum RAM. Nie uznawać samego automatycznego powrotu po błędzie za stabilną rozmowę.
5. Milczenie przez ponad 10 s zamyka rozmowę; samodzielna zaczepka nie otwiera poleceń. Wyłączenie/włączenie hotspotu nadal automatycznie przywraca gotowość.
