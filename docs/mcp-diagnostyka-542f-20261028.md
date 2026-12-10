# Powrót do 542F i kanał diagnostyczny MCP — 28 października 2026

## Zakres i stan

Najnowsze wdrożenie 12 listopada: Core2307 dla DB67, pełny dokument Twórców
i odczyty menu. W poprzednim BBFD świeży MCP otworzył Twórców w tle
z ACK; powrót odmówił na własnym tooltipie przed zdarzeniem. Nowa DLL
dopuszcza wyłącznie zmierzony wariant, ale jej ACK i odbiór NVDA pozostają
do próby. [Bieżący kontrakt i dowody](tworcy-menu-odczyt-db67-20261112.md).
Tag pozostaje `DB67-stage-tester-v2-20261112`, serwer28 testów PASS.
Poniższe Core55BC/362D/0217 oraz wcześniejsze odmowy są historyczne.

Użytkownik zlecił przywrócenie czytnika 542F oraz kanał DLL i lokalny serwer
MCP do samodzielnych pomiarów asystenta. Pierwszy zakres to menu, otwarcie
Twórców, metadane obu części okna i powrót. Kolejne okna wymagają własnych
kontraktów i adapterów. Narzędzia offline i ich procedura pozostają dostępne.

Stan na początku 11 listopada: serwer był dostępny bezpośrednio w Codex.
Ówczesny Core0217 zachowywał czytnik542F i zawierał wariant poleceń
bez OS foreground. Sterowanie nie jest jeszcze potwierdzone runtime:
instalacja gry zmieniła EXE na DB67ACCA… / build 26377361, podczas gdy
kontrakty nadal dotyczą C0DB888D… / build 24187685. Szczegóły świeżego
sprawdzenia i historycznej budowy 0217 zapisano na końcu raportu.
## Przywrócona baza i zachowane dowody

- Odtworzono 9 źródeł zgodnych hashami z bazą w
  `build/reports/public-caption-probe-build-20261024.json`.
- Przed zmianą zachowano 9 zmienionych źródeł, 2 nowe pliki i wrapper
  w [archiwum eksperymentu](../build/diagnostics/public-caption-retired-20261028-035552-0292217/manifest.json).
  Nowe czytniki pozostają niepodłączonymi dowodami. Wrapper
  `Build-EU5PublicCaptions.ps1` odmawia kompilacji bazy bez ich modułu.
- Przy zamkniętej grze sprawdzono EXE oraz manifest i hashe 4 własnych
  plików. Przywrócono Core
  `542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B`.
  Kopia BE00 i manifest: `build/inprocess-backups/20261028-045714-288`.
- Aktualizator nie uruchamiał EU5. Odtworzenie znanego artefaktu nie jest
  nowym pomiarem runtime ani odbiorem NVDA.

## Zgody i konfiguracja

Stała zgoda na edycję plików projektu w zakresie zleconej pracy została
zapisana w [AGENTS](../AGENTS.md). Edycje poza projektem wymagają zgody.
Każdy start EU5 przez asystenta nadal wymaga nowej, jednorazowej zgody
terminalowej. Nie zmieniano globalnej polityki uprawnień ani sandboxa.

Za osobną zgodą zarejestrowano `eu5_access` przez `codex mcp add` w
`%USERPROFILE%\.codex\config.toml`. `codex mcp get eu5_access --json`
potwierdził włączony serwer STDIO, właściwy Python i `server.py`.
Konfiguracja korzysta z domyślnych timeoutów Codex; przykład README ma
jawne timeouty. [Dokumentacja konfiguracji Codex](https://learn.chatgpt.com/docs/extend/mcp?surface=cli).

Podczas próby z 28 października katalog narzędzi nie odświeżył się po rejestracji.
Do pilota służy `client.py`, który wykonuje rzeczywiste MCP przez STDIO
(initialize i tools/call). Nie omija brokera ani walidacji. Serwer jest
warsztatem deweloperskim; zwykła dostępność DLL nie wymaga Pythona ani MCP.

## Implementacja i zależności

- [Transport DLL](../native/diagnostic_bridge_transport.inc): lokalny named
  pipe z DACL bieżącego użytkownika, potwierdzeniem SID klienta, ograniczonym
  wejściem/wyjściem i czasem oczekiwania. Wątek IPC nie czyta GUI.
- [Autoryzacja](../native/diagnostic_bridge_authorization.inc): osobna sesja,
  identyfikator żądania, termin i niezmienny pin konkretnej akcji.
- [Broker workera](../native/diagnostic_bridge_worker.inc): stan publicznego
  menu oraz obu części Twórców, przygotowanie akcji i świeży ACK.
- [Serwer i instrukcja](../tools/mcp_eu5/README.md): standardowa biblioteka
  Pythona, transport i kontrola pochodzenia, pojedynczy klient terminalowy.

Sześć narzędzi to `eu5_status`, `eu5_metadata`, `eu5_focus_game`,
`eu5_open_credits`, `eu5_back_from_credits` oraz `eu5_request_status`.
Nie ma parametrów adresów, callbacków, klawiszy, współrzędnych ani startu gry.
Metadane nie zawierają dokumentu, konta, edytorów ani zapisów.

Klient wymaga dokładnie jednego procesu EU5; sprawdza ścieżkę i czas
utworzenia, ścieżkę załadowanego Core, EXE oraz 4 własne pliki wobec manifestu.
PID właściciela pipe musi odpowiadać temu procesowi. To kontrola pochodzenia
plików i modułu, nie hash bajtów zmapowanego kodu.

Worker pozostaje jedynym odbiorcą `poll_ok_activation()`. Wyniki diagnostyczne
są wydzielone przez sesję i serial; zwykłe wyniki trafiają do dotychczasowych
kontrolerów. Żądanie diagnostyczne nie udaje klawisza: `key_tick` pozostaje
zerem, a dedykowany bilet jest sprawdzany przy post, odbiorze i przed
zdarzeniem na HWND. Termin przyjęcia wynosi 2 s, kolejki 500 ms, oczekiwania
na ACK 3 s od dispatch; czas nie odnawia się przy kolejnych odczytach.

Aktor używa istniejących bramek widoczności, modalności, fokusu, pickera,
pauzy i generacji. Trzy odmowy wyłącznie w diagnostycznym zakresie TLS
zatrzymują ścieżki nieznanego fokusu/modalności przed odczytem prywatnego
konta. Zwykła obsługa zachowuje dotychczasową ścieżkę.

Stan Twórców obejmuje `JominiFrontEndCreditsView` i `JominiCreditsWindow`:
wzajemne członkostwo rodzic–dziecko, typ, kontekst, korzeń, flagi i końcowe
powtórzenie. Odczyt ogranicza się do bezpośrednich dzieci znanych korzeni
oraz `_layer_`; limit 2048 elementów, bez skanu całej pamięci lub poddrzew.
Brak obiektu jest stanem nierozstrzygniętym, a nie dowodem ukrycia.
Otwarcie może utworzyć brakujące okna; powrót wymaga ukrycia tych samych
obu obiektów oraz ponownego potwierdzenia menu. ACK nie zależy od parsowania
pełnego tekstu dokumentu. Bez zlecenia diagnostycznego broker nie odczytuje GUI.

Krótkie inline nazwy rodzeństwa `_layer_` są dokładną listą
`topbar`, `bottom`, `middle`, `top`, `debug` z dwóch istniejących pełnych
próbek: `20260927-142039-520-scene-tree.json` oraz
`20260927-175200-469-window-visibility-A.json` w `build/reports`.
Nie uogólniono tego na dowolny uszkodzony wskaźnik nazwy.

## Wynik i utrata połączenia

`queued` i `dispatched` nie oznaczają sukcesu. `acked` wymaga świeżego
potwierdzenia GUI. Timeout po zdarzeniu pozostawia niepotwierdzony skutek
i zatrzymuje dalszą aktywację. Pauza lub utrata fokusu nie zwalnia pamięci
żądania, dopóki aktor może jej używać; wynik jest odbierany tylko raz.

Po utracie odpowiedzi wolno pytać o ten sam `request_id`; nie ponawiać
mutacji pod nowym ID. `not_found` nie dowodzi braku skutku. Rozłączenie
klienta nie cofa przyjętej akcji: DLL zachowuje własność do zakończenia.
Historia 128 ID nie usuwa starych wpisów w ramach sesji; po wyczerpaniu
odmawia nowych. Każde połączenie pipe przenosi jedno polecenie i odpowiedź.
Nieświeże metadane zwracają `fresh:false`, bez dawnych flag GUI.

`eu5_focus_game` jest osobną jawną akcją. Klient może jednokrotnie przekazać
posiadane prawo aktywacji dokładnemu PID przez `AllowSetForegroundWindow`;
DLL jednokrotnie prosi przez `SetForegroundWindow`, po czym sprawdza wynik.
Odmowa daje `needs_user_focus`, bez syntetycznego wejścia, `AttachThreadInput`,
zmian ustawień Windows lub automatycznego otwierania panelu.

## Sprawdzenia

Serwer: 22 końcowe testy protokołu/proweniencji/MCP PASS. Osobno 4 próby
rzeczywistego named pipe własnego procesu PASS poza sandboxem; transport
WinAPI nie zmienił się później. Sandbox nie udostępniał pipe nawet własnemu
procesowi, więc ten sam zestaw powtórzono po zgodzie. Odczyt katalogu
6 narzędzi przez rzeczywisty STDIO również PASS. To nie był jeden przebieg
26 testów ani pomiar EU5.

[Builder](../tools/Build-EU5DiagnosticBridge.ps1) sprawdza zgodność z bazą
542F funkcji `inspect_object`, `read_menu`, `build_menu_from_found`, całych
`credits_back.inc` i `credits_content.inc` oraz `menu_activation.inc` po
odjęciu wyłącznie trzech jawnych odmów diagnostycznych. Archiwizuje hashe
źródeł przed/po, compiler, logi, Core i wynik `-Werror`.
Core 1403 przeszedł `-Werror` i 4413 sprawdzeń: bridge 171, navigation 1468,
activation 2014, roots 32, account 83, tooltip_settings 645.
[Artefakt i pełne logi](../build/reports/diagnostic-bridge-artifact-14037AC1F055-20261028.json).
Sześć dowodów zgodności czytnika 542F przeszło. Instalacja sprawdziła
zamkniętą grę, EXE i 4 własne pliki; kopia 542F oraz manifest:
`build/inprocess-backups/20261028-062054-651`.

## Granice odbioru i obsługa

MCP nie zastępuje oceny NVDA ani fizycznej drogi skrótów. Klawisze pozostają
bez zmian: menu strzałkami i Enter; Twórcy Home/początek, End/Wstecz,
Enter/Wstecz oraz Escape/powrót. Ctrl+Shift+F12 nadal pauzuje nawigację.
Użytkownik ocenia czytanie i wygodę. Asystent wykonuje czynności pomiarowe
w rozpoznanych kontraktach. Nie dodano obsługi kolejnych okien, kampanii,
konta, profilu sterowania, OCR, aktualności ani przewijania napisów.

Na etapie testów bez gry EU5 nie jest potrzebna. Próbę runtime należy
przeprowadzić dopiero po przetestowaniu i instalacji artefaktu.

## Próba 63 i nowy zakres pracy

[Start 63](../build/reports/diagnostic-bridge-start-20261028-63.json) wykonał
jedno zatwierdzone uruchomienie, z potwierdzeniem PID, creation i załadowanego
Core 1403. [Wyniki MCP](../build/reports/diagnostic-bridge-pilot-20261028-63.json)
zawierają publiczne metadane i surowy zapis terminala STDIO (z sekwencjami
formatowania ConPTY). Odczyty poza sandboxem potwierdziły świeże menu,
ukryte oba człony Twórców, brak pauzy i zajętości. Sandbox ukrywał proces
oraz przekierowywał LOCALAPPDATA; jego game_not_running nie dowodził crasha.

Żądanie focus_game zakończyło się rejected/needs_user_focus. Nie wysłano
open_credits ani back_from_credits. Computer Use wskazało istniejące okno,
ale broker nadal widział brak OS fokusu; później użytkownik przerwał
Computer Use fizycznym Escape. Zakończono tymczasową sesję serwera
terminalowego. Konfiguracja MCP pozostała zarejestrowana. Brak nowego
odbioru NVDA i dowodu wykonania akcji.

Użytkownik następnie zlecił pracę bez aktywnego okna EU5 jako wariant
preferowany. Stała zgoda na kontrolowanie gry przez MCP podczas zleconych
prac została zapisana w AGENTS, obok zgody na edycje projektu. Nie potrzeba
potwierdzania każdego przygotowanego polecenia. Oddzielny start gry i edycje
poza projektem zachowują własne zgody; systemowy sandbox może nadal
wymagać dopuszczenia samego procesu serwera.

Przygotowywany wariant zachowuje globalną ścieżkę fizycznej klawiatury.
Wyłącznie diagnostyczny bilet przypina jednoznaczne HWND i wątek, sprawdza
ich stan przed post, na aktorze i przy ACK. Kontrole silnika (kontekst,
modalność, fokus GUI, picker, rodzice i tożsamość) pozostają bez zmian.
Sam transport wiadomości do wskazanego HWND nie wymaga używania bieżącego
okna foreground; jest to przesłanka projektu, nie dowód zachowania EU5.
Źródła Win32: [kolejki wiadomości](https://learn.microsoft.com/en-us/windows/win32/winmsg/using-messages-and-message-queues)
i [GUITHREADINFO](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-guithreadinfo).

Źródła zmieniane względem 1403 zachowano przed edycją w
`build/diagnostics/diagnostic-bridge-v1-source-20261028`. Wariant następnie zbudowano i zainstalowano jako 0217; wynik poniżej.

## Core 0217 i sprawdzenie 11 listopada 2026

Core `0217A895BEA7BD984649855BAA1688249A059CBA93BEE069FF500E75C2410F02`
został zbudowany i zainstalowany 28 października. Zachowano kopię 1403
w `build/inprocess-backups/20261028-065955-774`; wcześniejsza kopia
oryginalnego 542F to `build/inprocess-backups/20261028-062054-651`.
[Artefakt 0217](../build/reports/diagnostic-bridge-artifact-0217A895BEA7-20261028.json):
Core `-Werror`, bridge 258, navigation 1468, activation 2014, roots 32,
account 83, tooltip_settings 645 — razem 4500 sprawdzeń PASS.
Nie powtarzano tych testów 11 listopada.

[Osobny predykat okna](../native/diagnostic_bridge_window.inc) przypina
jednoznaczne HWND i wątek własnego procesu, ponownie sprawdza widoczność,
enabled, brak minimalizacji, właściciela, modalności i capture. Active/focus
wątku mogą być NULL albo tym samym oknem. Wariant dotyczy wyłącznie
poprawnego biletu diagnostycznego; fizyczna ścieżka klawiatury zachowuje
pierwotny predykat fokusu. Pauza, generacja, terminy, walidacja silnika
i ACK obu części Twórców nadal obowiązują. Wymagany jest wcześniej
rozpoznany kontekst menu; nie dodano discovery całej pamięci.

Maski observed_phases/foreground_phases zapisują trzy próbki:
1 = admission, 2 = wejście do dopuszczonego callbacku, 4 = ACK GUI.
Nie są ciągłym pomiarem ani próbką dokładnie pomiędzy press/release.
Logowanie zbiorczego wyniku następuje poza końcową drogą zdarzenia.
Testy obejmują też stop ustawiony podczas odczytu ACK.

Próba startu 64 została przerwana; 11 listopada brak jej znacznika
wykonania i raportu startu. Nie traktować jej jako pomiaru runtime.
[Odczyt okna w poprzedniej sesji](../build/reports/diagnostic-background-window-evidence-20261028-63.json)
potwierdził w dwóch spójnych próbkach jedno widoczne, enabled,
niezminimalizowane okno główne, jeden wątek i OS foreground poza grą;
active/focus/capture/menu/move/caret były NULL. To przesłanka dla nowego
predykatu, bez wykonania akcji w tle.

11 listopada wykonano rzeczywiste narzędzie `eu5_status` w rozmowie Codex.
Serwer odpowiedział `unavailable/game_not_running`. Sześć narzędzi jest
zarejestrowanych i dostępnych; nie potrzeba klienta terminalowego do ich
zwykłego wywoływania. Odczyt dysku potwierdził zgodność czterech własnych
plików z manifestem, ale nowy EXE ma SHA256
`DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`,
272090232 B i Steam build 26377361. Manifest/serwer nadal wymagają
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
FileVersion 1.0 nie rozróżnia tych dwóch kompilacji.

Samo `Provenance.install()` wywołano odczytowo bez gry: odmowa
`exe_hash_mismatch`. [Raport świeżych danych](../build/reports/mcp-check-20261111.json).
Nie uruchomiono EU5, nie wysłano akcji ani nie zmieniono DLL/konfiguracji.
Przegląd źródła zgodnego z artefaktem 0217 potwierdził dodatkową odmowę
w `EU5AccessAutoRun`: `exact_game_hash()` odrzuci nowy EXE przed NVDA,
hookiem klawiatury i `db_start()`. Pipe wtedy nie powstanie. To dowód
z kodu, nie dzisiejszy pomiar uruchomionej DLL.

Odczyt i działanie DLL z nowym EXE wymagają nowego kontraktu zgodności;
sama podmiana dozwolonego hasha nie wystarcza. Próba sterowania MCP w tle
i odbiór NVDA pozostają niepotwierdzone. Gra nie jest potrzebna do tego
zakończonego sprawdzenia.
# Aktualizacja z 12 listopada 2026

Zainstalowany CoreBBFD dla DB67 ma tag `DB67-stage-tester-v2-20261112`.
Świeży serwer MCP wiąże go z exact EXE DB67; protokół i sześć poleceń
pozostają. [Testy28/28](../build/reports/mcp-db67-tests-20261112.json)
dotyczą własnego procesu/pipe. Dodany [adapter testera](tester-db67-20261112.md)
obsługuje fizyczne klawisze; nie dodano polecenia MCP zamknięcia testera.
Sterowanie menu/Twórcami przez MCP nadal wymaga osobnego ACK runtime.

Świeży klient w sesji55BC potwierdził pochodzenie i odczyt menu; jedno
open_credits dało rejected/picker_refused przed zdarzeniem. Nie ponowiono
akcji. [Diagnoza i poprawka BBFD](tworcy-odmowa-db67-20261112.md) uzupełnia
dokładny typ FlowContainer. Skutek akcji/MCP w tle wBBFD pozostaje do próby.

