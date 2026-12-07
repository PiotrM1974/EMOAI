# Pakiet mimiki i ikon pogody — wdrożony 2026-12-07

Użytkownik odpowiedział **„kontynuuj”** na bezpośrednie pytanie o zgodę na wgranie tego gotowego pakietu przez JTAG. Porównano rozmiary i SHA256 trzech obrazów z manifestem, ponownie sprawdzono kopie i serial EMOAI, wykonano zapis oraz trzy weryfikacje JTAG. Log potwierdza normalny start, lecz ocena wyglądu na fizycznym ekranie nadal oczekuje na użytkownika. Początkowo po restarcie Wi-Fi zwracało reason=201 (nie znaleziono zapisanej sieci); użytkownik został poproszony o ponowne udostępnienie hotspotu.

**Zasada na przyszłość pozostaje: przed kolejnym wgrywaniem zapytać o zgodę.** Ta zgoda dotyczyła tego przygotowanego pakietu, nie wszystkich późniejszych zmian.

Użytkownik potwierdził po wgraniu: **„Tak, oczy się rozglądają; hotspot włączony”**. Wi-Fi odzyskało adres z hotspotu; log odnotował również chwilowe zerwanie (reason=200, beacon timeout) i ponowne połączenie. Nie uznawać tej obserwacji za długi test stabilności sieci. Test ikon pogody nadal trwa.

Wynik testu ikon: użytkownik potwierdził **„Tak, symbole i podpisy są poprawne”** po pytaniach o bieżącą pogodę i jutro. Późniejszy log ujawnił osobny timeout blokady WebSocket przy PONG — odnotowano go w ESP32-CURRENT-STATUS.md jako nierozwiązany problem transportu, nie błąd grafiki.

## Zmiany do obejrzenia po zatwierdzeniu

- Bezczynne oczy rozglądają się płynnie: spojrzenia do 26 px w bok i 12 px pionowo, przejście 200–379 ms, zmiana celu co około 1,8–4,6 s. Drobne zmiany wysokości/szerokości i ruch o około 1 px zapobiegają całkowitemu zastygnięciu.
- Mrugnięcia mają fazę zamknięcia i otwarcia, zamiast skoku do zamkniętych oczu. Okazjonalne podwójne mrugnięcie.
- Rozglądanie działa tylko w lokalnym czuwaniu, po zakończeniu bieżącego wyrazu twarzy. Spojrzenia i emocje zadane przez AI mają pierwszeństwo. Podczas słuchania, myślenia i mówienia nie dodaje się losowego rozglądania.
- Pogoda otrzymuje własny symbol nad oczami: słońce/księżyc, chmury, deszcz, śnieg, mgła, burza; mocniejszy wiatr dodaje kreski wiatru. Opady poruszają się przy zewnętrznych bokach twarzy.
- Słońce nie włącza kropli ani śniegu. Mapowanie kodów WMO zawiera sprawdzenia kompilacyjne oddzielające te przypadki.
- Pod oczami pojawia się nazwa Warszawy, okres i temperatura. Dla prognozy dobowej wyświetlany jest zakres min–max. Symbol pozostaje około minuty.
- Narzędzie pogodowe przyjmuje `period: current/today/tomorrow`. AI ma wywoływać je także po pytaniu „a jutro?”, żeby grafika odpowiadała wypowiedzi, a nie poprzedniej prognozie.

## Co już potwierdzono na urządzeniu przed tym pakietem

- Działające Wi-Fi przez hotspot iPhone, bez pracowej sieci.
- Słyszalny głos przy głośności 100 i włączonym wzmacniaczu ALDO2. Po zwiększeniu stosu głośnika usunięto zaobserwowany restart; minimalny obserwowany zapas stosu w późniejszym logu wyniósł 3700 B.
- Szybki start gotowej sesji: 1 ms od obsłużenia KEY do gotowości na mowę; nie obejmuje czasu fizycznego naciśnięcia i debounce.
- Po poprawce dużych wiadomości audio użytkownik potwierdził dwie pełne wypowiedzi i kolejne pytanie bez KEY.
- Pobranie pogody na samej płytce: walidacja certyfikatu HTTPS, `Weather result prepared; valid=1`; użytkownik potwierdził pełną odpowiedź o pogodzie i kolejną o jutrze. W tej wersji nie było jeszcze ikon pogodowych.

## Warunki rozmowy pozostają

Po każdej odpowiedzi w rozmowie rozpoczętej fizycznym KEY otwiera się nowe pełne 10 s, liczone od opróżnienia dźwięku i marginesu DMA. Samodzielna zaczepka nie otwiera komend — użytkownik potwierdził to ponownie. Test constexpr obejmuje cztery kolejne odpowiedzi. Mikrofon otoczenia działa lokalnie; nie wysyła rozmów w czuwaniu.

## Sprawdzenie przed zatwierdzeniem

Wymagana zakończona kompilacja ostatnich źródeł oraz testy constexpr sesji, PCM i mapowania ikon. Nie traktować wcześniejszego obrazu z katalogu build jako aktualnego po nieudanej kompilacji. Po udanej kompilacji zapisać osobny manifest przygotowanego pakietu; nie nadpisywać dowodu ostatniego wdrożenia.

Wynik przygotowania: ostatnia kompilacja zakończona kodem 0; testy constexpr sesji i PCM przeszły, a sprawdzenia mapowania ikon zostały skompilowane. Obraz aplikacji: 1750720 B, około 1,67 MiB. Osobny `build-native/pending-release-manifest.json` identyfikuje gotowy obraz jako oczekujący na zgodę; `deployment-manifest.json` nadal opisuje poprzednie rzeczywiste wgranie. Nie wykonano testu wyglądu ani pomiaru RAM nowych ikon na urządzeniu.

Po zgodzie: sprawdzić prywatny manifest kopii i serial właściwego EMOAI, wgrać JTAG z weryfikacją, obejrzeć bezczynność przez co najmniej 30 s, porównać symbole aktualnej i jutrzejszej pogody oraz sprawdzić rozmowę i kilka kolejnych okien 10 s. Nie zmieniać urządzenia Tamagochi.

## Pamięć i zakres

Układ partycji pozostaje bez zmian. Dostępne 16 MiB Flash nie zastępuje ograniczonego RAM. Animacje są proceduralne; nie wymagają karty pamięci ani nowych bibliotek. Narzędzie pogodowe jest dla Warszawy, bez geolokalizacji użytkownika. Kolejne miasta, pełna mimika symulatora, Hue/TV i inne integracje pozostają osobnymi zadaniami.
