# Wąski odczyt u32 +0xD8 — prototyp 0.5.6

## Wynik w EU5 — 27 września 2026

Źródła sprawdzone lokalnie: `build/reports/20260927-181635-326-window-visibility-A.json`, `20260927-181728-751-window-visibility-B.json` i `20260927-181808-746-window-visibility-C.json`. Wszystkie mają `Complete=true`, użyteczne migawki i powiązane identyfikatory faz. PID 17436, czas startu, baza modułu, SHA-256 EXE oraz adresy, klasy i rodzice pięciu obiektów są takie same. Użytkownik niezależnie potwierdził przez OCR/Viewpoint: A — menu, B — otwarte Ustawienia, C — menu. Potwierdzenie ekranu nie pochodzi z pamięci gry.

| Okno klasy `CPdxGuiWindow` | A: menu | B: Ustawienia | C: menu |
| --- | --- | --- | --- |
| `jomini_settings_window` | `0x00004018` | `0x00004000` | `0x00004018` |
| `login_window` | `0xFF106018` | `0xFF106018` | `0xFF106018` |
| `achievements_window` | `0x00024018` | `0x00024018` | `0x00024018` |

W oknie Ustawień wspólnych dla A/B/C jest 614 pozycji ogólnego filtra skalarów; jedyną zmianą A→B, która wraca w C, jest bajt `+0xD8` (`0x18 → 0x00 → 0x18`). W `login_window` (562 wspólne pozycje), `achievements_window` (615), `mainmenu_panel` (919) i `windows_layer` (885) nie ma zmian w porównywalnych pozycjach. Osobny pomiar u32 +0xD8 jest stabilny w obu kontrolach; szczególnie potwierdza wartość `login_window`, której stary filtr nie zapisywał. Ogólna lista nadal wskazuje „0 hipotez”, ponieważ wymaga jednobitowej zmiany i pola skalarnego w obu kontrolach.

Wcześniejsza poprawna seria 0.5.5 z tego samego procesu (ten sam PID, czas startu i adres okna) również miała `0x18 → 0x00 → 0x18` w niskim bajcie badanego okna. To **dwa cykle w jednej sesji gry**, nie dwie niezależne sesje ani dowód przenośności na inne wydanie. +0xD8 wiarygodnie odróżnia w tych próbach dwa potwierdzone stany Ustawień. Nie wiadomo, czy oba zmienione bity oznaczają widoczność, czy także inny stan; nie ustalono zasłonięcia, modalności, fokusu ani aktywności przycisków. Nie należy jeszcze używać pola do sterowania grą ani automatycznie uznawać dowolnego okna za widoczne.

Nie trzeba powtarzać tej samej serii Ustawień. Dalsza weryfikacja powinna objąć **inne** okno tej samej klasy, np. `achievements_window`, otwarte i zamknięte przy niezależnym potwierdzeniu ekranu; pozwoli sprawdzić, czy zmiana niskich bitów +0xD8 uogólnia się na okna GUI. Obecny prototyp 0.5.6 nie przygotowuje osobnej pary dla Osiągnięć.

## Cel i zakres

Seria 0.5.5 z 27 września 2026 wykazała odwracalną zmianę `0x00004018 → 0x00004000 → 0x00004018` w `jomini_settings_window` przy potwierdzonej przez użytkownika sekwencji menu → Ustawienia → menu. W `login_window` ogólny filtr skalarów nie zapisał tego offsetu. Źródła i granice tego wniosku opisuje [analiza serii](wynik-widocznosci-20260927.md).

Wersja 0.5.6 odczytuje **całe 32-bitowe słowo +0xD8** oddzielnie w `jomini_settings_window`, `login_window` i `achievements_window`. Nie zależy to od filtra małych słów, rozpoznawania wskaźników ani od progu jednej zmiany bitowej. Przy każdym F10/F11/F12 dwa odczyty tego słowa muszą być zgodne, inaczej faza jest odrzucana z komunikatem o niestabilności. Nadal sprawdzane są tożsamości obiektów, procesu i wersji EXE. Raport zapisuje trzy wartości, bez surowych bloków pamięci.

F10 nadal wykonuje pełny skan potrzebny do wyboru tych obiektów i może potrwać kilkadziesiąt sekund; F11/F12 wracają tylko do zachowanych adresów w tej samej sesji.

W obszarze „Widoczność okien — diagnostyka A/B/C” każda faza ma pozycję „Wąski odczyt u32 +0xD8”. F12 dodaje „Porównanie u32 +0xD8 — A/B/C”: wartości trzech okien, informację o odwracalnej zmianie w Ustawieniach i liczbę stałych okien kontrolnych. Ogólna lista hipotez zachowuje poprzednie ostrożne kryteria; może nadal wskazać zero mimo odwracalnej zmiany w osobnym odczycie. Żaden komunikat nie klasyfikuje okna jako widocznego ani nie steruje grą.

## Instrukcja wykonanej próby w EU5

1. Zamknij starszy prototyp, uruchom `Uruchom-prototyp.cmd` i sprawdź tytuł **EU5 Access 0.5.6**. Po ustabilizowaniu menu głównego, bez komunikatu o wczytywaniu zasobów, przejdź Alt+Tab do prototypu i naciśnij **F10**. Oczekiwany komunikat zaczyna się od „Zapisano stan A pięciu podłączonych obiektów GUI”. Jeśli wynik jest niepełny, pozostaw Ustawienia zamknięte i ponów F10 dopiero przy stabilnym menu; nie wykonuj F11 po nieudanym A.
2. Otwórz Ustawienia w EU5 znanym sposobem, potwierdź je przez OCR/Viewpoint, wróć Alt+Tab do tego samego prototypu i naciśnij **F11**. Oczekiwany komunikat zaczyna się od „Zapisano stan B tych samych pięciu obiektów”.
3. Zamknij Ustawienia, potwierdź powrót do menu, wróć do prototypu i naciśnij **F12**. Oczekiwany komunikat zawiera „Wąski pomiar +0xD8” oraz liczbę stałych kontroli. W obszarze wyników strzałkami wybierz „Porównanie u32 +0xD8 — A/B/C”, aby odczytać dokładne wartości. Przekaż nazwę raportu `window-visibility-C.json` i potwierdzenie stanów ekranu; przy niepowodzeniu wystarczy nazwa raportu i komunikat.

F10, F11 i F12 nie otwierają ani nie zamykają okien gry. OCR/Viewpoint służy tylko do niezależnego potwierdzenia ekranu w próbie, nie do docelowego odczytu menu. Korelacja +0xD8 z przejściem nie ustala znaczenia bitów, zasłonięcia, modalności, fokusu ani gotowości przycisków do aktywacji.

## Weryfikacja przygotowania

Kompilacja Windows x64 z ostrzeżeniami traktowanymi jako błędy zakończyła się powodzeniem. Jeden przebieg `--self-test` zaliczył 129 sprawdzeń, w tym trzy dotyczące nowego odczytu: zachowanie +0xD8 mimo pominięcia przez filtr skalarów, raport odwracalnej zmiany przy dwóch stałych kontrolach oraz odrzucenie niestabilnej wartości w obrębie fazy. Źródło: `build/reports/self-test-v056.json`, 27 września 2026. Testy użyły danych syntetycznych i pamięci własnego procesu; nie uruchamiano EU5 ani nie zmieniano jego instalacji lub konfiguracji. Zachowano `build/EU5AccessProbe-v055.exe` do wycofania zmiany.
