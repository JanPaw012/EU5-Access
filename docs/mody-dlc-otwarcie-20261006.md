# Mody i DLC — odnalezienie i otwarcie, 6 października 2026

## Wynik i zakres

W menu głównym jest rzeczywisty `mods_gui_button`, poza dziesięcioma
środkowymi przyciskami. Polska nazwa to **Mody i DLC** (klucz
`MAIN_MENU_MODS_AND_DLCS`; EN: Mods & DLCs). Widget ma ikonę i pusty layout
podpisu; dotychczasowe rozpoznawanie tekstów go nie obejmowało.

Zainstalowano Core **59BF** z dodatkową pozycją po Wyjdź i przed blokiem
konta. Enter żąda pełnego zdarzenia tego przycisku na wątku HWND.
Rozpoznany otwarty panel ma na razie jedną pozycję: Zamknij panel;
Enter lub Escape żąda przełączenia przez ten sam rzeczywisty przycisk.
Wersja i suma kontrolna nadal kończą listę.

Użytkownik potwierdził: „Panel się otwiera i jest możliwość jego
zamknięcia”. Log PID11236 potwierdza otwarcie, ukrycie tego samego panelu
i rozpoznane menu. Nie rozdzielono oceny odsłuchowej zapowiedzi ani
obu klawiszy zamknięcia (Enter/Escape). Pełna zawartość, wybór zestawu modów, włączanie
DLC/modów i ich pobieranie pozostają poza tym etapem.

## Źródła i zgodność

6 października sprawdzono bieżącą instalację Steam `Europa Universalis V`,
app3450310/build24187685, EXE142660216 B, SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
FileVersion ma wartość1.0; odczytu GUI1.3.11(Pavia)/b08d nie powtarzano
w tym etapie. Nie zmieniano języka ani ustawień renderowania.

Odczytano na miejscu, bez kopiowania plików gry do workspace:

- `game/main_menu/gui/frontend_mainview.gui`: button_dlc_mods,
  mods_gui_button, ToggleOpenMods oraz IsModsOpen.
- `game/main_menu/gui/mods_gui/mods_gui.gui`: okno mods_gui, warstwa
  loadsave/kontekst frontend, title i stan_show. Otwarcie ustawia draft
  wybranego zestawu na ActivePlayset; nie jest to aktywowanie innego zestawu.
- `game/main_menu/localization/polish/interfaces_l_polish.yml`: publiczny
  podpis Mody i DLC. Dziedziczenie header_button_left sprawdzono osobno.

## Kontrakt statyczny

Celowana Ghidra12.1.4 w istniejącym projekcie TEMP, bez pełnej autoanalizy;
wnioski porównano z instrukcjami Capstone. Zdekompilowane ciała pozostają
w TEMP (`eu5-ghidra-static/dlc-mods-menu-complete-20261006.txt`). W repo
są własne metadane i instrukcyjne dowody, bez kopii EXE lub plików GUI.

| Mechanizm | RVA / offset | Ustalenie |
| --- | --- | --- |
| ToggleOpenMods | rejestracja12ED30, wrapperF09870 → EFC670 | MainView+80 wskazuje kontroler modów; widoczne okno wybiera VT+20 Hide, ukryte VT+18 Show. |
| IsModsOpen | rejestracja12F030, wrapperF09970 → EFC640 | MainView+80 → kontroler+28 → okno; wynik BOOL8 w AL wynika z bitu hidden8. Pozostałe bity RAX nie są wynikiem bool. |
| CFrontEndMainView | VT6328AA8 / wtórna6329508, typ global84179B8 | +28 właściciel mainmenu_panel, +40 jego nazwa, +60 manager, +80 CModsGui. |
| CModsGui | VT6509548 / wtórna6508BB0 | +28 właściciel mods_gui; Show2B7A620, Hide2B7A660. |
| Pełne zdarzenie buttona | standardowy aktor menu | Wywołujemy zdarzenie, nie bezpośrednio EFC670 ani samo Show/Hide widgetu. |

Show ma własny przepływ i uruchamia stan_show GUI. Sama nazwa lub bit
hidden nie dowodzi aktywności, fokusu lub braku zasłonięcia.

## Pomiary odczytowe

PID38316/creation134357206008159205: pojedynczy przycisk, sześć fizycznych
przodków; typed MainView409 rozwiązywany w mainmenu_panel. Manager ma
single bez confirm/before/pending, descriptor0. Sześć dodatkowych grup
zdarzeń jest pustych; jeden actionRecord z jednym callbackiem
630B4B0/E75C20, wrapperF09870, dependency409, bez argumentów/literałów,
side/global i dodatkowych kodów. Zamknięte mods_gui ma znormalizowane
D8=26038 oraz alpha1/1. Alpha zatem nie wskazuje otwarcia.

Drugi proces, PID11236/creation134357220745859885, z Core59BF:
[odczyt produkcyjny](../build/reports/dlc-mods-production-11236-20261006.txt)
potwierdził sampled1/bound1/open0/flags26038/resolved4/depth6/surface1/
state1/stable1. To metadane; sonda nie wywołuje gry ani nie czyta danych
konta. Cache actionRecord+D0 był43 w pierwszym i3 w drugim procesie:
nie pinować tych wartości i nie czytać dopełnienia D1..D3.

Aktywny26020 potwierdził następnie ACK produkcyjnego rdzenia59BF:
każdy dlc_mods_open_recognized wymaga świeżego dm_snapshot z tym stanem,
tego samego kontrolera/okna, poprawnego bindingu i powierzchni. Powrót
wymaga26038 oraz CONTEXT_MENU. Użytkownik niezależnie potwierdził działanie.
Nie rozszerzać kontraktu na inne stany flag bez pomiaru.

Log aktywacji PID11236: tokeny5/6 i7/8 uruchomiły po jednym zdarzeniu
tego samego przycisku2b3334f8400 na HWND thread16912 (zgodny expected).
Dla drugiej pary callback_result7 był o01:07:11.745Z, ACK otwarcia
01:07:11.755Z; callback_result8 o01:08:09.187Z, ACK zamknięcia i menu
01:08:09.263Z. Dispatch7 jest wywołaniem, dopiero osobne ACK daje wynik.
[Metadane tej próby](../build/reports/dlc-mods-confirmation-11236-20261006.json).

## Implementacja i potwierdzenie

- [dlc_mods_binding.inc](../native/dlc_mods_binding.inc): dwa zgodne wąskie
  odczyty MainView/CModsGui/okna i dokładnego skompilowanego callbacku.
  Adres przycisku ustalany podczas istniejącego odkrywania menu; brak
  nowego pełnego skanu przy strzałce.
- [dlc_mods_activation.inc](../native/dlc_mods_activation.inc): żądanie
  zawiera te same modele, okno, przycisk i poprzedni stan. Aktor HWND
  ponownie sprawdza powiązanie, przodków, enabled, fokus, modalność,
  wszystkie znane konteksty i silnikowe zasłonięcie.
- [dlc_mods_controller.inc](../native/dlc_mods_controller.inc): brak
  automatycznego ponawiania; dispatch nie jest sukcesem. Otwarcie wymaga
  zmiany stanu tego samego okna i zachowanej tożsamości. Zamknięcie wymaga
  ukrycia tego samego okna oraz świeżego menu. Odmowy nie są natychmiast
  przerywane ponowną zapowiedzią listy.
- [menu_entries.inc](../native/menu_entries.inc): nowy stabilny ID18,
  zachowane dotychczasowe ID i pozycje wersji/sumy na końcu.

## Sprawdzenia i instalacja

[Build-EU5DlcMods.ps1](../tools/Build-EU5DlcMods.ps1): kompilacja Werror
i jeden zakończony przebieg celowany po usunięciu kolizji pola z makrem
main w sondzie. Wyniki: DLC41, nawigacja583, transport1838 PASS.
Sprawdzono m.in. odmowę obcego wrappera/modelu, dodatkowych akcji,
zmiany danych między odczytami, brak confirm/pending, zmianę tożsamości
w ACK, stabilne ID i wcześniejszą klawiaturę/transport. Fixtures nie
wywołują EU5 i nie dowodzą odsłuchu lub wizualnego otwarcia.

Core `59BF9116DF54E2780EF21CAE4729EBBDC823E5597E845CF3473502A1B4B1A137`
zainstalowano po świeżej kontroli zamkniętej EU5, EXE i manifestu4.
Kopia poprzedniej164F i manifestu:
`build/inprocess-backups/20261006-025117-796/`.
Zachowana nowa DLL: `build/EU5AccessCore.59BF-dlc-mods-open.dll`.
Proxy, Controller i licencja nie zostały wymienione.

Oba starty miały osobne zgody terminalowe i jednorazowe markery. Computer
Use odzyskał okno HWND398744 w drugim procesie; próbę klawiaturową
przerwano na etapie Home, przed otwarciem. Nie potwierdza to automatycznej
obsługi EU5. Nie uruchamiać ponownie wykorzystanych launcherów.

## Następny krok

Jeżeli użytkownik zleci dalszy etap: odczyt podstawowej zawartości
rozpoznanego panelu, przed udostępnianiem zmian zestawów modów/DLC.
Nie powtarzać udanej próby otwarcia i zamknięcia bez nowej potrzeby.
