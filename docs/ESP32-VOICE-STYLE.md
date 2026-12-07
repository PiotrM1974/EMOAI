# Głos ISKRY — zaakceptowany kierunek

2026-12-07: użytkownik odsłuchał kolejne warianty w OpenAI.fm i zaakceptował wdrożenie wraz z resztą przygotowanych poprawek.

- Baza: `marin`.
- Język: polski; żeński głos dorosłej kreskówkowej postaci.
- Cel: bardzo szybkie tempo, około 2× zwykłej rozmowy, wysoka i jasna barwa, psotny charakter, płynne łączenie słów, krótkie naturalne pauzy.
- Unikać metaliczności, sylabizowania, wymuszonej nosowości i teatralnych skoków tonu. Na prośbę użytkownika zwolnić.

To instrukcja dla modelu Realtime, nie suwak zmiany częstotliwości odtwarzania i nie wytrenowany custom voice. Nie zmieniono PCM 24 kHz ani zegara I2S. Tempo nie jest gwarantowane liczbowo. OpenAI.fm używa innej ścieżki generowania niż Realtime; zgodność z zaakceptowanym odsłuchem wymaga testu na głośniku urządzenia. Nie deklarować identycznego głosu ani jakości trybu głosowego ChatGPT na iPhonie.

Polecenie „ok implementujmy razem z resztą poprawek” zatwierdza wgranie tego konkretnego pakietu przez JTAG. Przed zapisem wykonywany jest pełny odczyt obecnego Flash i porównanie jego SHA z całą pamięcią układu przez `esp verify_bank_hash`. Drugi powolny odczyt zastąpiono tą weryfikacją; nie nazywać nowej kopii podwójnym odczytem. Starsze dwie zgodne kopie fabryczne pozostają zachowane. Kolejne niezwiązane wdrożenia ponownie wymagają zgody.
