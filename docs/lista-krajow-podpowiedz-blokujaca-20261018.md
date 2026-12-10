# Lista krajów: podpowiedź blokująca odczyt — 18 października 2026

Użytkownik na Core5860 zgłosił po otwarciu Listy krajów:
„Nie potwierdzono bieżących kontrolek mapy; nawigacja wstrzymana”.
Źródło i bindery listy były poprawne. Przyczyną była ścisła kontrola popupa,
rozpoznająca dotąd tylko osobny wariant podpowiedzi terenu.

## Pochodzenie i pomiary

Dokładny EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF,
instalacja Steam, PID39928/creation134367591758204574, załadowany Core5860.
Każdy wrapper ponownie sprawdził EXE, manifest4, cztery własne pliki oraz
tożsamość/ścieżkę modułu Core przed i po pomiarze. Brak wywołań gry,
inputu, zapisów do procesu, tekstów kontrolek i danych prywatnych.

- Własny log: MP_LIST token7/id105 DISPATCHED, ACK widoczności oraz pierwszy
  odczyt nazw token8/id107 o01:21:47Z. To nie dowód odsłuchu NVDA.
- [V1: rozdzielenie bramek](../build/reports/map-surface-gates-39928-134367591758204574-5860-20261018.txt):
  trzy zgodne obserwacje/final2. Kontrolki, bindery, korzenie, fokus i capture
  przeszły; oba strict surface odmówiły na origin!=NULL w popupie.
- [V2: źródło i fizyczna ścieżka](../build/reports/map-popup-origin-39928-134367591758204574-5860-20261018-v2.txt):
  dwie zgodne obserwacje/final2, 7914 odczytów/86382B/218ms łącznie.
  Jeden candidate count1/cap1/explicit1; window UBER6315CE8, flags4000,
  alpha1/1 pod dokładnym special root. Origin jest TEXT630BC60 w dolnej
  części fizycznego wiersza kraju, przez grid6582C28 i scroll do actualList.
  Źródło+1D8 → definition+58 == window; window.E8.supply.F8 == origin.
  V2 czytał tylko metadane rekordów, bez ich union values.
- [V3: rzeczywisty nowy czytnik](../build/reports/map-read-surface-39928-134367591758204574-5860-20261018-v3.txt):
  dwie zgodne obserwacje/final2; helper1, strict Back/List0, READ Back/List1.
  Potwierdzone również bieżące pełne Country ref/DB, brak obcego widocznego
  dziecka special root i cały nowy proof. Łącznie9822 odczyty/98538B/219ms,
  w tym przerwa100ms. Zerowy pojedynczy elapsed GetTickCount nie oznacza
  zerowego kosztu ani pomiaru czasu nawigacji/NVDA.

PUBLIC GUI oraz istniejący raport listy wiążą tę ścieżkę z bottom_content.
ROW6 zawiera podpisy trudności, kategorii opisu i ludności. V2 nie zapisał
slotu origin w tym ROW, więc nie przypisujemy konkretnej roli podpisu.
Sama nazwa RTTI UBER ani explicit1 nie dowodzi przezroczystości/modalności.

Istniejąca celowana Ghidra31365E0 potwierdza zapis argumentu źródła +8
i explicit +10; 3136970 usuwa cały stos, lecz nie jest tu wywoływane.
Istniejąca Ghidra393BB60/940B50/745470 i instrukcje potwierdzają inline
Country reference oraz DB lookup. Nie dodano nowego ABI ani dekompilacji;
ciała funkcji pozostają w istniejącym projekcie TEMP. Źródła:
[indeks kontraktu referencji kraju](api-index.md),
[własność prefaba](../build/reports/tooltip_engine_root-model-contract-20261008.md).

## Wąski wariant READ

[map_list_popup.inc](../native/map_list_popup.inc) próbuje dwa razy dokładnie
zmierzony TEXT → CountryRow → grid → aktualna otwarta Lista. Zachowuje
wzajemne rodzicielstwo, unikalne dzieci, typy/pełne flagi/alpha/kontekst,
tab/Vars i świeży source header. Nie enumeruje country[] przy strzałce.
Rekordy Country są dokładnie dziedziczone/tag0/null w dwóch zmierzonych
węzłach i supplied/tag2 w wierszu; obcy model i redirect odmawiają.
Inline descriptor75C47E8/getter393BB60 rozwiązuje jeden aktualny DBslot,
pełny DWORD ref, oba Country VT; ref0 jest legalny, UINT_MAX odmawia.
Inne dzieci special root muszą mieć natywny bit ukrycia8 lub16.

To dowód fizycznego wiersza i typowanej referencji, nie unikalnego członkostwa
w logicznym źródle. Konsument MPC/MCO nadal niezależnie sprawdza własny
header/member/model/locale. Dwa finalne odczyty RDS obejmują całość tam,
gdzie konsument używa scope; helper nie tworzy zagnieżdżonego scope.

Osobne `mp_read_surface_ready[_extra]` stosują tę alternatywę wyłącznie do
ogólnej nawigacji, ACK już otwartej Listy, MPC/MCO oraz lokalnego odczytu
Sortowania/Filtra (`mls_read_snapshot`). MPC/MCO ponownie sprawdzają pełną
powierzchnię przed publikacją, a wczesna odmowa zeruje ready starego wyniku.
Ponowne wejście do prezentacji już widocznej Listy jest tylko lokalnym READ.

Strict `mp_surface_ready[_extra]` pozostaje dla wyboru kraju, wszystkich
natywnych przycisków, snapshotów/ACK aktorów i silnika tooltipów. Country
Select używa osobno potwierdzonej metody modelu, więc nie chroni go ogólny
NativePick; nie wolno globalnie rozszerzyć wyjątku. Ten etap nie usuwa popupa
samoczynnie i nie dodaje natywnego dismiss. Przy widocznym popupie sortowanie
lub inna akcja może nadal odmówić, chociaż odczyt i lokalny filtr są dozwolone.

## Sprawdzenia i granice

Core Werror PASS. Nowy rzeczywisty surface/binding/source fixture528:
READ1/strict0, pusty stos, obcy origin/cache/redirect/ref/VT, shadow model,
rodzice/kontekst/duplikaty, ukryte i widoczne drugie okno oraz mutacje między
próbkami. Prawdziwe request_mp_action/request_mpc_select odmawiają bez
nowego serialu lub oczekującej akcji. To własna pamięć, bez native calls.

Celowane fixtures: popup264, MPC221, MLS actor54/controller324, Map555,
routing108, MCO232, integracja nawigacji1002 PASS. Nie powtarzano dawnych
testów niezwiązanych ze zmianą. Pierwsze próby nowego fixture wymagały
poprawienia jego izolacji include i brakujących capacity nagłówków;
nie poluzowano produkcyjnych warunków.

Runtime potwierdza nowy czytnik w zachowanym stanie odmowy, nie nową DLL
wewnątrz gry ani jej odsłuch. Nie wykonano nowej runtime próby usunięcia
podpowiedzi. Zmiany stanów należącego/obcego okna pokrywają fixtures;
wcześniejszy odrębny inverse Ustawień nie jest próbą tego wiersza.
Inne rodziny tooltipów pozostają osobnymi wariantami. Instalacja, hash
artefaktu i jeden kolejny krok znajdują się w STATUS. Bez Graj i kampanii.
