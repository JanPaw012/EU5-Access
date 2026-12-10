# Wynik serii menu → Ustawienia → menu — 27 września 2026

## Źródła i zgodność

Analiza zapisanych lokalnie raportów prototypu 0.5.5:

| Rola w próbie | Raport | Stan ekranu według użytkownika |
| --- | --- | --- |
| Nieudany pierwszy A | `build/reports/20260927-175037-753-window-visibility-A.json` | Użytkownik zaobserwował przez OCR komunikat o wczytywaniu zasobów. |
| Właściwy A | `build/reports/20260927-175200-469-window-visibility-A.json` | Menu główne. |
| B | `build/reports/20260927-175254-364-window-visibility-B.json` | Otwarte Ustawienia. |
| C | `build/reports/20260927-175336-087-window-visibility-C.json` | Powrót do menu głównego. |

Właściwe A, B i C mają `Complete=true` i użyteczne migawki. Identyfikatory `BaselineId` i `PreviousId` łączą B/C z właściwym A. Zgodne są PID 17436, czas startu procesu, baza modułu, SHA-256 `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef` oraz adres, nazwa, rodzic i tablica klasy każdego z pięciu badanych obiektów. Stan ekranu pochodzi z potwierdzenia użytkownika; raporty pamięci samodzielnie go nie dowodzą.

Pierwszy A ma `Complete=false` z powodu 12 nieudanych bloków podczas skanu MEM_PRIVATE. Drzewo miało 2315 podłączonych węzłów bez odrzuconych relacji, ale prototyp słusznie **nie zapisał użytecznego stanu A**. W drzewie był tekst „Wczytywanie zasobów gry w toku”. Zbieżność z obserwacją OCR jest wskazówką, lecz obecność tekstu nie potwierdza jego widoczności ani tego, że spowodował błędy skanu. Nie używano tego raportu w porównaniu A/B/C.

## Porównanie zapisanych pól

Porównano tylko wartości skalarne występujące we wszystkich trzech migawkach danego obiektu. Brak pola w jednej migawce nie został uznany za brak zmiany obiektu.

| Obiekt | Wspólne pozycje A/B/C | Zmiany A→B→C | +0xD8 |
| --- | ---: | --- | --- |
| `jomini_settings_window` | 614 | Jedna odwracalna | `0x18 → 0x00 → 0x18` |
| `login_window` | 562 | Zero w porównywalnych pozycjach | Nie zapisano; brak kontroli tego offsetu. |
| `achievements_window` | 615 | Zero | `0x18 → 0x18 → 0x18` |
| `mainmenu_panel` | 919 | Zero | `0x20 → 0x20 → 0x20`; inna klasa. |
| `windows_layer` | 885 | Zero | `0x20 → 0x20 → 0x20`; inna klasa. |

W badanym oknie zapisane są też sąsiednie bajty, z których wynika 32-bitowe słowo little-endian **`0x00004018 → 0x00004000 → 0x00004018`** przy +0xD8. Nie oznacza to znajomości znaczenia bitów `0x08` i `0x10`. Żaden porównywalny kandydat typu float-alpha nie zmienił się. Pola m.in. +0x2C4, +0x2C5 i +0x2C7 nie występują w C dla wszystkich pięciu obiektów, więc nie wchodzą do liczby wspólnych pozycji; wcześniej +0x2C7 zmieniało się równolegle we wszystkich obiektach i nie jest swoiste dla Ustawień.

Automatyczny komunikat **„0 hipotez”** wynika z dwóch warunków `WindowVisibility.FindCandidates`: przyjmuje zmianę dokładnie jednego bitu w bajcie, a `0x18 → 0x00` ma XOR `0x18`, czyli dwa zmienione bity; wymaga też zapisanego pola w **obu** oknach kontrolnych tej samej klasy, podczas gdy `login_window` nie ma +0xD8 w raportach. Wykryta ręcznie odwracalna zmiana nie spełnia zatem progu automatycznego. Nie należy twierdzić, że obie kontrole potwierdziły stałość +0xD8: potwierdziła ją jedna (`achievements_window`).

## Wniosek i granica dowodu

**+0xD8 jest silnym kandydatem pola stanu okna Ustawień** w tej wersji EXE: jedyna odwracalna zmiana w zapisanych porównywalnych polach odpowiada potwierdzonej sekwencji ekranu. Starsza sesja PID 24280 również miała `0x18` przy menu i `0x00` przy późniejszym odczycie otwartych Ustawień, ale jej wewnętrzny punkt A został przypadkowo zastąpiony stanem z otwartym oknem; jest to tylko dodatkowa zgodność kierunku, nie drugi pełny test.

Nie potwierdzono jeszcze, że +0xD8 oznacza samą widoczność, że każdy z bitów ma osobne znaczenie, ani że wartość pozwala rozpoznać zasłonięcie, modalność, fokus lub aktywność. Mogła zmienić się wspólna flaga pokazywania i inny stan okna. Nie wolno na tej podstawie automatycznie filtrować listy menu ani aktywować przycisków.

Następny pomiar powinien odczytać wąsko całe słowo +0xD8 dla badanego okna i co najmniej dwóch porównywalnych okien kontrolnych, bez pomijania pola `login_window` przez filtr skalarów. Należy powtórzyć potwierdzoną sekwencję po ustabilizowaniu każdego ekranu, a analizator powinien raportować odwracalne zmiany całego bajtu wraz z liczbą rzeczywiście dostępnych kontroli. Nadal będzie to diagnostyka, nie deklaracja dostępności menu.
