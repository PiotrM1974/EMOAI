# Sesja głosowa ESP32

## Aktualizacja 2026-12-07 — obowiązuje zamiast starszego opisu poniżej

Fizyczny KEY rozpoczyna przyjmowanie poleceń. Po zakończeniu odtwarzania odpowiedzi przez głośnik urządzenie czeka 10 sekund na rozpoczęcie następnej wypowiedzi. Samo `response.done` nie rozpoczyna tego czasu: lokalny bufor audio i tor wyjściowy muszą zakończyć odtwarzanie. Mowa rozpoczęta przed upływem okna kontynuuje sesję; po następnej odpowiedzi powstaje nowe okno.

Po upływie okna urządzenie zamyka bramkę komend i wysyłanie audio do API. Mikrofon nadal służy do lokalnego wykrywania zdarzeń otoczenia. Nie oznacza to transkrypcji ani wysyłania nagrań z czuwania. Następne bezpośrednie polecenie wymaga fizycznego przycisku.

- Nagły hałas może natychmiast wywołać lokalną mimikę strachu i dać AI okazję do komentarza.
- Dłuższa aktywność podobna do mowy może dać AI okazję do pytania. Detektor nie zna treści, liczby osób ani źródła dźwięku; telewizor może powodować fałszywe zdarzenia.
- Do modelu trafia tekstowy opis zdarzenia. AI tworzy wypowiedź lub wybiera ciszę. Lokalnie zapisane zdania nie zastępują odpowiedzi modelu.
- Samodzielna zaczepka nie otwiera okna komend. Obowiązują cisza nocna, odstępy, limity oraz ograniczenie zaczepiania po braku kontaktu.
- Podczas własnego odtwarzania blokować detekcję otoczenia i wysyłanie mikrofonu; po odtwarzaniu uwzględnić wygaszenie echa.

W `firmware/esp32c6` powstaje natywny szkielet ESP-IDF z lokalną maszyną stanów, detektorem heurystycznym i oczami LVGL. Integracja przycisku, audio, Wi-Fi i OpenAI pozostaje do wykonania oraz testów na urządzeniu. Symulator WebRTC nie jest dowodem działania firmware’u. Plan: [ESP32-IMPLEMENTATION-PLAN.md](ESP32-IMPLEMENTATION-PLAN.md).

Numer GPIO KEY potwierdzić w oficjalnym schemacie i zastosować debounce. Wywołania maszyny stanów serializować w zadaniu aplikacji. Obsłużyć timeout, zerwane połączenie, anulowanie, brak audio i błąd narzędzia. Audio wolno wysyłać wyłącznie w aktywnym stanie przyjmowania komend.
