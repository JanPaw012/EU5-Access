# Timeout dziecka w BIND — 18 października 2026

Na ECFF/start39 użytkownik potwierdził Lista→Anglia→Tab, otwarcie rodzica
Alt+T na Religii podstawowej i powrót Escape. Tych prób nie powtarzać.
Tab→Enter na nazwie religii dał timeout; body dziecka i powrót do rodzica
pozostają niepotwierdzone. Zachowujemy [poprawkę zamknięcia Listy](tooltipy-brak-oferty-20261018.md).

## Dowód i granice diagnozy

[Odczyt własnych logów](../build/reports/tooltip-child-evidence-41724-134368291466873127-ECFF-20261018-v39-20261018-204632-0729998.txt)
przypiął PID41724/creation134368291466873127, EXE C0DB, Active manifest4,
pliki4 i loadedECFF/base140713219522560/size8458240 przed/po.
Bez treści, wejścia, RPM lub native calls. [Runtime](../build/reports/tooltip-runtime-requests-41724-134368291466873127.txt)
ma jedyne dziecko kind2/serial2: navigation PENDING/468ms; complete
TIMEOUT3/STALE2/2578ms, env5 READ_TIME, actor2039801us. Failure_phase2=BIND,
natural_phase14=DONE, ledger163=prepared/bind/aborted/settled; bez
REGISTER/Show/Hide/fault. Depth1/fragment1/link1 zachowuje rodzica.
Expression0, publication attempts0 i mostki HWND/UI0 wykluczają publikację
i odczyt naturalnej klatki jako etap tego timeoutu. Frame4=INACTIVE wpisuje
też końcowy disarm. Stage140 trwa również po factory; nie mierzy C348E0.
Nie rekonstruujemy dodatkowej sekwencji użytkownika z pozostałych rootów.

Source43calls/858283us/max24355us jest dolną granicą. Statyka wykazała
minimum pięć pełnych sourceproof w jednej tnp_nested_boundary dla inline
rodzica; profil transportu widzi tylko dwa. Pozostałe idą przez link_current
i legacy tte_document_current. Nie przypisujemy pozostałego czasu factory.

## Kontrakt poprawki08F8

- Końcowy optional TteOps.read_boundary jest synchroniczny, tylko dla pure
  sample. Callback/context nie są retained; NULL zachowuje dawny odczyt.
  Hidden sample woła zwykły sample bez drugiego runnera.
- [Adapter MAP](../native/tooltip_map_read_boundary.inc) wymaga pustego
  RDS/TLS i aktualnego środowiska. Matching owner/token jest ważny tylko
  podczas dwóch próbek; finally kasuje go przed final2 każdej zależności.
  Po finalizacji środowisko sprawdzane jest ponownie. Obcy scope,
  reentrancy, pojemność lub mutacja odmawiają bez fallbacku.
- [MapSource](../native/tooltip_map_source.inc) przyjmuje jawny token
  wyłącznie przez nowe snapshot_at_scope/frozen_current_at_scope i tylko
  gdy token==rds_current. Wynik jest provisional do final2 właściciela.
  Zwykłe API nadal odmawia arbitralnemu outer. Nie podmieniamy cache/headera.
- [Transport](../native/tooltip_transport.inc) ma żywy guard przed i po
  całym runnerze/final2. Oryginalne tick/gen/500ms+2000ms/2500ms, fokus,
  capture, modalność i brak replay pozostają. Worker nie pożycza tokenu HWND.
- Constructors/InfoBind/vector init/Remove/factory/destructors oraz
  Show/Hide pozostają POZA scope. Wszystkie źródła, odnośniki i własność
  nadal są walidowane. Nie ma scope przez native call, frame lub wait.
- QPC mierzy pełną boundary i osobno samą factory; stage141 zaraz po jej
  powrocie. Tylko sześć dodatkowych pól liczbowych, limit64 linii/64KiB.
  Nie traktujemy nowej telemetrii jako już zmierzonego przyspieszenia.

ABI/kolejność C35DC0/C348E0 niezmienione: wcześniejsza [Ghidra i instrukcje](tooltipy-panel-i-silnik-20261008.md)
oraz [prywatny prefab](tooltipy-dziecko-wlasna-warstwa-20261014.md).
Zmiana naszych odczytów nie wymagała ponownej dekompilacji tej samej funkcji.

## Sprawdzenia i następny krok

[Artefakt08F8](../build/reports/tooltip-nested-boundary-artifact-08F80255AD9C-20261018.md):
Core Werror, sześć suites3074 + schema24 PASS; źródła native/tools przed/po
identyczne, review bez blockerów. Fixtures obejmują realny RDS/owned memory,
mutacje finalpass1/2, obcy token, SEH, native stubs poza scope, NULL i oba
warianty transportu z utratą ważności po finalizacji. Izolowany MapSource
fixture to TTM_BACK; nie udaje całego GUI lub naturalnego frame EU5.

08F8 gotowa, niezainstalowana; nadal ECFF/start39. Przed wymianą sprawdzamy
Zasady na obecnej DLL. Bieżący jeden następny krok wyłącznie w STATUS.
Klawisze bez zmian: Alt+T, Tab, Enter dziecka, Escape jedna warstwa; bez kampanii.
