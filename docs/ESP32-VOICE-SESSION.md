# Sesja głosowa ESP32

## Zachowanie

Fizyczne naciśnięcie przycisku na Waveshare rozpoczyna sesję głosową ISKRY. Przycisk nie służy do przytrzymywania podczas mówienia. Realtime wykrywa koniec wypowiedzi, a aplikacja wysyła ją do AI. Po zakończeniu odpowiedzi mikrofon ma jeszcze 10 sekund na następną komendę. Początek kolejnej wypowiedzi zeruje odliczanie. Po 10 sekundach bez mowy aplikacja zamyka wejście mikrofonu i połączenie Realtime; następne nasłuchiwanie uruchamia dopiero kolejne naciśnięcie fizycznego przycisku.

Podczas generowania odpowiedzi wejście mikrofonu jest wyłączone, żeby ISKRA nie rozpoznawała własnego głosu. Włącza się ponownie po ukończeniu finalnej odpowiedzi, także po odpowiedzi z narzędziem. Przy anulowaniu odpowiedzi mikrofon wraca do nasłuchu bez rozpoczynania 10-sekundowego okna.

## Kontrakt firmware’u

- GPIO przycisku ma być odczytywane z programowym debounce; numer pinu ustalić po potwierdzeniu rewizji płytki i schematu.
- Zdarzenie `press` uruchamia jedną sesję nasłuchu. Nie utrzymywać połączenia Realtime, kiedy sesja jest zamknięta.
- Moduł głosowy ma udostępnić firmware’owi wywołanie start/stop sesji, niezależne od logiki GPIO. Dzięki temu wejście można sprawdzać w symulatorze, zanim będzie dostępna płytka.
- Zdarzenia Realtime `input_audio_buffer.speech_started` i `input_audio_buffer.speech_stopped` wyznaczają początek i koniec wypowiedzi. VAD automatycznie kończy bufor audio; klient tworzy odpowiedź po `speech_stopped`.
- Dopiero po finalnym `response.done` uruchomić limit 10 000 ms. W przypadku wypowiedzi w tym oknie anulować timer i po jej odpowiedzi zacząć nowe 10 sekund.
- Wygaśnięcie limitu zatrzymuje lokalny tor mikrofonu, zamyka połączenie i przechodzi do czuwania. Nie utrzymywać otwartego mikrofonu ani aktywnego API do następnego naciśnięcia.

## Aktualny stan repozytorium

Repo zawiera symulator i logikę klienta Realtime, ale nie zawiera jeszcze firmware’u ESP32 ani konfiguracji GPIO dla Waveshare ESP32-C6-Touch-AMOLED-2.16. Pin przycisku, sterownik mikrofonu/głośnika oraz szczegóły oszczędzania energii pozostają do potwierdzenia na docelowej rewizji sprzętu. Symulator służy do sprawdzania przebiegu rozmowy; jego ekranowy przycisk nie zastępuje obsługi fizycznego przycisku w firmware.

