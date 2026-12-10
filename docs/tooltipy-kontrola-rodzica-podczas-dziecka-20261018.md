# Kontrola rodzica podczas odczytu dziecka — 18 października 2026

Poprawka710 jest teraz częścią wspólnego
[Core1E9D z przejęciem pierwszego klawisza Zasad](zasady-gry-pierwszy-klawisz-busy-20261018.md).
Poniższy710 i jego testy opisują wcześniejszy artefakt bez instalacji.

Zakres: utrzymanie rodzica „Podpowiedzi w tekście elementu” w lobby,
gdy nasz rezydentny aktor HWND buduje dziecko. Zależności:
[K-TOOLTIP, K-HWND, K-INPUT, K-BUSY i K-READ](kontrakty-wspolne.md).
Instalacja, wynik sprawdzeń i jeden następny krok wyłącznie w STATUS.

## Próba D0C4 i odczytowe potwierdzenie

Po wznowieniu użytkownik zgłosił zamknięcie panelu z komunikatem
„Podpowiedź zamknięta: źródło się zmieniło”. Zgodne EXE C0DB,
załadowany D0C4, PID38748/creation134367496735580201 potwierdzono świeżo.
[Log próby](../build/reports/tooltip-runtime-requests-38748-134367496735580201.txt):
root COMPLETE/stage99, jeden fragment i odnośnik, następnie navigation
kind2/presentation10. To issued CHILD/PENDING, nie odmowa ani brak żądania.
Zera liczników pochodzą z nowego tta_start. source_failure/source_calls
odnoszą się jeszcze do poprzedniego zakończonego transportu.

Komunikat pochodzi z kontroli origin w tle. Unieważnia ona ticket
i anuluje aktora; późniejszy wynik odrzuconego ticketu nie ma complete.
Sam log nie wskazuje dokładnego powodu odmowy tej kontroli.

[Odczyt własnych struktur](../build/reports/tooltip-root-history-38748-134367496735580201-20261018.txt)
przez zgodny własny PDB: jedyna różnica względem zachowanego MapDocument
z przygotowania liczników to własny prefab dopisany na końcu layer292→293.
Pozostałe pola, ścieżki, Vars, root table i root children identyczne.
Dokładny cache/wrapper/source zgodny z żądaniem; Extra identyczne.
ttm_map_document_compatible_at przechodzi z dwiema końcowymi kontrolami
zależności: compatible1/dependency_checked1/reason0.
Ledger: after_proved0/prepared0/quarantined1. Kotwica512 i całe prywatne
drzewo205 przechodzą;205/205 węzłów requested hidden oraz canvas hidden.
Nie było ponownego Alt+T, native calls, wejścia lub prywatnych payloadów.
To pomiar po odmowie, nie rekonstrukcja momentu wyścigu lub dowód body.

## Luka i kontrakt własności

Kontrola tła w tta_step działa również podczas pending CHILD.
Jej workerowy tta_validate_state wykonywał pełny boolowski source_current,
zamieniając każdą niestabilność źródła w CHANGED. RdsScope wykrywa zmianę,
ale nie synchronizuje workera z aktorem HWND.

[Wcześniejsza Ghidra1F4AAA0 i instrukcje](tooltipy-dziecko-wlasna-warstwa-20261014.md)
potwierdzają dołączenie prefaba przed publikacją cache row. Źródło słusznie
odmawia próbek takiego nieukończonego grafu; ta odmowa nie musi oznaczać
trwałej zmiany origin. Odczyt po odmowie i kod potwierdzają lukę
w synchronizacji, ale nie dowodzą dokładnej chwili zdarzenia w tej sesji.
Nie zmieniano ABI, native kolejności ani pól gry, więc nie powtarzano
dekompilacji. Ciała wcześniejszych funkcji pozostają wyłącznie w TEMP.

Naprawa dodaje informację o własności, nie alternatywny source proof:

- [Transport](../native/tooltip_transport.inc) porównuje pod SRWLOCK
  pełną niezmienną tożsamość własnego NESTED: sesję okna/wątku, serial,
  oryginalny key_tick/generation, source, tekst/nagłówek, ops, krok
  i rezydentnego właściciela. Nie dereferencjonuje zmiennego providera.
- [Adapter](../native/tooltip_access.inc) przechowuje własną kopię requestu
  i nagłówka, bez wskaźnika do lokalnego utf8 lub scratch aktora.
  Zwalnia je dopiero po zakończeniu własności transportu.
- Dokładny token origin/ramki sprawdzany jest przed wyjątkiem.
  Wyłącznie worker, TTA_MAP i zgodny CHILD mogą otrzymać BUSY; nadal
  obowiązują natychmiastowe guards okna, fokusu, capture/menu, pauzy
  i generation. Callback HWND zawsze wykonuje pełny source proof.
- BUSY nie udostępnia starej treści, nie przesuwa list i nie rozpoczyna
  akcji. Wszystkie kontrole aktora przed/po kroku i kontrole publikacji
  pozostają. Nie usunięto candidate_excluded ani kontroli własnego cache.
- Własność trwa przez abort/timeout i drain: QUEUED/EXECUTING/WAITING
  oraz DONE z callbackami. Nie odczytuje ani nie odnawia zegarów operacji.
  DONE z callbacks0 kończy wyjątek i wymaga pełnego świeżego proof.
- Escape może zamknąć własną warstwę przy BUSY; dla ostatniej warstwy
  pozostaje neutralne „nie potwierdzono powrotu”, bez fałszywego returned.
  Ten Escape nie trafia do gry. Późniejsza nawigacja źródła zachowuje
  dotychczasowe pełne guards; nie obiecujemy jej blokady przez cały drain.

Dodano numeric origin_invalid przy odmowie kontroli tła. Nie zawiera
treści, nazwy profilu lub nagłówka linku; dotychczasowy limit logu pozostaje.

## Sprawdzenia i granice

Celowane fixtures sprawdzają produkcyjny matcher, dokładne tokeny,
controller BUSY bez mowy treści/ruchu/requestów, timeout/cancel, drain,
pełny proof po callback0, Escape oraz odmowy niezgodnej tożsamości.
Rzeczywisty adapter odrzuca też tokeny i nieistniejące HWND testu.
Pozytywna granica OS/source w fixture kontrolera jest syntetyczna;
test nie udaje odsłuchu NVDA, żywej gry ani wywołań natywnych.

Nie uogólniamy wyniku na każdy typ lub głębokość. Naturalny rodzic ma
osobny saved-path proof na HWND; nie potwierdzono jeszcze wszystkich
głębszych zmian drzewa, body pierwszego dziecka ani powrotów Escape.
Klawisze pozostają: lewy Alt+T → Tab → Enter dziecka; Escape jedna warstwa.
Stan gotowej DLL i wyniki sprawdzeń w najwyższym STATUS.

Przebieg techniczny: Core Werror, transport558/558 i navigation1002/1002 PASS.
Gotowa, niezainstalowana para:

- build/EU5AccessCore.tooltip-child-owner-710FCD07FB2B.dll,
  SHA256710FCD07FB2BAC3C85023D699B4EA6F2C466C719B6E984C232C0587D77582047;
- odpowiadający PDB, SHA2565E7323827A2185EB9F711FF1599AA14ACDF08B0F1D0B926D51CB2A2439B33FF0.

Użytkownik następnie sprawdził Zasady D0C4: dane i opisy reguł oraz
dodatkowy panel są odczytywane, ale wiele klawiszy wymaga powtórzenia.
Wymiana wstrzymana na dalszą stabilizację tych czystych odczytów.
