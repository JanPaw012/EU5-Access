# Odczytowa lista przycisków menu — wersja 0.6.0

## Cel i zakres

Ctrl+F8 tworzy wykaz obiektów o klasie zawierającej `Button` pod jednym `mainmenu_panel` podłączonym do `_root_ / _layer_`. Przy każdym zapisuje nazwę obiektu, klasę, numer w przejściu po tablicach dzieci oraz ścieżkę indeksów dzieci. Tekst jest odczytywany ze stabilnych potomnych pól `Textbox`; potomne przyciski nie przekazują własnego tekstu przyciskowi nadrzędnemu. Puste nazwy i teksty pozostają jawne. Odczyt nie używa OCR, plików lokalizacji ani tekstów ze statycznych definicji jako substytutu bieżącej pamięci.

Jest to **lista strukturalna**. Porządek pochodzi z tablic dzieci GUI, nie z potwierdzonego układu wizualnego, kolejności Tab ani fokusu w grze. Każdy wpis ma stan „widoczność i aktywność nieustalone”. Enter w prototypie otwiera wyłącznie szczegóły wpisu; żaden klawisz prototypu nie aktywuje opcji EU5.

## Wynik pierwszej próby w EU5

Źródło sprawdzone lokalnie: `build/reports/20260927-191840-289-menu-buttons.json` z 27 września 2026. Użytkownik niezależnie potwierdził, że podczas Ctrl+F8 było widoczne samo menu główne, oraz przekazał, że NVDA odczytało „Nowa gra”, „Ustawienia” i „Wyjdź” z listy prototypu. To obserwacja użytkownika, odrębna od wyniku technicznego raportu.

Raport 0.6.0 ma `Complete=true`, `MenuButtons.Usable=true`: 180 węzłów gałęzi, 42 przyciski i 42 wpisy. Skan odczytał 7102,6 MiB bez nieudanych bloków, 4825/4825 kandydatów można było ponownie odczytać. PID 17436, czas startu, baza modułu i SHA-256 zgadzają się z wcześniejszymi pomiarami tej sesji; adres `mainmenu_panel` jest taki sam jak w zapisanym fragmencie drzewa 0.5.8. Spośród 42 przycisków 12 ma tekst potomka, 19 ma nazwę obiektu, 20 nie ma ani nazwy, ani odczytanego tekstu. Dziesięć przycisków ma nazwę, lecz nie ma tekstu potomka.

| Numer w przejściu | Nazwa obiektu | Odczytany tekst potomka |
| ---: | --- | --- |
| 8 | `continue_button` | Kontynuuj |
| 10 | `single_player_button` | Nowa gra |
| 11 | `load_button` | Wczytaj grę |
| 12 | `host_button` | Hostuj nową grę |
| 13 | `load_host_button` | Wczytaj i hostuj grę |
| 14 | `join_game_button` | Dołącz do gry |
| 19 | brak nazwy | Osiągnięcia |
| 20 | `settings_button` | Ustawienia |
| 21 | `credits_button` | Twórcy |
| 22 | `exit_button` | Wyjdź |
| 26 | brak nazwy | Stwórz konto |
| 27 | brak nazwy | Zaloguj się |

Numer jest kolejnością strukturalną z tablic dzieci. Raport nie mówi, które z 42 przycisków są w danej chwili narysowane lub aktywne; część przycisków bez tekstu może pełnić rolę dekoracyjną albo mieć etykietę w innym miejscu. Potwierdzenie trzech nazw przez NVDA nie jest potwierdzeniem działania nawigacji w grze ani aktywacji Enterem.

## Wykonana próba w EU5

Próbę Ctrl+F8 w wersji 0.6.0 wykonano przy niezależnie potwierdzonym samym menu; wynik podano wyżej. Nie trzeba jej powtarzać. Obecny launcher uruchamia wersję 0.6.2, w której Ctrl+F8 [łączy listę ze stanem okien](menu-i-okna.md). Historyczny [pomiar A/B](stany-przyciskow-menu.md) pozostaje dostępny osobno.

Komunikat tej wykonanej próby zaczynał się od „Odczytano … przycisków w gałęzi mainmenu_panel”, a raport kończy się na `-menu-buttons.json`. W obszarze „Przyciski menu — diagnostyka” strzałki góra/dół przeglądają wpisy, Enter otwiera szczegóły, Escape wraca do listy; bez aktywacji gry.

## Walidacja i ograniczenia

Funkcja działa tylko dla znanego SHA-256 EXE `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`. Po pełnym, tylko odczytowym skanie obiektów ponownie kalibruje rodzica +0xF0, tablicę dzieci +0xF8 i licznik +0x104. Wymaga jedynego `mainmenu_panel`, jego ścieżki przez `_layer_` do `_root_` oraz pełnych i stabilnych list dzieci w samej gałęzi menu. Tożsamość, rodzice, nazwy, tablice dzieci i teksty są odczytywane dwukrotnie. Na końcu ponownie sprawdzana jest ścieżka do menu. Rozbieżność daje wynik niepełny bez listy przycisków.

Limity przejścia: 512 węzłów, głębokość 32, 200 przycisków, 15 000 odczytów i 30 s po skanie. Skan ma własne istniejące limity 60 s, 16 GiB i 100 000 kandydatów. Migawka nie jest atomowa; inne warstwy, modalne okna, zasłonięcie, widoczność i aktywność poszczególnych przycisków pozostają poza zakresem. Nie zapisuje surowych bloków pamięci i nie modyfikuje gry ani jej instalacji.

Źródłem konstrukcji była analiza zapisanego fragmentu drzewa z `build/reports/20260927-185018-960-window-layer-states.json` z 27 września 2026: gałąź `mainmenu_panel` miała tam około 180 połączonych węzłów i przyciski z tekstami potomków. Zbudowano `build/EU5AccessProbe-v060.exe` bez ostrzeżeń; jeden przebieg testów technicznych zaliczył 138 sprawdzeń (`build/reports/self-test-v060.json`) na danych syntetycznych i pamięci własnego procesu. Późniejsza próba na EU5 i częściowa ocena NVDA są opisane wyżej; pełnej obsługi menu w grze nadal nie potwierdzono.
