# Ustawienia modów: Faster Universalis i CMM — 7 października 2026

Znaleziono statyczną drogę do ustawień Faster Universalis w Community Mod
Menu (CMM), części Community Mod Framework (CMF). Nie jest to panel
„Mody i DLC” ani zwykłe Ustawienia EU5. Użytkownik po początkowej propozycji
pomiaru w kampanii polecił pozostać przy analizie: przed rozgrywką chce
przygotować inny mechanizm. Nie uruchomiono EU5, kampanii ani skryptów moda;
nie zmieniono konfiguracji, DLL lub zestawu. Nie ma nowej funkcji do testowania.

## Źródła i zgodność

Odczytano zainstalowane pliki, nie skopiowano ich do workspace:

- `C:\Program Files (x86)\Steam\steamapps\workshop\content\3450310\3662193478`: Faster Universalis, metadata 1.8.2, supported_game_version 1.3.*, ostatnia wskazana wersja EU5 1.3.11.
- `...\3662933683`: Faster Universalis: Daily Tick Submod, metadata 1.3.2. Nie ma osobnego panelu ustawień w przejrzanych plikach.
- `...\3692202776`: Community Mod Framework - 1.3 Pavia, metadata 2.4.1. Zawiera CMM.

Ponownie sprawdzono EXE instalacji: SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Nie było procesu EU5. To nie jest ponowny pomiar aktywnego zestawu lub GUI.

Piny przejrzanych źródeł SHA256:

| Plik | SHA256 |
| --- | --- |
| FU `in_game/common/scripted_effects/fum_cmm_effects.txt` | `042D7E7BAE93D79A88873B5CCDE67F69A6B3A6AD96D4877478AAEE7440BB8541` |
| CMF `in_game/gui/cmm/cmm_window.gui` | `2289F3F6A12CB76AF337F554957AEAFC7EA63B28DEE87B4E4EC61C2F53E16D63` |
| CMF `loading_screen/input_profile/z_cmf.profile` | `DA876AC3F8E1167C9C359DA0C4FC3FA201674EFAAD0F71C4472CCB9BC943A480` |

Autor CMF potwierdza menu pauzy, domyślny klawisz M oraz odczytowy dostęp
w lobby wyboru kraju i trybie obserwatora:
[opis CMF](https://steamcommunity.com/sharedfiles/filedetails/?id=3692202776).
[Opis Faster Universalis](https://steamcommunity.com/sharedfiles/filedetails/?id=3662193478)
wskazuje ustawienia tego menu. Strona CMF obecnie nosi nazwę 1.4 Río Salado;
nie utożsamiać jej wersji z lokalną 2.4.1/Pavia ani automatycznie aktualizować modów.

Lokalna metadata FU wymienia także zależność Glorp UI, której nie znaleziono
w trzech katalogach Workshop. Obecna strona autora wymienia CMF. Ta różnica
nie dowodzi, że panel nie działa; wymaga sprawdzenia rzeczywistego GUI,
a nie instalowania zależności na podstawie domysłu.

## Otwieranie i zamykanie

Źródła CMF: `cmm_keybind_handler.gui`, `cmm_ingame_menu.gui`,
`cmf_action_bar.gui`, `cmm_home_country_tracker.gui`, `cmm_window_open_gate.gui`,
`cmm_generic_types.gui`, `cmm_macros.txt`, `cmf_on_actions.txt`.

- Akcja wejścia `cmm_open_menu`: scancode16 w `z_cmf.profile`; autor nazywa go M. To istniejący skrót moda, nie natywny Tab/Enter ani wygenerowany klawisz przez asystenta. Bieżące przypisanie użytkownika nie było odczytane.
- Wejście w menu pauzy ma podpis `CMM_PAUSE_MENU_BUTTON`. Pasek akcji rejestruje element `cmf_core_mod_menu_button` („Menu modów” w PL).
- Każda droga wykonuje pełną sekwencję rejestracji core, czyszczenia wyszukiwania, wyboru zachowanego lub domyślnego moda/zakładki i przełączenia `cmm_window_open`. Menu pauzy dodatkowo wykonuje Resume. Samo ustawienie flagi nie zastępuje tej sekwencji.
- `cmm_window` jest w warstwie top; widoczność zależy łącznie od `cmm_window_open` i `cmm_window_ready`. Oddzielny open-gate ustawia ready po animacji. Nie potwierdzać otwarcia z samej obecności widgetu lub jednej flagi.
- Rzeczywisty krzyżyk `cmm_window_close_widget` czyści wyszukiwanie i open. Stan ready jest następnie czyszczony przez gate. Potrzebny pomiar odwrotny: ukrycie tego samego panelu i powrót właściwego ekranu.

**Sprostowanie pierwszego wniosku:** kampania nie jest jedyną przewidzianą
drogą odczytu. `CMMHomeCountry` korzysta z `cmm_home_tag`; tracker przy braku
kontrolowanego kraju może wskazać specjalny kraj przechowywania CMF.
`on_game_start` rejestruje tam ustawienia, a keybind ma osobną gałąź dla
obserwatora/braku kraju/klienta MP. To jest zgodne z opisem autora o lobby.
Czy inicjalizacja i klawisz działają w naszej pierwszej mapie nowej gry,
pozostaje niezmierzone. Nie wymagać kampanii przed taką próbą.

## Treść i działanie Faster Universalis

`fum_cmm_on_actions.txt` podpina rejestrację i callback FU do CMF.
`fum_cmm_effects.txt` rejestruje 10 ustawień globalnych, dwie zakładki
i trzy grupy. Poniższe nazwy opisują źródła; nie są odczytem wartości GUI:

| Zakładka / grupa | Ustawienie | Typ / zakres ze skryptu |
| --- | --- | --- |
| Performance / Removals | Society of Pops | checkbox |
| Performance / Removals | Usuwanie krajów | lista, 5 wariantów |
| Performance / Removals | Blokowanie ponownej kolonizacji | checkbox |
| Performance / Removals | Usuwanie populacji bez właściciela | checkbox |
| Performance / Removals | Apply Performance Settings | przycisk |
| Performance / Character Removal | Usuwanie postaci | checkbox |
| Performance / Character Removal | Limit postaci na kraj | suwak, 10–300, krok10 |
| QoL / Speeds | Prędkość ruchu armii | suwak, −100–100, krok1 |
| QoL / Speeds | Prędkość ruchu floty | suwak, −100–100, krok1 |
| QoL / Speeds | Długość bitew | lista, 4 warianty |

Właściwe podpisy PL/EN są w `fum_cmm_l_*.yml`; nie hardkodować powyższych
parafraz jako nazw elementów. CMM dynamicznie tworzy wiersze z list flag
modów, zakładek, grup i ustawień. Nazwy/stany zależą od `Scope.GetFlagName`,
`cmm_selected_mod`, `cmm_selected_tab` i metadanych/cachy.

`cmm_mod_list_pane.gui` wiąże wybór moda z jego domyślną zakładką.
`cmm_settings_pane.gui` wiąże zakładki, opcjonalne podzakładki oraz grupy;
nagłówek grupy ma osobne lewe rozwinięcie i prawą akcję dla wszystkich grup.
`cmm_setting_row.gui` dobiera właściwą kontrolkę dla typu ustawienia.
Potencjalny układ dostępności: mody, zakładki, ustawienia, przyciski okna,
z Tab/Shift+Tab; jest propozycją, nie wdrożoną ani jeszcze uzgodnioną obsługą.

Wartości pochodzą z mapy `cmm` globalnej lub kraju. Checkbox i inne kontrolki
wykonują scripted GUI z rootem `CMMHomeScope` oraz konkretnym scope setting,
a potem callback CMF/FU. Jest to inny kontrakt niż natywne modele zwykłych
Ustawień EU5. CMMCanEditSetting oraz cache wymagają kraju gracza (z wyjątkiem
niektórych konsolowych opcji frameworka), praw hosta dla globalnych opcji
MP, wymaganych uprawnień oraz poprawnego ustawienia. W lobby FU ma być
odczytowe; nie obchodzić enabled ani ręcznie nadawać kraju/roota skryptu.

Zmiany mogą być stosowane od razu. FU Apply wywołuje rzeczywiste efekty
usuwania państw/populacji; reset frameworka także wykonuje callbacki.
Nie traktować tych przycisków jak neutralnego zapisu ustawień grafiki.
Przed dodaniem aktywacji trzeba ustalić skutek i kontrolowane potwierdzenie;
pomiar otwarcia/odczytu nie upoważnia do wykonania tych efektów.

## Zakres dowodów i następny krok

Ten etap to statyczna analiza zainstalowanych deklaracji GUI/skryptów
i porównanie z dokumentacją autorów. Nie ustalono adresów żywych widgetów,
skompilowanych wiązań, predykatów, ABI, odpowiedzi na HWND lub odczytu NVDA.
Nie ma nowej analizy binarnej/Ghidry: nie była potrzebna do odczytu
deklaracji. Ghidra istniejącego zgodnego projektu będzie potrzebna dopiero
przy nieustalonej ścieżce natywnego dispatchu/formatu modelu; nie przypisywać
jej powyższych wyników skryptowych.

Brak zmian kodu, kompilacji, testów technicznych, instalacji lub startu gry.
CoreDBED pozostaje zainstalowana. Nie włączono remapu/capture.

Po przygotowaniu mechanizmu wskazanego przez użytkownika: jeden pomiar
CMM na załadowanej mapie wyboru kraju, bez Graj. Sprawdzić rzeczywistą
obecność, otwarcie przez istniejące M (lub najpierw zmierzony przycisk),
wybór FU i odczytowy stan oraz zamknięcie/powrót. Dopiero na tej podstawie
implementować minimalne wejście, odczyt i wyjście we własnej DLL;
edycja potrzebuje osobnej próby z krajem gracza.
