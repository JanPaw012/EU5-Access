# Prototyp odczytu — 26 września 2026

## Wynik próby 0.3 — 27 września

Raport `20260926-234230-312-memory.json` potwierdza odczyt 28 tekstów i 507 nazw. Znaleziono tytuł „Tester sprzętu”, opis błędu z dynamiczną wartością 369 MB dedykowanej VRAM oraz etykietę „OK”. Są także teksty menu, w tym „Ustawienia” z kontekstem `settings_button ← mainmenu_panel` i „Wyjdź” z kontekstem `exit_button ← mainmenu_panel`. W etykiecie wersji odczytano `1.3.11(Pavia)` i `b08d`.

Rodzic +0xF0 i tablica dzieci +0xF8 zgadzały się wzajemnie w 8/8 rodzinach próbki. Wszystkie 28 tekstów przeszły powtórny odczyt. `Complete=false` wynika z dwóch zmienionych lub nieczytelnych kandydatów (2927 ponownie odczytanych z 2929), nie z błędów skanowania bloków. Przeskanowano 7271,9 MiB w 44,6 s. Dodatkowa diagnostyka zakończyła się limitem 300 dopasowań.

Wynik zawiera jednocześnie menu, tester, komunikat o logowaniu kontem Steam i przeciwstawne teksty stanu ładowania. Nie wolno traktować ich wszystkich jako jednocześnie widocznych. Odczyt tekstu bez OCR jest potwierdzony, natomiast widoczność, modalność, aktywność i kolejność rysowania pozostają nieustalone. Następny etap wymaga przygotowania porównania kontrolowanych stanów okna; ponowny identyczny raport 0.3 nie dostarczy flag widoczności. Nie zmieniano programu przy analizie tej próby.

## Aktualizacja 27 września — 0.3

W raporcie `20260926-212818-383-memory.json` znaleziono „Tester sprzętu” w `CPdxGuiUberTextbox` przez wskaźnik UTF-8 przy +0x3C8. Liczne nazwy różnych klas wystąpiły inline lub przez wskaźnik przy +0x198. Odczyt dotyczył 2929 kandydatów i 7192,6 MiB, bez błędów. Ustalono odczyt tytułu z pamięci, nie widoczność ani pełną treść dialogu.

`ObservedStrings.cs` testuje powyższe offsety jako hipotezy z tego raportu, tylko dla znanego SHA-256 EXE. To wyjątek badawczy od automatycznego wyznaczania pola, nie stabilny interfejs gry. Krótkie ciągi rozpoznaje inline do 15 bajtów, długie przez pierwszy wskaźnik; niejednoznaczny wariant odrzuca. Tekst UTF-8 czyta z uwzględnieniem granic stron, do 16 KiB, z wymaganym terminatorem i ponowną kontrolą wartości. Nie ustalono formatu długości i pojemności; raport zapisuje dwie wartości u32 obok pola do dalszej analizy. Pominięcie pól nachodzących na kolejnego kandydata nie dowodzi prawidłowych granic alokacji.

Nazwy muszą zgadzać się z korpusem GUI. Teksty spod obserwowanego offsetu nie wymagają dopasowania do statycznej lokalizacji, dzięki czemu można zbadać dynamiczny opis testera. Wszystkie mają status eksperymentalny, widoczność nieustaloną i osobne obszary prezentacji. Nie wykorzystuje się ich do żadnej aktywacji. Wzajemne relacje rodzic–dzieci są nadal jedynie heurystycznym kontekstem.

Wersja 0.3: kompilacja oraz 46 testów zaliczone; testy nowej ścieżki są syntetyczne. Nie uruchamiano gry. Poprzednie binaria zachowano, launcher uruchamia `EU5AccessProbe-v03.exe`. Następny krok: jeden Ctrl+F5 przy testerze, analiza całego raportu przed dalszymi zmianami. Sekcje poniżej opisują wcześniejsze etapy.

## Aktualizacja po pierwszej próbie — 0.2

Użytkownik wykonał test przy otwartym testerze sprzętu (szczegóły w STATUS.md). Windows udostępnił tylko powierzchnię `SDL_app`, bez nazw potomnych kontrolek. Skan pamięci odczytał 7159,3 MiB w 33,5 s, znalazł 2928 kandydatów i ponownie odczytał wszystkich bez błędów. Nie ustalono pól nazw ani tekstu. Ten wynik nie potwierdza układu ciągów MSVC przyjętego w pierwszej wersji.

Wersja 0.2 nie obniża progów akceptacji pól. Zapisuje najlepsze wyniki również przed progiem, aby odróżnić brak poprawnych struktur od braku zgodności z korpusem. Gdy nie ustalono nazwy lub tekstu, uruchamia oddzielną diagnostykę: próbkuje równomiernie do 32 obiektów każdej klasy, do 768 łącznie; bada ciągi zakończone zerem w UTF-8 i UTF-16LE przy offsetach co 4 bajty oraz jeden poziom wskaźnika z możliwym nagłówkiem do 60 bajtów. Nie jest to automatyczne wyznaczenie alternatywnego dekodera.

Limit dodatkowej diagnostyki: 20 sekund, 20000 odczytów wskaźników, 300 różnych dopasowań według klasy/offsetu/wariantu/wartości. W raporcie pozostają wyłącznie dopasowania do korpusu oraz liczniki, bez surowych bloków pamięci. Wyniki mają kategorię „Diagnostyka ciągów” i `Evidence=diagnostic_corpus_match_only`. Mogą pochodzić z nieaktywnych danych lub sąsiedniej alokacji. Brak dopasowania nie wyklucza innych układów, głębszych wskaźników ani ciągów bez terminatora.

Wszystkie raporty nowej wersji mają `ProbeVersion=0.2`. Nowy program: `build/EU5AccessProbe-v02.exe`; launcher wskazuje tę wersję, a poprzedni EXE zachowano. Kompilacja i 35 testów przeszły pomyślnie; 11 nowych testów dotyczy dodatkowej diagnostyki. Podczas przygotowania poprawki EU5 było wyłączone; nie uruchomiono gry. Nie przetestowano jeszcze nowej diagnostyki na jej pamięci. Następny krok to jeden odczyt Ctrl+F5 przy tym samym rodzaju dialogu, a następnie analiza raportu. Poniższe sekcje opisują bazę wersji 0.1; historyczna walidacja 24 testów poprzedza tę aktualizację.

## Decyzja i źródła

Osobny program C# x64 dla .NET Framework sprawdza odczyt menu i dialogów bez OCR. Nie przyjmuje offsetów CK3 za offsety EU5. Nie wstrzykuje DLL, nie zapisuje pamięci gry i nie wykonuje działań w jej interfejsie. Standardowe kontrolki Windows Forms służą do prezentacji wyników; odczyt mowy i brajla z NVDA wymaga testu użytkownika.

Przejrzano architekturę i istotne fragmenty `tools/ck3/memory.py`, `derive.py`, `reader.py`, `tools/nvda/speech.py` i licencję MIT w [CK3-access, commit 3c8e605](https://github.com/aradix85/CK3-access/tree/3c8e6052c88f30d1712c845dd137304c5a48a6a7). Nie uruchamiano skryptów, nie kompilowano projektu i nie wykonano pełnego audytu. Atrybucja: [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

CK3-access opisuje ukryte elementy pozostające w drzewie i osobne mechanizmy widoczności. Z tego powodu znaleziony obiekt nie jest uznawany za aktywną kontrolkę. To inspiracja, nie dowód zgodności EU5. [Architektura referencyjna](https://github.com/aradix85/CK3-access/blob/3c8e6052c88f30d1712c845dd137304c5a48a6a7/ARCHITECTURE.md).

Program używa `PROCESS_VM_READ` i `PROCESS_QUERY_INFORMATION`, bez prawa zapisu i tworzenia zdalnych wątków. Źródła: [ReadProcessMemory](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-readprocessmemory), [VirtualQueryEx](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualqueryex).

UI Automation działa w osobnym procesie pomocniczym z limitem czasu. Win32 zapisuje swój wynik wcześniej; raporty są atomowo zastępowane, aby przerwany zapis nie niszczył poprzedniego. Źródło dotyczące oddzielenia odczytu od UI: [UI Automation Threading Issues](https://learn.microsoft.com/en-us/dotnet/framework/ui-automation/ui-automation-threading-issues).

## Aktualna instalacja — wyniki odczytu

- Folder: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`.
- Steam App ID `3450310`, Build ID `24187685` z manifestu. Nie jest to numer wersji z menu.
- Zasób FileVersion/ProductVersion: `1.0`; nie pozwala potwierdzić numeru wydania.
- SHA-256 `binaries/eu5.exe`: `c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef`.
- 78 głównych tablic wirtualnych klas pochodnych `CPdxGuiWidget`, z kontrolą struktur RTTI i wskazania do sekcji wykonywalnej. To test statyczny, nie odczyt obiektów procesu.
- Korpus: 275 plików GUI, 937 różnych nazw, 475 plików lokalizacji PL/EN. Służy porównaniom, nie interpretuje dziedziczenia ani warunków GUI.
- `game/main_menu/gui/frontend_mainview.gui`: m.in. `mainmenu_panel`, `settings_button`, `exit_button`, `initial_language_window`.
- `game/main_menu/gui/dialogs.gui`: `basic_info_popup`, `basic_confirmation_popup`; tytuły, treści i przyciski korzystają z dynamicznych danych `DialogConfig`.
- `game/loading_screen/localization/polish/gui/common_l_polish.yml`: `HARDWARE_CHECKER_WINDOW_TITLE` („Tester sprzętu”) i możliwe komunikaty. Nie ustalono, czy rzeczywisty tester korzysta z kontrolek Windows czy silnika — przygotowano obie próby odczytu.

## Metoda i ograniczenia

1. Tryb plików parsuje PE x64 i buduje korpus. Nie odczytuje ekranu.
2. Tryb Windows identyfikuje `eu5.exe` po nazwie i ścieżce. Czyta tytuły, kontrolki Static/Button/SysLink przez `WM_GETTEXT` z limitem czasu oraz nazwy UI Automation. Pomija pola hasła. Nie wykonuje akcji i nie zmienia fokusu gry. Nie obejmuje osobnego launchera. `IsWindowVisible`/`IsOffscreen` nie dowodzą braku zasłonięcia. Tekst może pojawić się dwukrotnie, z obu źródeł.
3. Tryb pamięci porównuje nagłówki obrazu procesu z plikiem, uwzględnia aktualny adres modułu i szuka tablic klas w czytelnych prywatnych regionach. Odczytuje do 0x800 bajtów wokół kandydata. Nie zna granic alokacji: fragment może obejmować dane sąsiada. Ponowna kontrola tablicy ogranicza błędy, ale nie wyklucza zwolnionych obiektów.
4. Pola ciągów rozpoznaje po układzie MSVC (mały bufor lub wskaźnik) i zgodności różnych tekstów z korpusem. Pole tekstu bada tylko dla `Textbox`. Niejednoznaczne pola odrzuca. Dynamiczne teksty mogą nie dostarczyć dość dowodów; inne języki niż PL/EN wymagają rozszerzenia korpusu.
5. Rodzica sprawdza przez wzajemne tablice dzieci w kilku rodzinach. Brak jednoznacznego pola daje wyniki bez przypisania do okna. Nie ustalono aktywnego drzewa, flag, alpha, przycinania, kolejności rysowania ani zasłonięcia. Nie ma podstaw do bezpiecznej aktywacji opcji.
6. Wynik jest migawką, bez zatrzymywania wątków gry. Dane mogą zmieniać się między odczytami. Brak automatycznego odświeżania: krótki dialog może zniknąć przed próbą.

Limity: 60 s / 16 GiB badanych regionów / około 100000 kandydatów podczas skanu; próbka do 12000 obiektów przy wyznaczaniu pola; 10000 wyników prezentacji; 3 minuty na operację. Windows: do 2000 węzłów i głębokość 24; proces pomocniczy do 12 s. Osiągnięte limity są zgłaszane. Niepełny skan nie dowodzi nieobecności elementu.

Raporty nie zawierają pełnego zrzutu procesu, lecz mogą zawierać teksty GUI, nazwy i adresy. Pozostają lokalne, ignorowane przez Git. Żadnych plików gry nie skopiowano do projektu.

## Walidacja

- Kompilacja x64 z optymalizacją, ostrzeżeniami poziomu 4 i traktowaniem ich jako błędów: powodzenie.
- 24 testy: syntetyczne PE/RTTI, odrzucenie błędnych struktur, UTF-8/SSO/sterta, wskaźniki i terminatory, niejednoznaczne pola, wzajemne relacje rodzic–dzieci, anulowanie, JSON z polskimi znakami, rzeczywisty odczyt i skan prywatnej pamięci własnego procesu.
- Integracja z aktualnymi plikami EU5: powodzenie, wyniki wyżej.
- Oba tryby procesu przy wyłączonym EU5: komunikat o braku gry, bez rzekomych opcji.
- Nie przetestowano rzeczywistego menu, testera sprzętu, innych dialogów, NVDA ani kompletności Win32/UI Automation w grze.

## Następny pomiar

Jedna próba z użytkownikiem na otwartym dialogu lub menu: F5, następnie Ctrl+F5, jeśli potrzebne. Druga migawka po samodzielnym zamknięciu dialogu pomoże zbadać widoczność. Dopiero na tej podstawie projektować bezpieczną aktywację ustawień. Nie resetować konfiguracji pierwszego uruchomienia, aby wymusić tester.
