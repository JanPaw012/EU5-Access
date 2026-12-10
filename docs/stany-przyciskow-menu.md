# Wąski pomiar przycisków menu — wersja 0.6.1

## Co mierzy

Prototyp zapisuje dwa stany tych samych obiektów GUI: A przy samym menu głównym oraz B po otwarciu Ustawień. W A pełny skan i sprawdzenie gałęzi `mainmenu_panel` identyfikują dokładnie trzy przyciski z bieżącymi etykietami „Nowa gra” (`single_player_button`), „Ustawienia” (`settings_button`) i „Wyjdź” (`exit_button`). Pomiar obejmuje także ich bezpośrednich rodziców i `mainmenu_panel`; w znanym raporcie z 27 września 2026 daje to sześć różnych obiektów. B czyta wyłącznie zachowane adresy, bez ponownego pełnego skanu.

W obu fazach program odczytuje obiekty dwukrotnie, w odstępie co najmniej 300 ms. Sprawdza tablicę klasy, rodzica, nazwę i stabilność metadanych dzieci. Zachowuje w raporcie wąskie kandydaty pól skalarnych oraz osobno pełne u32 przy +0xD8. Zmiany A/B są wypisane według obiektu i offsetu. Nie zapisuje surowych bloków pamięci, nie klika w grze i nie zmienia jej instalacji ani konfiguracji.

To pomiar **korelacji z chwilami A i B**, a nie rozpoznanie flagi widoczności lub aktywności. W szczególności otwarcie Ustawień może zmienić inne stany menu. Brak zmiany w badanych polach nie wyklucza stanu w innym miejscu. Zmiana pola nie uprawnia do aktywacji przycisku. Nie ma pomiaru C; jedna para A/B wystarcza na ten etap.

## Wynik jednej próby w EU5

Źródła sprawdzone lokalnie: `build/reports/20260927-194234-018-menu-button-state-A.json` i `20260927-194305-598-menu-button-state-B.json` z 27 września 2026. Użytkownik potwierdził, że A dotyczył samego menu, a przy B otwarte były Ustawienia. To niezależna informacja o ekranie, której raporty same nie ustalają.

Oba raporty wersji 0.6.1 mają `Complete=true` i `MenuButtonStates.Usable=true`. `BaselineId` w B wskazuje `Id` z A; PID 17436, czas startu procesu, baza modułu, SHA-256, adres `mainmenu_panel` i adresy wszystkich sześciu obiektów są zgodne. A odczytał 7102,5 MiB pamięci i ponownie odczytał 4825/4825 kandydatów bez błędów bloków; B użył zachowanych adresów bez nowego skanu.

| Obiekt | Surowe u32 +0xD8, A → B | Zmienione zapisane kandydaty |
| --- | --- | ---: |
| „Nowa gra” (`single_player_button`) | `0x00004000 → 0x00004000` | 0 |
| „Ustawienia” (`settings_button`) | `0x00F04000 → 0x00F04000` | 0 |
| „Wyjdź” (`exit_button`) | `0x64504000 → 0x64504000` | 0 |
| Bezpośredni rodzic „Nowa gra” | `0x00004020 → 0x00004020` | 0 |
| Wspólny rodzic „Ustawienia” i „Wyjdź” | `0x00004020 → 0x00004020` | 0 |
| `mainmenu_panel` | `0x00006020 → 0x00006020` | 0 |

Łącznie porównano 5174 zapisane pozycje skalarne, bez zmiany; wiele pozycji dotyczy sąsiednich bajtów lub tej samej wartości, więc nie są to 5174 niezależne pola. Nie należy utożsamiać znaczenia `+0xD8` przycisku z wcześniej badanym `+0xD8` obiektu `CPdxGuiWindow`. Brak różnicy w wybranych obiektach przy potwierdzonym otwarciu Ustawień pokazuje, że **ten pomiar nie dostarczył filtra widoczności ani aktywności przycisków**. Nie dowodzi, że menu pozostało widoczne lub klikalne: stan może być w innej warstwie, przodku, polu lub poza zakresem próby. Nie trzeba ponawiać tej pary.

Starsze raporty z tej samej sesji, `20260927-185914-573-window-layer-states.json` i `20260927-190454-448-window-layer-states.json`, wykazały zmianę u32 +0xD8 **okna** `jomini_settings_window` z `0x00004018` przy menu na `0x00004000` przy otwartych Ustawieniach. W bieżącej parze A/B tego okna nie mierzono; nie wolno przypisywać mu wartości z godziny 19:42–19:43 na podstawie starszych raportów.

## Historyczna instrukcja wykonanej próby

1. W wersji 0.6.1 użytkownik potwierdził samo menu przez OCR/Viewpoint i wykonał **Ctrl+F6**. Program zapisał plik `*-menu-button-state-A.json` z komunikatem „Zapisano stan A … obiektów”.
2. Po potwierdzonym otwarciu Ustawień użytkownik wykonał **Ctrl+F7** w tym samym oknie prototypu. Program zapisał plik `*-menu-button-state-B.json` z komunikatem „Porównano A/B tych samych … obiektów menu”.

Próbę i potwierdzenie stanów ekranu wykonano. Nie trzeba powtarzać serii ani wykonywać C. Obecny launcher uruchamia 0.6.2 z [połączonym odczytem Ctrl+F8](menu-i-okna.md); historyczny pomiar Ctrl+F6/Ctrl+F7 pozostaje w programie. Te klawisze sterują tylko prototypem.

## Kontrola wyniku

Raporty A i B powinny mieć `Complete=true`, `MenuButtonStates.Usable=true`, wspólny `BaselineId`/`Id`, PID, czas startu procesu, bazę modułu, SHA-256 i adresy tych samych obiektów. B odrzuca inną sesję EU5, nieczytelny obiekt lub niestabilny odczyt, zamiast wybierać podobny obiekt. A może potrwać około minuty ze względu na pełny skan; B jest wąskim odczytem zapisanych adresów. Pomiar jest przygotowany tylko dla SHA-256 EXE `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`.

Źródło wyboru trzech obiektów: [potwierdzona lista przycisków](przyciski-menu.md) i raport `build/reports/20260927-191840-289-menu-buttons.json` z 27 września 2026. Wersję 0.6.1 zbudowano bez ostrzeżeń; 141 testów technicznych przeszło na danych syntetycznych i pamięci własnego procesu (`build/reports/self-test-v061.json`). Późniejszą próbę 0.6.1 na EU5 opisano wyżej. Asystent nie uruchamiał gry ani nie zmieniał instalacji; użytkownik nie zgłaszał osobnej oceny wygody tego obszaru w NVDA.
