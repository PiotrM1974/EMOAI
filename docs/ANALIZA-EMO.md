# Analiza referencji EMO dla symulatora ISKRY

## Cel użytkownika

Symulator ISKRY ma odtwarzać ekran EMO, a nie zewnętrzną obudowę robota. Docelowe urządzenie Waveshare będzie fizyczną obudową; symulator pokazuje wyłącznie zawartość jego ekranu 480 × 480. ISKRA ma pozostać nieruchoma: bez chodzenia, obracania, tańczenia ani sterowania ruchem. Rozmowa AI, zaczepki, komentarze do wiadomości oraz sterowanie Hue, Samsung TV i Play są funkcjami ISKRY; nie powinny zmieniać projektu twarzy.

## Materiały sprawdzone online

- [Film premierowy EMO, kanał EMOPET ROBOT](https://www.youtube.com/watch?v=abqUMxj-1WI), opublikowany 15 marca 2021 r., czas 3:50. Obejrzane klatki pokazują m.in. animowane turkusowe oczy, białą odmianę robota oraz ekran osadzony w jasnej, zaokrąglonej obudowie.
- [Oficjalna strona EMO / Living.AI](https://living.ai/emo/) opisuje ponad 1000 wyrazów twarzy i działań, silnik emocji, reakcje na dotyk i głos, kamerę, mikrofony oraz styl fioletowo‑indygo.
- [Oficjalna lista komend głosowych](https://living.ai/voice-commands-english/) grupuje reakcje m.in. w kategorie: powitania, spotkanie, podstawowe zachowanie, sen, pogoda, światło, alarm, gry i wiadomości.
- W ogłoszeniu [aktualizacji 3.1.0 Living.AI](https://forums.living.ai/t/firmware-update-3-1-0-emo-becomes-a-news-anchor/15619) producent podaje, że EMO może sam rozpocząć rozmowę, gdy zobaczy użytkownika, i może prowadzić wiadomości; prawdziwe wiadomości są dostępne po angielsku, a źródło „EMO World” obsługuje więcej języków.
- [Oficjalne wsparcie Living.AI](https://living.ai/support/) udostępnia materiały i przewodniki użytkownika.
- W [odpowiedzi społeczności Living.AI o SDK](https://forums.living.ai/t/about-emo-sdk-and-open-source/4623) napisano, że pełny kod/SDK EMO nie jest udostępniony. Nie znaleziono publicznych plików źródłowych jego Emotion Engine ani pełnego pakietu animacji.

## Wnioski wizualne z podanego filmu

1. Symulator renderuje samą kwadratową powierzchnię ekranu. Nie dodaje obudowy, słuchawek, kamery ani nóg, ponieważ będą częścią prawdziwego urządzenia.
2. Referencyjna wersja robota w filmie ma jasną obudowę, ale ekran pozostaje czarny. Do ISKRY przenosimy tylko treść ekranu, nie kolor obudowy.
3. Na ekranie dominują turkusowe/cyjanowe oczy, proste, świetlne i zmieniające kształt; zwykła buźka z ustami nie jest domyślną twarzą.
4. Charakter animacji wynika głównie z kształtu i położenia oczu, mrugania, spojrzenia, ikon oraz kontekstu reakcji. Ruch korpusu jest poza zakresem.

## Wymagania dla twarzy i zachowania

| Sytuacja | Oczekiwana reakcja na ekranie | Ruch korpusu |
| --- | --- | --- |
| Czuwanie | Turkusowe oczy, nieregularne mruganie i krótkie spojrzenia | Żaden |
| Zawołanie / powitanie | Oczy otwierają się, zwracają ku rozmówcy, krótka reakcja powitalna | Żaden |
| Słuchanie | Wyraźne oczy nasłuchujące; bez pulsowania całym robotem | Żaden |
| Myślenie | Zmiana kształtu/pozycji oczu, krótka pauza | Żaden |
| Mówienie | Mimika reaguje na wypowiedź; nie dodawać stałego, obcego uśmiechu | Żaden |
| Dotyk | Krótka radosna lub zaskoczona reakcja | Żaden |
| Sen / pobudka | Zamknięte/uspokojone oczy i sekwencja wybudzenia | Żaden |
| Zdarzenie / opinia / news | Osobne ekspresje, które wspierają emocję, ale nie zasłaniają treści | Żaden |

## Zakres AI i urządzeń domowych

- Proaktywność ma wynikać z kontekstu: powitanie po wykryciu obecności, krótkie zaczepki w dozwolonych godzinach oraz oddzielny komentarz do sprawdzonej wiadomości.
- Dla polskich wiadomości API ma dostarczyć sprawdzony fakt i źródła, a ISKRA ma wygłosić osobną opinię. Oficjalna funkcja EMO „Human World” jest opisana jako anglojęzyczna, więc polskie komentarze byłyby rozszerzeniem ISKRY.
- Oryginalny EMO reklamuje własne smart światło; bezpośrednie sterowanie Hue, telewizorem Samsung i dekoderem Play jest rozszerzeniem projektu ISKRY. Nie wymaga naśladowania oryginalnej animacji ruchu.

## Granica dokładności

Film premierowy i oficjalna dokumentacja pozwalają odtworzyć obudowę oraz wybrane widoczne reakcje. Producent podaje ponad 1000 animacji i działań, ale nie publikuje pełnego silnika, kodu ani bibliotek animacji. Z samych publicznych materiałów nie da się potwierdzić ani skopiować wszystkich reakcji 1:1. Dlatego nie należy opisywać obecnego zestawu CSS jako pełnej kopii Emotion Engine. Do ścisłego odtworzenia konkretnych sekwencji potrzebna jest klatka/odcinek referencyjny dla każdej z nich; to można ręcznie animować i porównywać w symulatorze.

## Wymagania wynikające z rozmowy

- Sam ekran 480 × 480, bez rysowania robota lub obudowy.
- Mimika działa wyłącznie w obrębie ekranu; urządzenie i jego obudowa pozostają fizyczne oraz nieruchome.
- Docelowa plansza twarzy musi mieścić się w 480 × 480 pikselach Waveshare; kontrolki desktopowe należą tylko do symulatora.
- Nowe emocje AI powinny mapować się na nazwane animacje twarzy, zamiast generować za każdym razem przypadkową grafikę.

