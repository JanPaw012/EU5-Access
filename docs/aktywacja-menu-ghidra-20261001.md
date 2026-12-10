# Aktywacja przycisków menu — 1 października 2026

## Zakres i pochodzenie

Użytkownik polecił dodać aktywację pozostałych przycisków głównego menu,
odkładając odczyt i obsługę otwieranych okien. Przypomnienie o samodzielnym
używaniu Ghidry dopisano do AGENTS.md. Użytkownik wybrał drugi Enter po
komunikacie dla akcji wymagających potwierdzenia.

Ponownie sprawdzono instalację Steam app 3450310, build 24187685, EXE
142 660 216 B, FileVersion 1.0, SHA-256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
GUI odczytano z instalacji, bez kopiowania plików gry do projektu.

Ghidra **12.1.4**, istniejący projekt TEMP EU5Static, dekompilacja celowanych
funkcji z cofnięciem transakcji, bez pełnej autoanalizy. Nowe raporty:

- `build/reports/menu-activation-ghidra-button-20261001.txt`;
- `build/reports/menu-activation-ghidra-release-20261001.txt`;
- `build/reports/menu-activation-ghidra-conditions-20261001.txt`.
- `build/reports/menu-activation-ghidra-bound-model-20261001.txt` — rzeczywisty
  model menu, wszystkie trzy funkcje complete=true. Wrappery DB8070/DB80E0
  odczytują warunki z deskryptora buttonu; DB8390 przekazuje 16 B kontekstu
  do wykonania deskryptora. Model vtable 0x631D9B8 i właściciel w +0x10
  są teraz sprawdzane przed wykonaniem i dalszymi listami.

Instrukcje sprawdzono niezależnie własnym narzędziem Capstone:
`menu-activation-methods`, `menu-activation-release`,
`menu-action-tooltip-conditions`, `menu-action-cancel` i
`menu-context-classifier` z końcówką `-20261001.txt` w build/reports.
Wykorzystano również wcześniejszą Ghidrę ButtonHandleEvent i ButtonEventBlocked
w raportach `tool-dialog-ghidra-render` / `tool-dialog-ghidra-activation`.
Capstone nie jest wynikiem Ghidry.

## Rzeczywiste akcje i tożsamość

Stałe ID dotyczą wpisu rozpoznanego z widgetu, łańcucha rodziców i tekstu.
Nie są indeksami obecnej listy: wpis ładowania może przesunąć pozycje.

| ID | Przycisk | Binding GUI |
| --- | --- | --- |
| 0 | Kontynuuj | OnContinue; dodatkowo HideAllViews i HideNewGameWelcome |
| 1 | Nowa gra | PromptNewGame; dodatkowo HideAllViews |
| 2 | Wczytaj grę | OnLoad |
| 3 | Hostuj nową grę | OnHost |
| 4 | Hostuj zapisaną grę | OnHostLoad |
| 5 | Dołącz do gry | OnJoinGame |
| 6 | Osiągnięcia | OpenAchievements |
| 7 | Ustawienia | OnSettings |
| 8 | Autorzy | OnCredits |
| 9 | Wyjdź | OnQuit |
| 14/15 | Stwórz konto / Zaloguj się | własne bieżące listy akcji buttonu rozpoznanego bloku konta |

Widoczność i enabled w GUI obejmują także rodzica i akcję. Kontynuuj ma
wykluczające się warianty single/confirm zależne od zgodności zapisu;
Hostuj nową grę ma confirm. Brak zapisu, indeksowanie, dokumenty prawne,
stan sieci lub inny stan modelu mogą blokować przycisk. Nie wymuszamy enabled.
ID 10–13 są informacjami i nie mają aktywacji.

## Przepływ i ABI ustalone w Ghidrze

- Button vtable `0x631BF20`, slot +0x68 → `0x3291E20`.
  Zdarzenie 12 wywołuje slot +0x110 → `0xDB4560`; 13 slot +0x118 → `0xDB4CF0`.
  Event: type +0, consumed byte +6, point +8, button +0x14 (2 = primary),
  modifiers +0x18 (0 = bez modyfikatorów). Nie wysyłamy wejścia systemowego.
- Widget posiada action-tooltip manager w +0xA00; single model w manager+0x88,
  confirm model w +0x10. `0xCE0110` sprawdza bieżące virtual +0x80/+0x90,
  dostępność GUI i blokadę globalną. Nie wystarczy sama obecność modelu.
- Press `0xCDE2C0`, release `0xCDE5A0`, invoke `0xCDE690`, execute `0xCE0C40`.
  Model dostaje cztery uint32: primary type, mode, czas natywny, kontekst manager+0xA0.
  `0xBA4760` dostarcza bieżący czas. Execute wywołuje pre-action manager+0x130,
  ewentualny pending callback +0x170 albo właściwy model virtual +0xE8.
- `0x328F3F0` wybiera listy bez modyfikatorów lub listy domyślne; callback
  w rekordzie 72 B jest w +0x40, slot wykonania +0x10. Zachowujemy OnPressed,
  OnReleased i OnClick. `0x3292520` wykonuje release i click po akcji modelu.
  Pole iterator +0x18 wraca do zera; +0x1C zachowuje końcową granicę, więc
  wymaganie obu zer byłoby błędne po pierwszym kliknięciu.
- `0x3293200` ustawia stan pressed/hover i propaguje go do rodziców —
  nazwa robocza ButtonProgrammaticAction w raporcie **nie oznacza callbacku**.
  Robocze ButtonPointerDown/Up przy 0x32900C0/0x328FE10 dotyczą klawiszy
  przypisanych do list, nie właściwego press/release używanego tutaj.
  ActionTooltipModeSelector przy 0xCE0D70 jest konstruktorem innego modelu.
- Rozmiary początkowych fragmentów pdata przy CDE2C0/CDE5A0/CE0D20 nie
  obejmują całych funkcji; dekompilacja odzyskała także dalszy przepływ.
  `0xCDB8D0` usuwa manager z kolejki tylko po zwolnieniu wszystkich slotów;
  nie jest ogólną funkcją anulowania przytrzymania.

## Implementacja i ograniczenia

`native/menu_activation.inc` współdzieli transport HWND z potwierdzonym OK.
Żądanie wygasa po 500 ms i wykonuje się raz na wątku głównego HWND.
Sprawdzane są: świeży tekst i struktura, dokładny button vtable, wzajemne
rodzicielstwo, kontekst i korzenie, disabled/hidden przodków, alpha, pressed,
wektory i callbacki, warstwy priorytetowe, fokus/capture/drag, pauza i fizyczne
modyfikatory. Silnikowy picker sprawdza zasłonięcie na środku **rzeczywistego
prostokąta widgetu**, bez zgadywania współrzędnych lub wykonywania kliknięcia.
Przejście widocznego drzewa jest ograniczone do 1024 węzłów, nie skanuje sterty.

Single używa własnego handlera buttonu press/release, zachowując jego zwykłe
akcje i kolejność. Confirm adaptuje wymóg przytrzymania do wybranego przez
użytkownika drugiego Entera: pierwszy tylko sprawdza warunki i prosi o
potwierdzenie, drugi w ciągu 5 s ponownie sprawdza widget/model i wykonuje
OnPressed, pre-action i model +0xE8, OnReleased, OnClick. To adaptacja
potwierdzenia, **nie emulacja natywnego przytrzymania**; nie zapisuje timerów,
pressed ani kolejki managera. Pending callback musi być pusty. Kontekst akcji
pochodzi z managera, czas jest świeży. Po każdym wywołaniu ponownie sprawdza
właściciela przed kolejną listą; utrata tożsamości przerywa dalszy ciąg.
Zmiana pozycji, fokusu, pauzy, podpisu, łańcucha albo limit czasu unieważnia
potwierdzenie. Wyjątek wyłącza aktywację do następnego startu.

Otwierane okna nie mają tu modelu dostępności. Rdzeń po wykonaniu sprawdza
zmianę stanu menu; potwierdza tylko zmianę interfejsu i wstrzymuje listę za
oknem. Nie ogłasza rozpoznania Ustawień, Autorów czy innego docelowego okna.
Brak zmiany przez 3 s jest zgłaszany oddzielnie od wywołania callbacku.
Po powrocie wymaga rozpoznanego menu. To nie obsługa kampanii ani nowych okien.

## Sprawdzenie techniczne przed próbą

Jeden końcowy `build-inprocess.ps1 -SelfTest`: PASS 7 eksportów, proxy 2062 ms,
510 nawigacji, 19 korzeni, **110** bramek/żądań OK i menu oraz SEH caught=1.
Własny fixture sprawdza informacyjne ID, listy, zmianę tożsamości, wygaśnięcie
drugiego Entera, pauzę/fokus i jeden wynik na rzeczywistym wątku HWND.
Nie wywołuje gry ani NVDA i nie dowodzi działania wszystkich przycisków.

## Pierwsza próba i poprawka

Core `43EDED35026B954A7FE8CAC15EC9056F43EA8A1B246B00DA452C3E89B78CC61C`
zainstalowano po sprawdzeniu zamkniętej gry i manifestu czterech własnych plików.
Kopia poprzedniej działającej DLL/manifestu: `build/inprocess-backups/20261001-221440-721/`.
Po nowej zgodzie terminalowej PID 21952 wystartował 22:20:22 lokalnie
(`2026-10-01T20:20:22.3516833Z`, creation 134353596223516833).

OK testera wykonało się na 46772, równym wątkowi HWND, o 20:21:11.637 UTC;
menu potwierdzono 11.910. Ustawienia (ID 7) w tokenach 2–5 zostały odrzucone
**przed wywołaniem akcji**, przez menu_action_state. Użytkownik potwierdził
komunikat odrzucenia; następnie przy pauzie otworzył Ustawienia przez ręczny
OCR i zamknął je, lecz nawigacja nie wróciła. To nie udana aktywacja Enterem.

Jednorazowe odczyty własnego `native/menu_activation_probe.c`, bez wywołań
gry, ujawniły błędny offset listy OnReleased: `param_1+0xA2` w dekompilacji
jest longlong*, więc **0x510 B**, nie 0x810 B. Pozostałe listy miały poprawne
rozmiary/callbacki. Drugi pomiar wykazał ctx+0x118 wskazujący dokładnie
rozpoznany przycisk Ustawień; wszystkie listy warstw, pending focus, capture
i drag były puste. Bezwzględny wymóg zerowego fokusu blokował powrót menu.
Raporty `menu-activation-state-21952-20261001.txt` i
`menu-activation-state-21952-context-20261001.txt`.

Poprawiono 0x810 → 0x510 we wszystkich trzech użyciach. Focus/pending może
teraz być zerem albo **świeżo zweryfikowanym przyciskiem rozpoznanego menu**;
fokus spoza niego, capture, drag i niepuste warstwy pozostają blokadą.
Nie usuwamy ani nie ustawiamy natywnego fokusu. Przy okazji Ghidra rzeczywistego
modelu dodała dokładny vtable i weryfikację właściciela przycisku.

Przechwyt PID 36924 zakończył się sam: 180 s, 111 klatek, 179 próbek,
134 774 569 B, stderr pusty, trzy własne logi skopiowane. Wynik zachowano w
`build/reports/eu5-frames-21952-134353596223516833-20261001-202022-437/`.
DLL były załadowane; początkowy pusty odczyt logów w sandboxie był odmową
dostępu, nie brakiem logów. EU5 użytkownik zamknął zwykłą drogą.

Po poprawce celowy przebieg PASS: 7 eksportów, proxy 2062 ms, 510 nawigacji,
19 korzeni, **112** bramek/żądań, SEH caught=1.

## Druga próba: trzy otwarte ekrany

Core E87D…84C4E zainstalowano przy zamkniętej EU5, z kopią poprzedniego Core
i manifestu w `build/inprocess-backups/20261001-223259-529/`. Nowa zgoda
terminalowa dopuściła jeden start PID **5640**, creation **134353604328024666**,
`2026-10-01T20:33:52.8024666Z`. Wątek HWND **46308** wykonał pojedyncze akcje:

| Akcja | Czas UTC / wynik |
| --- | --- |
| OK testera, token 1 | 20:34:36.828–829, wynik 1; menu 37.091 |
| Ustawienia, ID 7 / token 2 | 20:34:43.250–256, wynik 7; zmiana UI 43.302 |
| Osiągnięcia, ID 6 / token 3 | 20:34:54.750–753, wynik 7; zmiana UI 54.792 |
| Twórcy, ID 8 / token 4 | 20:35:02.208, wynik 7; zmiana UI 02.214 |

Użytkownik potwierdził poprawne zachowanie Osiągnięć i otwarcie Twórców.
Natywny Escape nie zamknął Twórców; ręcznie aktywowane Wstecz przywróciło
menu. Późniejsze odczytowe otwarcie i odwrotna próba Wstecz potwierdziły
rzeczywisty stan tego panelu. Ograniczona obsługa jego powrotu jest opisana
w [osobnym raporcie](powrot-tworcy-wstecz-20261001.md).

Przechwyt 21116 sam zakończył się po 180 s: 87 klatek, 179 próbek,
90 886 787 B, stderr pusty, trzy własne logi skopiowane do
`build/reports/eu5-frames-5640-134353604328024666-20261001-203352-917/`.
Nie było pełnego skanu. Odsłuch i rzeczywiste skutki pozostałych przycisków
oraz drugiego Entera dla Continue/HostNew nie mają osobnej próby; fixture
nie zastępuje takiego potwierdzenia. Odczyt nowych okien pozostaje odłożony.
