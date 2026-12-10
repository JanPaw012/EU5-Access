# Pomiar Osiągnięć — prototyp 0.5.7

## Wynik w EU5 — 27 września 2026

Sprawdzono lokalnie raporty `build/reports/20260927-183219-549-achievements-visibility-A.json`, `20260927-183356-078-achievements-visibility-B.json` i `20260927-183440-946-achievements-visibility-C.json`. Wszystkie mają `Complete=true`, użyteczne migawki, zgodne identyfikatory faz i tę samą tożsamość pięciu obiektów. PID 17436, czas startu, baza modułu i SHA-256 EXE są wspólne również z wcześniejszą serią Ustawień. Użytkownik niezależnie potwierdził przez OCR/Viewpoint: A — menu, B — otwarte Osiągnięcia, C — ponownie menu.

| Okno klasy `CPdxGuiWindow` | A: menu | B: Osiągnięcia | C: menu |
| --- | --- | --- | --- |
| `achievements_window` | `0x00024018` | `0x00024000` | `0x00024018` |
| `jomini_settings_window` | `0x00004018` | `0x00004018` | `0x00004018` |
| `login_window` | `0xFF106018` | `0xFF106018` | `0xFF106018` |

W 615 pozycjach ogólnego filtra skalarów, wspólnych dla trzech faz badanego okna, tylko bajt +0xD8 zmienił się A→B i wrócił w C (`0x18 → 0x00 → 0x18`). W oknach kontrolnych i kontekstowych nie było zmian w odpowiednio 614, 562, 919 i 885 wspólnych pozycjach. Obie kontrole zachowały całe u32 +0xD8. Ogólny filtr ponownie zgłosił „0 hipotez”, ponieważ zmieniły się dwa bity, a w `login_window` ten offset nie wchodzi do jego listy skalarów; osobny odczyt u32 nie podlega tym ograniczeniom.

W jednej sesji gry **dwa różne okna tej samej klasy** wykazały odwracalną zmianę niskich bitów `0x18 → 0x00 → 0x18` dokładnie podczas niezależnie potwierdzonego otwarcia i zamknięcia każdego z nich, gdy drugie okno pozostawało stałe. To mocny dowód współdzielonego mechanizmu stanu tych okien w badanym EXE. Nadal nie wiadomo, co oznacza każdy bit, czy wzorzec działa dla wszystkich okien i czy określa brak zasłonięcia, modalność, fokus albo aktywność. Wynik nie upoważnia jeszcze do automatycznej aktywacji opcji menu.

Nie trzeba powtarzać serii Osiągnięć ani Ustawień. Kolejny etap powinien objąć tylko odczyt stanu wszystkich okien w `windows_layer` i zgłosić niejednoznaczność, gdy nie można ustalić, które okno blokuje menu. To wymaga nowego prototypu; wersja 0.5.7 bada tylko trzy wybrane okna.

## Cel

W dwóch potwierdzonych cyklach menu → Ustawienia → menu okno `jomini_settings_window` zmieniało u32 +0xD8 z `0x00004018` na `0x00004000` i z powrotem. Szczegóły: [wynik Ustawień](odczyt-d8.md). Ta próba sprawdza, czy analogiczna zmiana występuje po otwarciu i zamknięciu **innego** okna klasy `CPdxGuiWindow`: `achievements_window`. Nie zakłada z góry jego wartości ani znaczenia bitów.

Prototyp 0.5.7 czyta te same trzy okna, lecz w tej serii `achievements_window` jest badane, a `jomini_settings_window` i `login_window` są kontrolami. Raport każdej fazy zapisuje stabilne u32 +0xD8 wszystkich trzech obiektów niezależnie od ogólnego filtra skalarów. Raport C podaje wartości A/B/C, odwracalność zmiany badanego okna i liczbę stałych kontroli. Fazy są połączone identyfikatorami oraz muszą pochodzić z tego samego procesu, EXE i tych samych obiektów. Seria Osiągnięć ma osobne stany A i B, więc nie nadpisuje serii Ustawień.

## Instrukcja wykonanej próby w EU5

1. Zamknij starszy prototyp i uruchom `Uruchom-prototyp.cmd`. Tytuł powinien zawierać **EU5 Access 0.5.7**. Przy ustabilizowanym menu głównym, przed otwarciem Osiągnięć, przejdź Alt+Tab do prototypu i naciśnij **Ctrl+F10**. Oczekiwany komunikat zaczyna się od „Zapisano stan A pięciu podłączonych obiektów GUI dla: Osiągnięcia”. Jeśli stan A jest niepełny, nie wykonuj B; poczekaj na stabilne menu i ponów tylko Ctrl+F10.
2. Otwórz Osiągnięcia w grze pewnym sposobem, potwierdź przez OCR/Viewpoint, wróć Alt+Tab do **tego samego** prototypu i naciśnij **Ctrl+F11**. Oczekiwany komunikat zaczyna się od „Zapisano stan B tych samych pięciu obiektów dla: Osiągnięcia”.
3. Zamknij Osiągnięcia, potwierdź powrót do menu, wróć do prototypu i naciśnij **Ctrl+F12**. Oczekiwany komunikat zawiera „Wąski pomiar +0xD8” i liczbę stałych kontroli. W obszarze „Widoczność okien — diagnostyka A/B/C” strzałkami wybierz „Porównanie u32 +0xD8 — A/B/C”, aby odczytać wartości. Przekaż nazwę raportu `achievements-visibility-C.json` i informację, czy ekrany A/B/C były potwierdzone. Jeśli próba się nie uda, wystarczy nazwa raportu i komunikat.

Jeśli skrót Ctrl+F10/F11/F12 nie dotrze do prototypu z powodu ustawień NVDA, użyj Tab do przycisków „Menu A Osiągnięcia”, „Osiągnięcia B” i „Menu C Osiągnięcia”, a potem Enter. Skróty i przyciski działają tylko przy fokusie w prototypie. Nie otwierają ani nie zamykają okna gry. OCR/Viewpoint służy jedynie do niezależnego potwierdzenia ekranu; docelowy odczyt menu ma działać bez OCR.

Faza A nadal wykonuje pełny skan w celu znalezienia obiektów; B i C czytają zachowane adresy. Wynik może pokazać brak zmiany, zmianę nieodwracalną albo zmienne kontrole. Żaden z tych wyników sam nie rozstrzyga zasłonięcia, modalności, fokusu ani możliwości aktywacji przycisków. Nie trzeba ponawiać serii Ustawień.

## Przygotowanie i ograniczenia

Zbudowano `build/EU5AccessProbe-v057.exe` bez ostrzeżeń. Jeden przebieg `--self-test` zaliczył 132 sprawdzenia (`build/reports/self-test-v057.json`), w tym trzy nowe dotyczące wyboru Osiągnięć, porównania A/B/C i odrzucenia pomylenia serii. Są to dane syntetyczne i pamięć własnego procesu; nie uruchamiano EU5, nie zmieniano instalacji ani konfiguracji, nie oceniono wygody obsługi w NVDA 2026.2. Plik 0.5.6 zachowano do wycofania zmiany.
