# Zasady gry: odczyt i zmiana, 14 października 2026

Przygotowano trzy obszary dostępności: Zakładki, Reguły i Powrót. To
rozszerzenie wejścia/powrotu potwierdzonego przez użytkownika na CoreF853.
Nowa obsługa reguł, poprawka powtarzanej mowy i poprawka kosztu tooltipów
są razem w Core7FC2; instalację i bieżącą próbę podaje najwyższy STATUS.
Odczyt sondy i fixtures nie dowodzą odsłuchu ani działania nowej DLL w grze.

## Klawiatura przygotowanej wersji

| Klawisz / obszar | Zachowanie |
| --- | --- |
| Tab / Shift+Tab | Zakładki, Reguły, Powrót; osobne pozycje reguł dla trzech stron. |
| Góra / Dół / Home / End | Wybór pozycji, bez zmiany gry i zawijania listy. |
| Enter na zakładce | Jedno zdarzenie jej rzeczywistego przycisku; ACK wymaga wybranej zmiennej UI i właściwej strony. |
| Enter lub Spacja na regule | Odczyt publicznego opisu. |
| Lewa / Prawa na regule | Wybór kierunku jednej zmiany: poprzednia/następna wartość; jeszcze bez działania gry. |
| Pierwszy Enter po wyborze kierunku | Zapowiedź nazwy reguły, obecnej wartości i kierunku zmiany. |
| Drugi Enter w15s | Jedno pełne zdarzenie odpowiedniej strzałki. ACK wymaga oczekiwanego modelu wariantu i świeżej zmienionej wartości GUI. |
| Escape przy zamiarze zmiany | Anulowanie zamiaru; kolejny Escape wraca do wyboru państwa. |
| Enter na Powrót / Escape bez zamiaru | Dotychczasowy, świeżo potwierdzany powrót do wyboru państwa. |
| Ctrl+Shift+F12 | Pauza/wznowienie; anulowanie potwierdzenia, zwolnienie klawiatury. |

Kierunek zmiany nie zapowiada nazwy docelowego wariantu: nie zgadujemy jej
z numeru. Dopiero świeży wynik gry odczytuje nową nazwę. Przycisk zasłonięty
lub poza widocznym obszarem jest odrzucany przez picker. Automatyczne
przewijanie, Ironman, reset i operacje zestawów reguł nie są przygotowane.
Alt+T w samym panelu Zasad gry nie ma jeszcze adaptera źródła. Opis reguły
czytany Enterem nie jest przedstawiany jako pełny tooltip.

## Źródła i kontrakty

EXE w aktualnej instalacji: `binaries/eu5.exe`, FileVersion zasobu1.0,
SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Ghidra12.1.4 używała istniejącego projektu w TEMP, bez importu kopii gry
i bez pełnej autoanalizy. Ciała funkcji i instrukcje pozostały wyłącznie
w `%USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static`.

| Źródło | Kontrakt użyty w kodzie |
| --- | --- |
| Celowana Ghidra i instrukcje GetSettings / Refresh | Controller+58 jest vector16; member zawiera rzeczywiste GameRule* i bieżące GameRuleSetting*. Otwarcie może przebudować vector. |
| Ghidra Prev1E34510 / Next1E344B0 | Warianty w GameRule+30, count+3C; przejście o jeden element z zawijaniem. Wymagany dokładnie jeden obecny wskaźnik w liście bez duplikatów. Tych metod nie wywołujemy bezpośrednio. |
| Ghidra Apply6F36F0 | Drugi callback każdej strzałki to ApplySettingsAndIronman. Zachowujemy całą parę onclick310, nie sam setter. |
| Ghidra353BFA0/353BC50/EDF6D0/6B3E30 | Właściwy singleton UI-variable845D300 i słownik stride40. Odczyt wyłącznie publicznego klucza gamerules_page; brak klucza oznacza General zgodnie z deklaracją GUI. |
| game_rules.gui | Trzy strony, wspólny prefab reguły, nazwa/bieżąca wartość/opis oraz Prev/Next. Podpisy zakładek pochodzą z właściwego TEXT wewnątrz button[0]; button[2] jest pustą dekoracją. |
| Odczyt runtime PID29588 / creation134364047864544645 | Właściwy dostarczony controller/okno, model30, aktywna strona0 z10 regułami; obie strzałki10/10 i trzy zakładki mają właściwe wiązania. native_calls0, private_payloads0. |

Ostatni pełny pomiar14 października około00:20UTC:
[rules-tree](../build/reports/rules-tree-29588-134364047864544645-20261014.txt),
37455 odczytów /382159B /125ms; stan2 poprawny przed i po. Jeden wcześniejszy
pomiar miał niepotwierdzony końcowy idle-frame; nie użyto go jako świeżego
pinu. Sonda pomija edytory presetów przed odczytem payloadów. Publikowane
teksty ograniczono do dostarczonych publicznych wierszy GuiGameRule.

## Implementacja i sprawdzenia

- [Czytnik](../native/map_rules_content.inc): ograniczone ścieżki prefabów, własny supplied record wskazujący dokładny member modelu, dwie próbki nazw/wartości/opisów, pełna stabilna lista i aktualna strona z [publicznej zmiennej](../native/map_rules_page.inc).
- [Binder kontrolek](../native/map_rules_controls_binding.inc): całe onclick310 Prev/Next+Apply, właściwe typy, ownerzy, argumenty, supplied-chain; dla zakładek dokładne Set i oba publiczne literały.
- [Aktor](../native/map_rules_edit_activation.inc): rezydentna kopia i serial; fresh kraj/provider/fullref, HWND, fokus, modalność, przodkowie, native enabled/blocked i picker przez wspólne pełne zdarzenie przycisku. Ostatni fokus jest dopuszczany tylko po ponownej walidacji tej samej kontrolki. Family serial zachowuje ten dowód także podczas jawnego powrotu.
- [Kontroler](../native/map_rules_edit_controller.inc): brak działań przy nawigacji, drugi Enter, anulowanie przy zmianie danych/fokusie/pauzie, brak automatycznych ponowień. Timeout po odczycie też odmawia późnego sukcesu. Buffery nie są zwalniane przed drain.

Wyniki własnych fixtures: edit controller464/0, edit actor88/0,
open/close actor111/0, speech controller340/0, navigation816 PASS,
transport2014 PASS, overview mailbox227 PASS. Core kompiluje się z Werror.
Regresja mowy bada pojedynczą próbę, odmowę NVDA i chwilowy unknown; nowy
panel łączy wprowadzenie/pozycję i ACK/pozycję w pojedynczą wypowiedź.
Nie uruchamiano testów na rzeczywistych wartościach gry ani kampanii.

Gotowa archiwalna DLL:
`build/EU5AccessCore.rules-content-7FC2C6F1D13E.dll`, SHA256
`7FC2C6F1D13E70F159911B03226CC0B453899045823380C2FE70FBD2A14E896A`.
PDB SHA256 `BD6DA662D56F3E644FE658EE0BCA0E14F19E659FE88ADACE878A508F5E3E2D53`.
Zawiera także [poprawkę kosztu tooltipów](../build/reports/tooltip-map-source-contract-20261014.md).

Pierwsza próba nowej funkcji: Tab do Reguł, Góra/Dół, Enter na opisie,
Tab do Powrotu i Escape, bez zmiany wartości. Zakładki i pojedynczą
potwierdzoną zmianę sprawdzamy po tym; nie akceptujemy ostrzeżeń gry
automatycznie. User/NVDA pozostają do potwierdzenia.
