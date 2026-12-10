# Tooltipy — panel, wspólny silnik i źródła, 8 października 2026

## Bieżący wynik

9 października CoreFEC5 z [całą operacją panelu na HWND](../build/reports/tooltip-hwnd-ui-contract-20261009.md)
jest zainstalowany i załadowany w sesji13084 po nowej jednorazowej zgodzie.
Core Werror/hwnd_ui410/controller391/navigation795 PASS. Poprzedni Core0FE2
pobierał dokumenty i potwierdzał CURRENT na HWND, ale worker receipt
kończył BUSY/TIMEOUT; użytkownik potwierdził limit czasu. Nowa trasa używa
świeżych danych w tym samym callbacku, bez ponowienia native aktora.
Użytkownik potwierdził działanie tooltipów Grafiki. Log sesji13084 zawiera
dwa udane otwarcia i zamknięcia panelu; oba dokumenty mają links0.
Rzeczywiste dziecko nadal niepotwierdzone. Na „Zamknij, przypisanie1”
odmowa następuje w źródle ST_INPUT_SLOT przed aktorem. Gotowa poprawka B626
ma test645 i pomiar obu slotów; użytkownik odłożył próbę Sterowania.
Nowszy Core971A zawiera również osobny [proof lobby](../build/reports/tooltip_engine_lobby-thread-contract-20261009.md),
bo stary adapter dopuszczał tylko FrontEnd. Ghidra i odczyt tożsamości lobby
zakończone, Core Werror/testy100/816 PASS; instalacja i próba NVDA oczekują.
Remap/capture pozostają wyłączone.
Aktualna instalacja, pochodzenie pomiarów i następny krok są w STATUS.

## Historia przed naturalną trasą GUI

Core82C8 z [własnym modelem roota](../build/reports/tooltip_engine_root-model-contract-20261008.md)
i [rozpoznanym callbackiem TEXT](../build/reports/tooltip_engine_captured-visibility-contract-20261008.md)
przeszedł Core Werror/silnik301 i został zainstalowany. Start20/PID47220
po nowej zgodzie; dokładną instalację i kopię podaje najwyższy STATUS.
Użytkownik po Alt+T słyszy nieobsługiwany format lub źródło. Dwa żądania
COMPLETE/UNCONFIRMED stage280 nie dotarły do factory ani odświeżania.
Świeże sondy potwierdzają dodatkowy nierozpoznany helper event4.
[Ghidra, pomiar i minimalna delta](../build/reports/tooltip_engine_root-event4-contract-20261008.md)
domykają tę konkretną gałąź bez dopuszczenia innych zdarzeń.
Delta Core3C1A przeszła Werror/silnik313. Zainstalowano ją po zwykłym
zamknięciu i świeżej kontroli plików, z kopią do82C8. Start21/PID53916
po nowej zgodzie; załadowany moduł potwierdzony. Odebrana próba użytkownika
nadal daje odmowę. [Siedem żądań PID53916](../build/reports/tooltip-runtime-requests-53916-134359532571822597.txt)
ma COMPLETE/UNCONFIRMED: pierwsze dla każdego z dwóch źródeł stage280/expr0,
pięć późniejszych stage275/expr5. Env0/source_failure0, bez timeoutu
i dokumentu. Trwa analiza całego settera i zdarzeń geometrii8/5;
nie wdrożono ich poprawki. Panel, odczyt, Escape i zagnieżdżenia nadal
niepotwierdzone runtime/NVDA.
Nowszy Core27DF z dokładną diagnostyką modeli350–367 i storage/hidden380/381
przeszedł Core Werror/silnik381 PASS i został zainstalowany po zwykłym
zamknięciu i kontroli plików. [Kontrakt diagnostyki](../build/reports/tooltip_engine_root-reasons-contract-20261008.md).
Dziedziczy ścisły wyjątek ukrytego Box, który nie obejmuje całego tooltipu.
[Native Show/full update/Hide](../build/reports/tooltip_engine_native-open-contract-20261008.md)
pozostaje niewłączone. Metadane191 węzłów i celów17 listenerów były stabilne;
nie dowodzą wykonania otwarcia ani odczytu. Kolejny krok i aktualny build
zawsze w [STATUS](../STATUS.md). Próba27DF nadal odmówiła: pierwsze
żądania381/expr0, późniejsze330/expr35, env0/source_failure0; bez dokumentu.
Fazowa alternatywa oparta o naturalny update GUI nie jest jeszcze wdrożona.

## Wcześniejsze etapy implementacji

Przygotowano obsługę Alt+T, panel dwóch list i stos podpowiedzi oraz
integrację ze wspólnym silnikiem EU5. Celem jest rozwiązywanie rzeczywistych
odnośników przez registry gry, bez pisania gettera body dla każdego typu
podpowiedzi. Ten raport rozdziela kod, fixtures, statykę Ghidry i odczyt
sondą. Ówczesny Core `4913C5EEFB25…` był skompilowany i zainstalowany.
**Próba Alt+T w poprzedniej sesji PID50648 zakończyła się odmową. Zwykłe
zwolnienie Alt dało zmianę źródła; przytrzymanie Alt pozwoliło przejść
transport, lecz silnik zwrócił nieudany odczyt i zero fragmentów. Panel
i jego odsłuch NVDA nie mają jeszcze potwierdzonego odbioru.**
Pomiar dwóch zgodnych snapshotów wykazał191 węzłów i33 puste TEXT:
dotychczasowy updater3141440 obsługiwał tylko pustą listę48, nie właściwości
tekstu8F w listach0/18/30. Poprawka wspólnego odświeżenia oraz zwolnienia
Alt przeszła kompilację Werror i test silnika194; polityka558, transport223
i nawigacja620 PASS przed końcową wąską bramką renderera, bez późniejszej
zmiany tych źródeł. [Kontrakt odświeżania](../build/reports/tooltip_engine_refresh-contract-20261008.md).
CoreD532 ma kopię do wycofania do3B87 w `build/inprocess-backups/20261008-042228-555/`.
Sesja PID52560/start18 zatrzymała nawigację po otwarciu Ustawień przed
wykonaniem Alt+T. [Poprawka odzyskiwania grafu](../build/reports/frontend-settings-recovery-regression-20261008.md)
przeszła Core Werror/test646 i jest w Core4913. Kopia do D532:
`build/inprocess-backups/20261008-043708-410/`. Sesja PID15228/
creation134359006515963239 (start19): użytkownik potwierdził nawigację
Ustawień, lecz zwykłe Alt+T nadal odmówiło zmianą źródła. [Log](../build/reports/tooltip-runtime-requests-15228-134359006515963239.txt):
COMPLETE/engineSTALE, stage71 po dwóch refreshach albo stage215, env0/
source_failure0, bez timeoutu i dokumentu. Trwa wąski pomiar wewnętrznych
warunków prefaba. Odbiór panelu i zagnieżdżeń nadal niepotwierdzony.
[Diagnoza i pochodzenie pomiarów](../build/reports/tooltip-timeout-diagnosis-20261008.md).

Zakres pozostaje przed kampanią: dostępne menu, Ustawienia i mapa wyboru
kraju. Nie dodano startu kampanii, ruchu myszy, OCR ani remapu sterowania.
Punktem wyjścia są [ustalenia z 7 października](tooltipy-punkt-startowy-20261007.md)
i [uzgodniony interfejs](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia).

## Obsługa przygotowana w kodzie

| Klawisz | Wynik w warstwie dostępności |
| --- | --- |
| Lewy Alt+T | Pobranie podpowiedzi aktualnego elementu, przy potwierdzonym wolnym skrócie. W otwartym panelu powtórzenie bieżącej pozycji. |
| Tab / Shift+Tab | Przejście między listami „Treść podpowiedzi” i „Podpowiedzi z treści”. |
| Góra / Dół / Home / End | Wybór i odczyt fragmentu lub odnośnika. Każda lista zachowuje własną pozycję. |
| Enter w treści | Powtórzenie fragmentu. Nie aktywuje elementu gry. |
| Enter na odnośniku | Pobranie wskazanej podpowiedzi jako kolejnej warstwy; bez automatycznego pobierania dalszych dzieci. |
| Escape | Zamknięcie jednej warstwy i odczyt zachowanej pozycji rodzica. Z ostatniej warstwy powrót do źródłowego elementu i obszaru. Podczas oczekiwania na pierwszy odczyt — anulowanie. |
| Ctrl+Shift+F12 | Dotychczasowa pauza nawigacji; unieważnia widok podpowiedzi. |

Otwarcie ogłasza „Podpowiedź: [rzeczywisty podpis]”, obszar treści i jej
pierwszy fragment. W tekście zachowane są akapity i puste wiersze, bez
„Tekst” przed każdą linią. Druga lista zawiera wszystkie rozpoznane
odnośniki w kolejności wystąpienia, również wielokrotne wskazania tego
samego celu. Każda warstwa zachowuje obszar i obie pozycje.

„Ten element nie ma podpowiedzi” oznacza potwierdzony brak. „Brak
podpowiedzi w treści” oznacza poprawny dokument bez odnośników.
Nieobsługiwany format, limit, nieaktualne źródło, timeout lub nieudane
pobranie dają odrębne odmowy. Nieudane otwarcie dziecka pozostawia rodzica,
o ile jego źródło i dokument nadal przechodzą walidację.

Escape z panelu jest obsługiwany tylko przez ten panel; nie zamyka
równocześnie Ustawień ani lobby. Powrót ogłaszany jest po świeżym
potwierdzeniu celu. Zmiana modelu/ekranu, obca modalność, utrata fokusu
lub pauza unieważnia stos zamiast odtwarzać stary widget.

## Parser i model dwóch list

[tooltip_document.h](../native/tooltip_document.h),
[tooltip_document.c](../native/tooltip_document.c) oraz
[tooltip_controller.inc](../native/tooltip_controller.inc) nie wywołują
gry ani NVDA. Kontroler otrzymuje callbacki walidacji, żądania root/dziecka,
prywatnej mowy i potwierdzonego powrotu. Żądania mają serial i ticket;
spóźniony wynik po zmianie pozycji, obszaru lub anulowaniu nie otwiera
nowej warstwy. Przyjęcie mowy przez API jest oddzielne od wyniku modelu.

Parser przechowuje pełny surowy i oczyszczony dokument. Rozpoznaje źródłowe
`#TOOLTIP:` i renderowane U+0015 oraz znane wrappery stylu używane przez
istniejący publiczny reader mapy. Usuwa wyłącznie rozpoznane znaczniki,
zachowując ich treść. Nieznany styl, ikona lub znak kontrolny odmawia
całego odczytu; nie zamienia nierozpoznanego dokumentu w pustą listę.

Każdy odnośnik ma podpis oraz dokładny surowy header **bez `TOOLTIP:`**.
Do resolvera trafia cały header, np. `TYPE,target,override` lub
`TYPE,a|TYPE,b`, z zachowaną metadaną DATA/ROWLIST. Pomocnicze spany type
i target nie są zgodą na redukcję do pary ani wybór własnego gettera.
Własny parser rozpoznaje format; o rzeczywistym typie i modelu rozstrzyga
dynamiczne registry silnika.

Zachowanie metadanej nie oznacza obsługi każdej jej semantyki. Trzecie pole
oraz descriptor+18 są dodatkową lokalizowaną treścią TooltipText;
czwarte pole może zmieniać prefab. W bieżącym kodzie dziecka pełny parser
gry obsługuje compound/token/override/ROWLIST i dodatkową literalną treść,
której aktualny binding oraz readback są wymagane. DATA pozostaje jawną
odmową do potwierdzenia ABI payloadu.

Limity modelu: 32768 WCHAR bufora dokumentu wraz z terminatorem, 512
fragmentów, 128 odnośników, 32 poziomy wrapperów i 16 warstw panelu.
Header ma do 4096 WCHAR, pomocniczy typ do 96, target do 2048, a podpis
warstwy bufor 256 WCHAR. Przekroczenie limitu odmawia; nie publikuje
uciętego dokumentu ani częściowej listy odnośników.

## Wspólny aktor silnika i transport HWND

[tooltip_engine.inc](../native/tooltip_engine.inc) opiera się na
[kontrakcie Ghidry i niezależnej kontroli instrukcji](../build/reports/tooltip_engine_contract-20261008.md).
Dotyczy dokładnego EXE SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.
Nie należy przenosić ABI ani RVA na inną wersję.

- Root korzysta z rozpoznanej własnej właściwości źródła i własnego
  `STooltipData`, z poprawnym inicjalizatorem i destructorem. Nie wykonuje
  zwykłego Entera, hit-testu ani syntetycznego hover.
- `CJominiTooltipManager::1F4BB10` nie jest czystym getterem: może
  wykonać Show przy pierwszym żądaniu. Przegląd odrzucił użycie tej funkcji.
  Bieżący kod dziecka używa niższego pełnego buildera C35DC0 na prywatnym
  resident manager-view z rzeczywistym registry oraz własnym cache na
  głębokość. Builder C36320 otrzymuje kompletny rzeczywisty nagłówek oraz
  actual TEXT źródłowej treści. Nie ma whitelisty getterów body osobno
  dla krajów, religii, kategorii itd. [Kontrakt dziecka](../build/reports/tooltip_engine_game-child-contract-20261008.md)
  rozdziela Ghidrę, instrukcje, fixtures i brak odbioru runtime.
  C348E0 tworzy ExtraTooltipInfo we własnym resident ownerze i wiąże
  rzeczywiste dynamiczne ExtraTooltipInfoID oraz ContextMenuID. Pełne
  natywne update/Show/UIAction nie są wykonywane. Wymagany jest świeży
  readback modeli i tekstu; UIAction oraz więcej niż jedna sekcja odmawiają.
- Custom prefab wymaga związania ze źródłem i aktualnym cache. Aktor
  ewaluuje rozpoznane wyrażenia na HWND i kopiuje pełne ograniczone
  drzewo publicznych TEXTów. Warunkowa widoczność pochodzi z evaluated
  BOOL; sama alpha, RTTI lub `visible_at_creation` nie jest dowodem.
  Badanie poprawki8 października rozróżniło runtime property306 od
  tokenu307 oraz od callbacków tekstury/modyfikatora. Ich właściwość
  `visible` nie jest widocznością widgetu. Docelowy odczyt potomków
  uwzględnia też końcowy stan po natywnym callbacku zmiany tekstu;
  nie wolno zastępować go samą wcześniejszą wartością BOOL.
- Odczyt odmawia przy zajętym natywnym stosie kandydatów. Nie dodaje do
  niego własnego popupa. Własny cache po ewaluacji jest ukrywany
  rozpoznaną metodą gry, przy zachowanej własności.
- `tte_document_current` sprawdza na wątku nawigacji pełny zachowany
  snapshot, surowy tekst, warunki, cache i źródło bez natywnych wywołań.

Wspólny cache gry reużywa ukryty prefab o tym samym szablonie. Dlatego
każda głębokość ma własny resident vector ze stałymi 8 wierszami; rodzic
nie jest nadpisywany przez dziecko. Native wrappery pozostają własnością
tych ograniczonych cache do wyjścia z procesu. Brak niepotwierdzonego
destruktora lub powiększania wektora; pełny cache albo zmiana jego
context/manager daje odmowę. Root 0 i dzieci 1–15 odpowiadają 16 warstwom.
Model TooltipInfo wymaga rzeczywistego stabilnego pustego sentinela
manager+88; zajęta informacja natywnego hover/candidate odmawia.

Samo wywołanie void InfoBind nie potwierdza związania modelu. Po nim
aktor odczytuje rzeczywisty supply prefaba i wymaga dokładnie jednego
rekordu dynamicznego typu TooltipInfo, z tagiem 1 i bezpośrednim
wskaźnikiem równym potwierdzonemu sentinelowi. Dokument zachowuje pełny
rekord 64 B, nagłówek jego wektora i snapshot sentinela 24 B. Dwa odczyty
dokumentu oraz późniejsza walidacja workera ponawiają ten dowód bez
natywnych wywołań. Padding sentinela jest zachowany i sprawdzany pod
kątem zmiany; nie musi być zerowy.

Wariant Any-converted z tagiem 3 ma niepotwierdzony ABI konkretnego
payloadu i odmawia całego dokumentu. To samo dotyczy obcego wskaźnika,
duplikatu modelu, niezainicjalizowanego typeID `FFFFFFFF`, przekroczenia
limitu 128 rekordów i zmiany zachowanego modelu. Stabilny manager+88
nie zastępuje odczytu modelu faktycznie związanego z prefabem.

[tooltip_transport.inc](../native/tooltip_transport.inc) to resident
`WH_GETMESSAGE` na dokładnym HWND/thread gry, oddzielny od zwykłych
akcji. [Kontrakt transportu](../build/reports/tooltip-transport-contract-20261008.md)
opisuje stany queued/executing/done oraz własność pamięci. Żądanie ma
500 ms na przyjęcie pierwotnego fizycznego klawisza i wejście aktora.
Rozpoczęty odczyt ma osobny, nieodnawialny budżet 2000 ms oraz granicę
2500 ms od klawisza. Guardy są przed i po odczytach oraz
wywołaniach. Timeout nie przerywa już trwającego synchronicznego native
call; odrzuca jego wynik po powrocie. Snapshot i callback opaque pozostają
żywe oraz niezmienne do rzeczywistego zakończenia callbacka i odbioru
wyniku. Spóźniony token nie uruchamia nowego żądania.

Wąski proof [źródła Ustawień](../native/tooltip_settings_source.inc)
porównuje dwa świeże odczyty zachowanych zależności: rzeczywistego TEXTu
i jego typed binding, wybranej strony/grupy/entry, control/value,
przodków, powierzchni, modalności i fokusu. Dla opcji zachowuje również
CUTF8String entry+20: nagłówek i pełną treść inline lub wskazanego bufora.
Zmiana samego opisu unieważnia źródło nawet przy niezmienionym tytule
i wartości. Opis służy tylko do walidacji, nie do budowania panelu ani
logów. Własny resident proof ma limit 512 zakresów i 96 KiB danych;
przekroczenie limitu odmawia.

Pełny proof zostaje przed aktorem i po cleanup; nie jest powtarzany dla
każdego węzła. Wąska walidacja nie skanuje wszystkich stron, grup ani
entries. Pomija zamierzone skutki własnego buildera, takie jak cached
prefab i geometry Any/refcount, zachowując istotną tożsamość/model/surface.
Nie ma TTL ani zapamiętanego BOOL jako substytutu świeżej walidacji.
[Diagnoza timeoutu FAEB](../build/reports/tooltip-timeout-diagnosis-20261008.md)
opisuje stwierdzone powielenia oraz zakres nowych metadanych czasu.
Profil QPC zapisuje wyłącznie liczby: count/sum/max sprawdzeń źródła
transportu i zakończonych ewaluacji wyrażeń, cały actor oraz CallNextHookEx.
Sprawdzenia źródła obejmują wrapper transportu i dwa pełne proofy;
zagnieżdżone sprawdzenia adapterów pozostają częścią całego czasu aktora.
Timeout ma osobny komunikat, a wynik po przekroczeniu budżetu jest
odrzucany. Sam numer etapu nie jest pomiarem czasu native expression.

Silnik ma osobne ograniczenia: 1024 widgety, głębokość 32, 256 dzieci
w węźle, 128 wyrażeń w węźle, 128 segmentów TEXT i bufor 32768 WCHAR.
Istniejący reader pojedynczego actual TEXT ma limit 8192 bajtów UTF-8;
nie obcina treści, lecz odmawia większego segmentu.
Mieszany wynik prefab + osobny text/callback, nierozpoznany override
lub niekompletny extra-text odmawia zamiast pomijać część treści.

## Źródła i powrót

[tooltip_access.inc](../native/tooltip_access.inc) łączy panel, fizyczny
skrót, snapshot źródła i aktor. Zwykła obsługa pozostaje w DLL procesu
EU5. NVDA Controller Client jest wyłącznie kanałem prywatnej mowy;
treść nie trafia do logów. Logi metadanych nie dowodzą odsłuchu.

Ustawienia korzystają ze świeżego dokumentu strony i rzeczywistego
title TEXT opcji; zakładki i stopka z rozpoznanych przycisków. Własne
elementy warstwy dostępności bez widgetu nie dostają sztucznego źródła.
Menu wymaga rzeczywistego przycisku z aktualnego modelu/GUI.

[tooltip_map_source.inc](../native/tooltip_map_source.inc) mapuje bieżący
obszar i pozycję lobby na rzeczywiste źródło:

| Pozycja mapy | Źródło |
| --- | --- |
| Zakładka kraju | Rozpoznany przycisk zakładki z aktualnym podpisem. |
| Zwykła treść/pary podpis–wartość | Aktualnie czytany value TEXT; podpis jest osobno walidowany. |
| Kategoria Zawartości | Rozpoznany przycisk kategorii i jej aktualne podpis/licznik/stan rozwinięcia. |
| Dziecko rozwiniętej kategorii | Name TEXT wyłącznie po pełnym `mcc_child_binding_sample`, z prawdziwym Item801 i parą Name/Type. |
| Dodatkowy licznik Podsumowania | Rzeczywisty value TEXT, z walidacją kategorii i wcześniej pobranego podpisu. |
| Przyciski Rozpocznij / Lista krajów / Wstecz | Rzeczywisty przycisk z istniejącym guarded readerem. Sam odczyt nie wykonuje jego akcji. |
| Własne drzewo kontynentów/subkontynentów/krajów | Źródło `UNCONFIRMED`: model wiersza nie ma potwierdzonego widgetu/headeru tooltipa, więc Alt+T nie jest przejmowane. Nie tworzymy `COUNTRY,id` z nazwy lub ID. |

`TtmFrozenProof` jest własną kopią MapDocument, a dla panelu kraju także
MpCountrySource/MpCountryPanelDocument i wymaganych dowodów Podsumowania.
HWND nie odwołuje się do heap workera. Walidacja zachowuje tożsamość
lobby, kraju, strony, itemu, ścieżek, modalności i pełnego surowego TEXTu.
Pole engine actual_TEXT/prefab jest walidowane przez silnik, niezależnie
od pinów root adaptera. Długi tekst nie staje się uciętym podpisem;
bez krótkiego podpisu można użyć potwierdzonej nazwy bieżącej zakładki.

Podczas otwartego/pending panelu integracja przejmuje własną nawigację
i nie przekazuje klawiszy do kontrolera źródłowego. Dlatego worker nie
zmienia wirtualnej pozycji MapUi równolegle do frozen proof. Fokus/pauza
mają dodatkowy atomic guard. Przyszły adapter dopuszczający niezależną
zmianę pozycji musi dostarczyć żywą generację tych zmian.

Jeżeli potwierdzony root nie ma własnego popupa, a źródło jest rzeczywistym
publicznym TEXT, można pobrać pełny aktualny tekst tego elementu i jego
odnośniki. Widok nosi wtedy nazwę „Podpowiedzi w tekście elementu”. Nie
udaje body nieistniejącego popupa. Parser musi potwierdzić odnośniki;
nieobsługiwany format i limit pozostają odrębnymi błędami.

## Sprawdzenia i zakres dowodu

Najnowszy wspólny batch z 8 października obejmował politykę, transport,
silnik i nawigację oraz kompilację Core z `-Wall -Wextra -Werror`.
Po konkretnej poprawce niezależnego renderera ponowiono Core i silnik.
Wszystkie sprawdzenia przeszły. Parser, kontroler, proofSettings i bindings
mają wcześniejsze udane wyniki; ich niezmienionych testów nie powtarzano.
Fixtures nie są pomiarem natywnego aktora w grze ani oceną NVDA.

| Sprawdzenie | Potwierdzony wynik | Co obejmuje |
| --- | --- | --- |
| `tooltip_document_selftest.c` | 253 PASS, 0 błędów, wcześniejszy przebieg | Markup źródłowy/renderowany, pełne headery/override/wiele targetów, metadane, nieznany i uszkodzony format, limity, stos i zachowanie pozycji, stale parent. |
| `tooltip_controller_selftest.c` | 208 PASS, 0 błędów, wcześniejszy przebieg | Dwie listy, prywatna mowa, asynchroniczne tickets/completion, anulowanie, spóźniony wynik, błąd/timeout dziecka, powrót i zachowanie pozycji. |
| `tooltip_key_policy_selftest.c` | 558 PASS, bieżący batch | Własność T-down/up, repeat, injected, modyfikatory i zachowanie pozostałych klawiszy. |
| `tooltip_key_bindings_selftest.c` | 30 PASS, wcześniejszy przebieg | Bieżące sloty profilu i GUI, kolizje, keymap, zmiana między próbkami. |
| `tooltip_transport_selftest.c` | 223 PASS, 0 błędów, bieżący batch | Kolejka/WinAPI, budżety, lifetime, late token, cancel/SEH, Alt-up przed async update i przyczyny odmowy. Bez prawdziwego hooka/gry. |
| `tools/tooltip_engine_selftest.c` | 194 PASS, 0 błędów, końcowy przebieg | Wcześniejszy czytnik/cache/typed Any oraz cztery listy, scope306, callbacki/renderer, final hidden state, restore100, heap cleanup i SEH. |
| `tooltip_settings_source_selftest.c` | 575 PASS, 0 błędów, wcześniejszy przebieg | Tożsamość źródła i wybranej ścieżki modelu, control/value/tekst, entry+20 inline/heap, powierzchnia/fokus, zmiany między odczytami i limity. Bez natywnych wywołań gry. |
| `inprocess_navigation_selftest.c` | 620 PASS, 0 błędów, bieżący batch | Integracja nawigacji, rzeczywista gałąź LL hooka Alt i istniejące kontrakty kontrolerów. Bez gry i odsłuchu NVDA. |

[Build-EU5Tooltips.ps1](../tools/Build-EU5Tooltips.ps1) wykonał bieżący
build Core oraz wybrane checks; sam nie startuje ani nie instaluje gry.
Wyniki batcha zapisano w
`build/reports/tooltip-*-selftest-20261008.txt`.

Core SHA256 `D5321D92E0CF8A80E0061785E8179AD2B6FBC0F7FD84885CB5DEC52D6B79B340`
został zainstalowany przez `Update-InProcessCore.ps1` po zwykłym zamknięciu
gry. Sprawdzono zgodność EXE oraz manifest wszystkich czterech własnych
plików. Kopia poprzedniego Core i manifestu znajduje się w
`build/inprocess-backups/20261008-042228-555`; umożliwia powrót do Core3B87.
Po nowej jednorazowej zgodzie wykonano start18; sesja ma PID52560
i creation `134358997648767786`. Próba użytkownika Alt+T oczekuje na wynik.
Instalacja i obecność procesu nie dowodzą działania panelu ani odsłuchu.

Historyczna pierwsza próba, Core
`B19A126A9CCA2EA22EC71F2D3FC05C386022AFB10EAC39382729688E452166A6`,
start 15/PID 52084/creation `134358887234585396`: cztery naciśnięcia Lewego
Alt+T w Ustawieniach dały „Nie można odczytać podpowiedzi, źródło się
zmieniło.” Log miał transport `COMPLETE` i silnik `STALE`, bez dokumentu.
Był to zakończony transport z nieudanym pobraniem.

[Odczyt metadanych z tej sesji](../build/reports/tooltip-runtime-metadata-52084-20261008.txt)
nie wykonał zapisów ani wywołań gry i nie zawiera treści podpowiedzi.
Potwierdził rzeczywiste źródłowe TEXTy w tym samym context, pusty stos
kandydatów i cache źródeł oraz stabilny nagłówek callbacków. Functor ma
rozpoznane VT `642DB60`, natomiast jego owner ma VT `62F0648`, podczas
gdy ówczesny kod oczekiwał `642D7C0`. Dalsze ustalenie pochodnego
CTooltipManager poprawiło kontrakt ownera; sonda nie dowodzi działania
późniejszej poprawki.

Kolejna historyczna próba, Core FAEB/start 16/PID 46948/creation
`134358935374317155`, również dała komunikat zmiany źródła. Metadane
wykazały transport `TIMEOUT`, silnik `STALE`, etapy 70/71 i elapsed
2672/2297 ms, bez dokumentu. Przejście wcześniejszej odmowy ownera
pozwoliło dojść do granic ewaluacji. [Diagnoza FAEB](../build/reports/tooltip-timeout-diagnosis-20261008.md)
wykazała wielokrotne pełne skany modelu w walidacji źródła. Etapy oraz
dawny elapsed nie rozstrzygają czasu samego native expression. Bieżący
Core zawiera wąski proof, rozdzielone budżety i profilowanie metadanych;
wynik nowej próby pozostaje niepotwierdzony.

Wcześniejsza ograniczona sonda read-only PID 52592/creation
`134358840315756745` sprawdziła
rzeczywiste Ustawienia i opisy entry+20, bez wywołań gry i bez treści
w raporcie. [Raport opcji](../build/reports/settings-tooltip-option-source-52592-20261008.txt)
zawiera stabilne opisy o zróżnicowanej długości/akapitach i rozpoznane style;
nie dowodzi kompletnego prefab/body uzyskanego przez nowy aktor.

[Pomiar przypisań Alt+T](../build/reports/tooltip-alt-t-runtime-52592-20261008.txt)
w tej samej sesji dał FREE/COMPLETE, potwierdzone SDL T, 358 akcji,
463 sloty klawiaturowe i zero konfliktów profilu/GUI. To wynik z momentu
sondy, nie trwałe pozwolenie. [Checker](../build/reports/tooltip-alt-t-contract-20261008.md)
wymaga świeżych zgodnych próbek podczas obsługi; UNKNOWN lub CONFLICT
nie przejmuje Alt+T. Remap/capture i `SI_INPUT_ACTIONS_ENABLED` pozostają
wyłączone.

## Bieżący status i pozostała próba reprezentatywna

Build i wymiana Core `D5321D92E0CF…` są zakończone. Bieżąca sesja
PID52560 oczekuje na wynik próby użytkownika: Lewy Alt+T na jednej opcji
Ustawień, a po pobraniu dokumentu Dół, Tab i Escape — odczyt, przejście
między listami oraz powrót do opcji. Nie ma jeszcze odebranego panelu
ani potwierdzonego odsłuchu NVDA tej wersji.

Następnie pozostaje jeden rzeczywisty typed child z treści przed kampanią:
pełny odczyt, druga warstwa, Escape do zachowanej pozycji i powrót do
źródła. Osobno należy potwierdzić odmowę po zmianie źródła/fokusu/modalności
oraz brak pozostawionego native popupa.
Nie potrzeba pomiaru każdej kategorii, kraju lub pojedynczej podpowiedzi;
potrzebny jest runtime wspólnego kontraktu oraz ocena wygody NVDA.
