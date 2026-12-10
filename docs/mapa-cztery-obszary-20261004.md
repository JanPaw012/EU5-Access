# Mapa: informacje wybranego kraju i cztery obszary — 4 października 2026

## Wynik użytkownika i dalsza poprawa treści

W próbie E816/PID20748 użytkownik potwierdził drzewo, wybór kraju oraz
przejścia między zakładkami, treścią, przyciskami i drzewem. Zgłosił pola
nieodczytane i liczby bez kontekstu. Pomiar wszystkich pięciu stron oraz
przygotowane poprawki opisuje [raport treści i czasu](tresci-zakladek-kraju-i-czas-drzewa-20261004.md).
Tooltipy pozostają poza zakresem tego etapu. Następne sekcje opisują
wcześniejsze przygotowanie czterech obszarów i jego ówczesne ograniczenia.

## Źródła i pomiar

Użytkownik potwierdził z NVDA drzewo Core7378 i dokonał wyboru kraju.
W tej samej sesji PID22292/creation134355410920430023 odczyt potwierdził
pełny refCB, właściwy provider, CountryDB i pojedynczy element źródła1714.
Publiczny lewy panel był widoczny. Nie wybrano kraju ani nie wywołano
callbacku przez sondę. To pomiar poprzedniej DLL, a nie próba nowej obsługi.

Raport `build/reports/country-panel-four-areas-22292-20261004.txt`:
pięć pełnych wiązań zakładek, każdy binding1; rzeczywisty przycisk SP
z pięcioma akcjami, binding1/single_player1; publiczny dokument20 pozycji,
11 w nagłówku,360 węzłów, double_stable1. Każda z20 pozycji przeszła
wąskie sprawdzenie aktualności przed odczytem.16 niepodpisanych liczników
kategorii pominięto przed payloadem. Nie nazwano ich na podstawie ikon.
Bez nativecalls, heapscan, prywatnych payloadów, wejścia, hooków i zapisów.

Definicje zgodnej instalacji `multiplayer_lobby.gui` i `country_header`
ustaliły podpisy liczbowych pól. Przykładowo: władca/regent, wiek,
zdolności administracyjne/dyplomatyczne/wojskowe, lokacje, ludność,
baza podatkowa, armia/flota i liczba wydarzeń. Tekst jest bieżącą treścią
TEXT widgetów, nie własnym formatterem kraju ani ukrytym tooltipem.

## Ghidra i niezależne instrukcje

Celowana Ghidra zgodnego EXE C0DB…3683EF w istniejącym projekcie TEMP,
bez kopiowania gry i pełnej autoanalizy:
`country-tabs-setters-ghidra-20261004.txt`,
`country-tabs-state-ghidra-20261004.txt`,
`map-start-country-contract-ghidra-20261004.txt` w `build/reports/`.
Ważne wnioski sprawdzono z pełnymi instrukcjami i żywymi wiązaniami.
Raporty `country-tabs-native-contract-20261004.md` oraz
`country-play-native-contract-20261004.md` opisują osobną analizę PE/Capstone;
nie są wynikami Ghidry.

Pięć zakładek GUI: Podsumowanie, Dyplomacja, Kraj, Zawartość, Opis.
Ich setter/getter używa pełnego DWORD actualGameLobby+8 i wartości
0/3/4/1/2 w tej kolejności. Vars(tab,country_list) jest osobnym stanem.
Aktywacja zachowuje pełne zdarzenie, dokładny typed GameLobby375 i
świeży panel. Gettery boolAL są wywoływane wyłącznie na HWND; wynik
przełączenia wymaga aktualnej żądanej wartości i właściwej widocznej strony,
tego samego kraju/provider/ref, sesji i zapamiętanego źródła.

Przycisk rozpoczęcia single player ma pięć uporządkowanych callbacków:
HideRules, HideMods, Vars.Clear('tab'), ControlSelected i Ready.
Nie zastępuje ich samo Ready. Sprawdzenie enabled i zasłonięcia wykonuje
wspólny silnikowy actor na HWND. SP wymaga GameIsMultiplayer0, Wait0
i właściwego backlinku GameLobby→LobbyView. Zmiana przygotowania po
wywołaniu nie stanowi potwierdzenia wczytanej kampanii.

## Prezentacja i obsługa

Tab/Shift+Tab przechodzi cyklicznie przez Drzewo, Zakładki informacji,
Treść zakładki i Przyciski. Każdy zachowuje własną pozycję.
Tab, Góra/Dół i Home/End nie wybierają kraju ani nie zmieniają strony gry.
Enter w drzewie zachowuje kontrolowany wybór kraju; Enter na zakładce
przełącza rzeczywistą stronę. Treść jest odczytowa, bez prefiksu „Tekst”.
Prawa/Lewa rozwija/zwija drzewo i wraca do rodzica. Grupy są ogłaszane
nazwą i stanem, wpisy samą nazwą; usunięto słowa Kontynent, Podkontynent,
Kraj i poziomy z powtarzanej zapowiedzi. Przyciski: rzeczywisty podpis
rozpoczęcia, Lista krajów, Wstecz do menu. Powrót do drzewa przez obszar
lub Listę zachowuje pozycję i rozwinięcia bez ponownego przygotowania.

Rozpoczęcie wymaga drugiego Entera15s po nazwie rzeczywiście wybranego
kraju, aktualnym podpisie akcji oraz informacji o nieobsługiwanej jeszcze
rozgrywce. Zmiana danych, podpisu, obszaru, pozycji, fokusu lub pauzy
anuluje potwierdzenie. Nie rozpoczynamy kampanii automatycznie w pomiarze
ani próbie tego etapu. Sam void callback nie oznacza sukcesu.

## Czytnik i przyspieszenie

`map_country_panel.inc` czyta wyłącznie sprawdzony widoczny nagłówek
i stronę. Snapshot jest podwójny i ograniczony; pojedyncza strzałka
sprawdza mały layout, zachowaną ścieżkę i jeden TEXT, bez ponownego
odczytu całego poddrzewa. Długie teksty dzieli na fragmenty do1800 znaków.
EDIT, ukryte gałęzie, sceny, ikony i niepotwierdzone typy pozostają poza
payloadem. Brak lub nieznany format jednej pozycji nie blokuje Tab.

Osobny `map_country_public_text.inc` usuwa wyłącznie potwierdzone style
i nagłówki typowanych TOOLTIP z widocznego tekstu. Nie czyta tooltipów.
Obsługuje zagnieżdżenie, końce znaczników, pełne UTF-16 i limity.
Nieznane lub niedomknięte znaczniki odrzuca. Jedyny dodany podpis ikony
to power→Wpływy stanowe z powiązanego Estate.GetRelativePower i lokalizacji.
Nie osłabia parsera nazw krajów ani danych konta.

Nazwy geografii są ponownie używane tylko w jednej synchronicznej partii
HWND, przy tym samym modelu/VT/database/array/count i rodzicu subkontynentu.
Każdy kraj oraz jego geografia nadal mają świeże bramki; własna nazwa
kraju zawsze korzysta z właściwego formattera. Częściowy błędny wiersz
nie trafia do cache. Przerwa workera podczas budowy spada100→10ms,
limit16 krajów/25ms oddania HWND pozostaje. Cache drzewa pozostaje podczas
przełączania obszarów. Jawne ponowne otwarcie po zamknięciu odświeża dane.
Nie otwieramy listy ani nie wybieramy kraju w tle podczas ładowania mapy.

Stare logi pierwszych177 partii w tej sesji obejmują około27s; nie jest
to pełny pomiar1714 nazw ani wynik nowej optymalizacji. Nowy czas należy
ocenić w próbie. Wyniki udanych partii są logowane tylko na początku i końcu,
błędy oraz inne akcje pozostają widoczne; ograniczony log nie kończy się
przed rzeczywistym wyborem kraju.

## Stan weryfikacji

Późniejsza próba75CC zgłosiła odmowę drzewa przy pierwszym przygotowaniu
i po wybraniu kraju. Diagnoza, pomiar ownDLL i końcowa instalacjaE816 są
w [raporcie odmowy](odmowa-drzewa-po-wyborze-20261004.md). E816 ma bounded
readonly recovery, Tab/ShiftTab także po odmowie i przy oczekującymACK,
oraz przywrócone na kolejne polecenie liczby krajów w grupach/podgrupach.
Końcowe UI226/source240/controller376/tree170/workspace251 =1263PASS,
Core/Production Werror, tylkoCoreE816 zainstalowany z rollback75CC.
WynikNVDA nowychobszarów nadal niepotwierdzony. Dalszy opis75CC poniżej
zachowuje przebieg pierwszej instalacji, nie bieżący hash ani udaną próbę.

Core75CC10C1957F53824F38F4C51A5DF8B19459D13E1C7E7B7200B6076A3F774396
oraz production probe skompilowane z Werror. Zachowana własna wersja
`build/EU5AccessCore.75CC-four-map-areas.dll` z ponownie sprawdzonym SHA256.
Celowane testy zakończone: parser277, panel26, tabbinding2632,
startbinding287, tabactor370, startactor438, workspace223, tree169,
UI79, catalogue74, input1828, controller376, transport1464 — razem8243 PASS.
To fixtures i podstawione granice/natywne predykaty, bez akcji EU5 i NVDA.
Pierwszy przebieg zatrzymał błąd kolejności include tylko dwóch nowych
fixtures bindowania. Następnie wyjaśniono błędne założenie workspacefixture
o zapowiedzi zamkniętego drzewa. Poprawne zestawy nie były ponawiane;
Core/production przebudowano po rzeczywistej poprawce zachowania końcowej
pozycji treści. Wąski pomiar odczytowy pozostał niezależną weryfikacją.

Po odpowiedzi „Zamykam” niezależnie count1→0. Updater sprawdził dokładny
EXE, manifest4 i cztery własne SHA256, zachował kopię7378 i ponownie
sprawdził zeroEU5 przed copy. Zainstalowano wyłącznie Core75CC; rollback
`build/inprocess-backups/20261004-015443-324/` i jego manifest zweryfikowane.
Launcher przypięto do75CC; CheckOnly wszystkich4 plików i EXE PASS.
SI_INPUT_ACTIONS_ENABLED=0, brak OCR/aktualności/stałego pomocnika.
Po nowej jednorazowej terminalowej zgodzie bez prefix uruchomiono
PID33040/creation134355453247294291, 2026-10-03 23:55:24.7294291UTC
(4 października01:55 Warszawa). Proces i manifest75CC sprawdzone.
Użytkownik otrzymał próbę czterech obszarów i odczytu Podsumowania,
z zachowanym drzewem i oceną czasu; wynik jeszcze oczekiwany.
Kolejny krok: odebrać wynik, potem sprawdzić pozostałe zakładki w tej
samej sesji. Nie wszystkie treści pozostałych
czterech zakładek były zmierzone; nieznane formaty mają jawne odmowy.
