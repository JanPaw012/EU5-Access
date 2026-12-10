# Tooltipy i przygotowanie powrotu z Zasad — 20 października 2026

Implementacja zatwierdzonego planu na podstawie E18C i kolejnych pomiarów.
Faza56/F27D zakończona: Dyplomacja przygotowała dokument, ale publikacja
przekroczyła500ms; dziecko Religii dotarło do wspólnego modelu BlockList.
**1E68 zbudowana, zainstalowana i uruchomiona** po osobnych zgodach.
NVDA potwierdziło treść kategorii Dyplomacji, ale ruch i Tab nadal mają
timeouty. **7F78 potwierdziła ruch i listę odnośników bez timeoutu**.
Religia58 ujawniła limit zależności synchronizacji. **CD80 zbudowana,
zainstalowana i uruchomiona**; pełny odbiór i powroty nadal braki.
Po odmowie59 **542F** dodaje wspólny pasywny ScrollVBox;
zainstalowana03:56 lokalnie, jeszcze nieodebrana w NVDA.
Sesja60 zakończyła się przed Alt+T przez nierozpoznany popup postaci.
Szczegóły najnowszych zmian i danych poniżej, starsze etapy dalej.

## Sesja60 — blokada po wyborze kraju

24 października użytkownik: po wyborze Anglii odmowa potwierdzenia
bieżących kontrolek mapy i wstrzymanie nawigacji. Nie wykonano Alt+T
ani otwierania dziecka. Próba nie sprawdziła nowego ScrollVBox.
[Log przed pomiarem](../build/reports/tooltip-read-cost-evidence-33068-134372727812195154-20261023-235132-0128482-e84c85a895b34df4ae3037df30e8eac0.txt),
SHA76A499EC053ADEA53C7907447CCFE48939A8302CF1BDEA7967A0F9B5C5FF5F72,
ma PRE/POST session/EXE1.0/C0DB/manifest4/files4/loaded542F/archive/
inputs_unchanged/reader_complete PASS. PID33068/creation134372727812195154,
jak start60. Brak logów tooltipu/read-cost odpowiada niewykonanemu otwarciu;
nie jest dowodem błędu nowego czytnika.

23:49:56.602 UTC/24 października01:49:56.602 lokalnie:
map_select_proof token6/id108, dispatched1/confirmed1, age94ms.
Późniejsze mp_snapshot przechodzi: loaded1/snapshot1/known selected1/
list visible1/same_owner1. Odmawia powierzchnia6, popup clause16
MP_POPUP_DIAG_ORIGIN, czyli odczytany niezerowy origin. To wcześniejsza
gałąź niż name clause22; nie przypisywać odmowy historycznemu politycznemu
popupowi ani aktualizacji klatki bez danych.

Własna odczytowa [sonda60](../native/map_popup_origin60_probe_20261024.c)
korzysta z istniejącego ograniczonego scaffold V2. Dodaje wyłącznie
publiczne identyfikatory jako hashe i częściowy wynik istniejącego proofu
row-popup. Proces otwierany tylko QUERY/VM_READ/SYNCHRONIZE, bez tekstów,
callbacków gry, wejścia, target writes, heap scan lub instalacji. Wspólny
proof Country może czytać wyłącznie jego potwierdzoną typed reference;
nie eksportuje jej wartości ani pozostałych payloadów modeli.
Maksimum2 próbek/24 przodków/512 rodzeństwa/16 rekordów/10s/200000 RPM/8MiB.

[Build Werror](../build/reports/map-popup-origin60-build-20261024.json),
SHA422888160946E89ABC1F2D0D7BA4CB35EB5EA187865DED8EE5F757C03A150373,
potwierdził449 niezmienionych wejść release oraz własny source
SHA AA09C202907B849BDA3665C4F55C6DCF49996CBFE3905BBBA1295AF7AF8AB1EA;
binarySHA4EBDF0D6AFFB627C463C8375DBB58920383D0779BC8D183549199B38AC6F7650.
Builder SHA6C8641F48271E0589FE87071FC1464B3BCFCF26B891BB19EFAC00E4D55C72815,
wrapper SHA47C87B81F00F3CB36FEC6BD39D1536C2EC8D3B2FEF38393224F1B0A3875ACB6A,
oba przejrzane, wrapper AST PASS. Kompilacja bez uruchomienia sondy/gry.

[Pomiar](../build/reports/map-popup-origin60-33068-134372727812195154-542F-20261024.txt),
SHA0E0BD9CAE854D2FBBD7FDD14B1C3A1138483CBD6CF7C91AC0EB93391A156DDE3,
ma świeże PRE/POST tej samej sesji, EXE i czterech plików oraz wszystkie
piny sondy. **2/2 coherent/final2**,219ms/8598 RPM/92040B. Nie są to
fixtures lub dowód natywnej aktywacji. Obie próbki:

- popup count1/cap1/explicit1, dokładne członkostwo special root;
  window VT656D6E8/Container, flags4000/alpha1/1;
- publiczny name hash5747EB9EACC15EBB/length16, źródło TEXT630BC60;
  21 węzłów fizycznej ścieżki do aktualnego ownera lobby, poza Listą;
- source text_ref0/definition0, window supply redirect0; brak cache
  i redirectu wymaganego dla znanej rodziny popupów wiersza;
- stary row-proof odmawia już przy oknie: oczekuje Uber6315CE8,
  a nie Container656D6E8. Nie jest to wariant tej samej ścieżki wiersza;
  nie dopuszczać go samą zamianą VT lub usunięciem origin guard.

[Dopasowanie publicznego zasobu](../build/reports/measured-popup60-resource-20261024-000008-e677bd309f.json),
SHA8FC266AA4E52CEE1593444C336EF9F27AA23BDB15591B087438F503748482AD9,
w zgodnym C0DB wskazuje **CharacterTooltip**, cooltip.gui1345,
using Character_tooltip, alwaystransparent=no. Narzędzie
Find-EU5MeasuredPopup60Resource-20261024.py ma
SHADE66796461E7AFCF236213D83B6917B585229A20D30A03484B84DD2C6B945CE5.
Odczytało660 publicznych plików GUI/11772101B, bez procesu lub eksportu
ich treści. Sam publiczny identyfikator/alpha/stan pod special root nie
dowodzi modalności, przezroczystości ani bezpiecznej aktywacji.

Próba odwrotna: jeden Alt+Tab do innego okna, powrót i jeden Tab bez
ponownego wyboru kraju — użytkownik nadal słyszy tę samą odmowę.
[Świeży log po próbie](../build/reports/tooltip-read-cost-evidence-33068-134372727812195154-20261024-000217-5901725-3cff8b0774f644d38af1ac0a20a573f5.txt),
SHA078D7F5DF43F6D4AFDAF024D4F3D9964097EDA3114F6DB8A4C7C7749A23DD11B,
ma kompletne PRE/POST i nowy event00:01:47 UTC/02:01:47 lokalnie,
nadal surface6/clause16. Nie ponawiano sondy ani aktywacji.

**Faza60 zakończona. Gra nie jest potrzebna i można ją zamknąć zwykłym
sposobem; zamknięcie niepotwierdzone.** Nie ma oczekującej próby użytkownika.
Następny krok: powiązać tę natywną rodzinę popupa, source i jego model
z pełną drogą GUI/binder/konsument; dopiero wtedy dodać wariant czystego
odczytu powierzchni lub potwierdzonego dismiss. Nie omijać NativePick,
modalności, Mode lub disabled. Nowej funkcji do próby NVDA w tej fazie brak;
produkcja pozostaje542F, pełny odczyt Religii i powroty nadal nieodebrane.

### Wspólne powiązanie do uzupełnienia po60

Istniejąca pełna Ghidra i instrukcje [fabryki C348E0/updatera C34CE0](../build/reports/tooltip_engine_game-child-contract-20261008.md#extratooltipinfo-i-contextmenu)
oraz [modelu wspólnego](../build/reports/tooltip_engine_root-model-contract-20261008.md#dowód-problemu-i-wspólna-fabryka)
już opisują niezależny od rodzaju tooltipu rekord38B: prefab20,
actualsource28 i owner30. ExtraTooltipInfo i ContextMenu są wiązane przez
3141900 jako borrowed tag1; drugi wskazuje record+18. C34CE0 wiąże
actualsource z candidate+8. Całego updatera nie wolno wywołać jako query.
Własny czytnik TTE ma osobno własność naszego poola; nie można podstawić
tam rekordu lub ownera gry i uznać go za własny.

Sonda60 zapisała w oknie m.in. typ208/tag1/supplied1 oraz205/tag1/supplied1,
zgodne z historycznymi numerami tych modeli. **Nie odczytała bieżących
globalnych ID8415C18/8415A24 ani borrowed pointerów.** Nie wolno zatem
ogłosić tego powiązania jako zmierzonego; ID sprawdza się świeżo, nie po
historycznych liczbach. Nie trzeba ponownie mierzyć całych21 przodków,
RTTI ani wszystkich modeli Character.

Konkretna luka następnego ograniczonego pomiaru: dwa bieżące ID, unikalne
bezpośrednie rekordy tag1/final1, relacja menu_ptr==extra_ptr+18 oraz
extra.prefab/source/owner wobec świeżej pary candidate window/origin.
Własność ownera wymaga potwierdzenia jego aktualnej tożsamości i dokładnego
członkostwa rekordu w natywnym kontenerze; nie pożyczać ograniczeń naszego
pojedynczego poola do całej gry. Zapisywać tylko numery i zgodności, bez
treści, getterów Character, tag3 payloadów lub wywołania updatera.
Final2 i właściwa faza muszą objąć cały odczyt.

To kierunek wspólnego proofu natywnych tooltipów, nie gotowe dopuszczenie
CharacterTooltip po samej nazwie. Modalność, inne widoczne okna, fokus,
capture i odrębny strict aktor pozostają. Pomiar pól tej luki wymaga
rzeczywiście otwartego popupa w przyszłej sesji; obecna faza jest zakończona
i nie wymaga utrzymywania gry. Nie rozpoczynać nowej próby bez potrzeby.

## Sesja59 — CD80, dziecko Religii

Użytkownik: „Nieobsługiwany format lub źródło”.
[Raport03:23 lokalnie](../build/reports/tooltip-read-cost-evidence-16420-134370188531554442-20261021-012315-3388439-c5979040a963461bb2fa07b2c102bc60.txt),
SHA599A51FF11F526AC696B803F070FEE59DA7E7D350FE7E1AAC2AE367F1AFD745A,
ma zgodne PRE/POST sesji59/EXE1.0/C0DB/manifest4/files4/loadedCD80/
archiwum, inputs_unchanged, reader_complete i kompletny30-wierszowy
trace3584. Bez treści tooltipów, pamięci gry, wywołań natywnych lub wejścia sondy.

ROOT3581: TT_OK,39 znaków/1 fragment/1 odnośnik. Child_prepare1:
20983us/1 proof/18 memo/0 unscoped, key_age109ms, queued3584.
CHILD3584: elapsed2000ms, transport zakończony/TT_UNSUPPORTED, nie
klasyfikować samego2000 jako timeoutu. Rodzic depth1/1 fragment/1 link
zachowany.56 proofów/313 memo/14 poza zakresami, final181612us;
actor1562368/source762463us są zagnieżdżone, nie sumować.

Synchronizacja osiągnęła state31, seam_ready/rearmed: jeden bind/Show,
registration_polls4/skipped1. SYNC ma1 scope/1 proof/1 memo,
max_ranges2000/bytes386553, final478560 tick przy10MHz =47856us.
Poprawka pojemności przeszła tę granicę w runtime; sam ten wynik nie
oznacza odczytu treści. Nowy POST epoka1 kończy się READER_REASON2/
CLASS: node26, VT RVA630CA38, reader_step9 (nieznany apply).
To dokładny `CPdxGuiScrollVBoxLayout`/applyDB2240 ze zbiorczego audytu
klas. Dotychczasowe dispatch70/flushC8 i wcześniejsze modele przeszły
do tego miejsca; nie jest to ponowna odmowa BlockList. Samo RTTI ani
dziedziczenie VBox nie daje jeszcze kontraktu metody lub jej właściwości.

**Faza59 zakończona. Gra nie jest już potrzebna i można ją zamknąć
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Nie ponawiać
Religii naCD80. Następny krok: pełny przepływ applyDB2240 w istniejącym
TEMP Ghidry, niezależne instrukcje i wspólny wariant przewijanego kontenera,
z zachowaniem właściwości/modeli/świeżości; bez automatycznej listy RTTI.

## Przygotowanie po sesji59 — przewijany VBox

Odmowa59 wskazała exact VT630CA38/applyDB2240. Celowane własne narzędzie
[Read-EU5TooltipScroll59](../tools/Read-EU5TooltipScroll59-20261021.py),
SHA14FF9AC65090EF11CCD75DF6BEED1D6326156E0C95A99FABBEAD5467D934428D,
ponownie sprawdziło EXE C0DB, RTTI, sloty i pełny zakres pdata/unwind.
[Metadane](../build/reports/tooltip-scroll59-static-20261021-013603-74441eb2.json),
SHA5290A215E247521573D266015F116EDC02BF9428D5C8BF2A6BA72D0394CDBC5E,
pochodzą z PE/Capstone; nie przedstawiać ich jako dekompilacji.

Pełna **Ghidra12.1.4**, bez autoanalizy lub zapisu projektu, wykonała
DB2240:2E9/complete=true w istniejącym TEMP. Wynik
`%TEMP%/eu5-ghidra-static/tooltip-scroll59-apply-20261021-6a480e2d.txt`,
SHADE09FD4CD4675F6E68DF6EEA982FC250A1B904AA8047570A7D11EF396E871EC0.
Niezależne instrukcje w tym samym TEMP:
`tooltip-scroll59-instructions-20261021-013603-74441eb2.txt`,
SHAB93C396C35AAEC98C35C90ED02C8F0444ACC7F7DA7395F447A24B31E093E94D7.
Ciał funkcji nie zapisano w projekcie. To statyka, nie pomiar nowego czytnika.

Zwykłe właściwości delegują do rozpoznanego VBoxE10470 z niezmienionym
this (instrukcjeDB24FC/DB24FF i callDB2502). Wcześniejszy pełny kontrakt
VBox/HBox pozostaje źródłem obsługi3310/3A2F: zastosowany CString3B0,
controller3E0 i pending400. Nie wolno użyć układu UberWidget368/398/3B8.

Pięć własnych gałęzi daje pasywny wariant:

| Właściwości | Potwierdzony stan zastosowany | Granica odczytu |
|---|---|---|
| 32C,32D | składowe konwersji E2BD80 w414/418 | osiem surowych bajtów, bez konwersji Any |
| 3EB,615 | składowe konwersji B0AA10 w418/414 | ten sam stan414/418, bez wywołania konwertera |
| 35B | borrowed scrollbar pointer408 po E403D0 | null lub poprawny pointer; bez dereferencji, retain, callbacków i zmiany widoczności |

Czytnik wymaga exact VT630CA38/applyDB2240 i dotychczasowych slotów
dispatch/flush; własne właściwości tylko w zakresie WIDGET. Stampuje
zastosowany stan oraz tożsamość metody. Inne klasy, dodatkowe właściwości,
nieczytelne pola i zmiana stanu odmawiają. Nie ma wywołania żadnej z metod
gry. Rodzina dotyczy wspólnego mechanizmu, bez warunku religii lub kraju.
Audyt78 klas ma tylko jedną pozycję z tym apply; RTTI nie dopuszcza
ScrollArea ani pozostałych przewijanych klas.

Odbiorcy: natural PRE/POST, hidden read i document_current. Model, źródło,
faza klatki, prywatne węzły, tymczasowy dokument i final2 zachowują swoje
kontrole. Limity czasu, jedna synchronizacja i pojedynczy bind/Show bez
zmian. Zmiana pól unieważnia dokument także przy niezmienionej treści.
Wynik kompilacji, fixtures, instalacja i odsłuch pozostają oddzielne;
bieżący stan w [STATUS](../STATUS.md).

542F: Core542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B,
image9895936/Werror;18 zestawów C15612 + parser567 + niezmieniony RDS416 =
**16595 PASS**. [Artefakt](../build/reports/lobby-stabilization-artifact-542F33BEA950-20261020.json),
SHAFA40A47F9C8DFBBD5B238DB8160B9FE00F5541B800AE60053A4F60D7B64C5E48;
[audyt449/38 i RDS416](../build/reports/tooltip-scroll-container-audit-542F33BEA950-20261020.json) PASS.
Reader520 sprawdza korzeń i wnętrze, pięć własnych właściwości, obie
odziedziczone aliasy/inline/indirect, zmiany pól i metody, nieczytelność,
obcy zakres, prywatny węzeł, brak pointee i usunięcie wyniku po odmowie
końcowej. To własne fixtures, nie wykonanie gry lub odsłuch.

Pierwszy przebieg miał510 sprawdzeń/10 błędnych oczekiwań fixture przy
zmianie VT: kontrola zapisanego frontier słusznie odmawiała wcześniej
niż właściwość. Nie opublikowano artefaktu. Rozdzielenie świeżej semantyki
od zmienionego frontier dało520/0; produkcyjnego Core nie zmieniano przy
tej korekcie. Prawidłowe wcześniejsze wyniki zachowano po kontroli hashów,
bez ponawiania niezmienionych testów. Run końcowy:
`build/lobby-stabilization-014947-3491236-347110d8f4654f80b83fa67a87f828e5`.

Przejrzane własne skrypty/AST PASS:
Audit-EU5TooltipScrollContainer-20261021.ps1
(SHA4BCE5106A44D4394AAE3B3AC28A60B2F50B80297D5C0946A7DD68C59BD56BBAF),
Install-EU5TooltipScrollContainer-20261021.ps1
(SHAB0998FE3706C53DF00CF737ECD904C991303826506C488A3DB64D7F93AF531AF),
Start-EU5TooltipScrollContainerTrial-20261021-60.ps1
(SHA47386F58EAC4E51328B44F214C72D393E976A2DC9D406F89DFB8CF72270A2C87).
Instalator sprawdza closed/EXE1.0/C0DB/manifest4/files4/oldCD80 i zachowuje
zweryfikowane kopie Core/manifestu przed atomową wymianą. Nie uruchamia
gry. Start60 jest oddzielny, jednorazowy i wymaga nowej terminalowej zgody
bez prefix_rule. **542F zainstalowana21 października03:56 lokalnie** po osobnej
zgodzie terminalowej: fresh closed/EXE1.0/C0DB/manifest4/files4 PASS.
Kopia CD80 i manifestu:
`build/inprocess-backups/20261021-035600-616-tooltip-scroll-container-22579f4b/`.
Instalator nie uruchomił gry; końcowa kontrola potwierdziła zamknięcie.
Nowy odczyt dziecka Religii i powroty nadal wymagają prób.

Start60 wykonany po osobnej nowej zgodzie23 października23:46:19 UTC,
czyli24 października01:46:19 lokalnie. [Raport](../build/reports/tooltip-scroll-container-start-20261021-60.json)
potwierdza PID33068/creation134372727812195154, EXE1.0/C0DB, manifest4/
files4 i loaded542F/image9895936. EXEbase140698559512576,
Corebase140713117024256. Historyczna nazwa pliku20261021 nie jest czasem
tego startu. Bez wejścia i kampanii.60 zużyty, nie używać ponownie;
następny61 wymaga nowego launchera i osobnej zgody bez prefix_rule.
Gra jest potrzebna do jednej próby dziecka Religii i raportu, a przy
udanym odczycie do osobnej próby powrotu. Nowy odsłuch jeszcze niepotwierdzony.

## Przygotowanie po sesji58 — zależności ID list

Na własnej pamięci odtworzono dokładnie zaobserwowaną odmowę:
RDS ranges8192/reason2, sync PRE_READ12/OWN_ID_READ20. Fixture ma dwie
znane listy po5001 wpisów i4000 niezależnych zależności źródła;
nie odczytuje procesu gry i nie wywołuje callbacków. Wynik772/772 oraz
przypięte hashe źródeł/binarnego/logu zapisano w
[raporcie reprodukcji](../build/reports/tooltip-sync-rds-repro-20261021-01.json).
Nie jest to pomiar rozmiaru natywnych list58. W połączeniu z dokładnym
ceiling8192 i kodem granicy wyjaśnia odmowę odczytu ID bez zmiany źródła
lub formatu. Nie potrzeba kolejnego restartu dla ponowienia tej samej luki.

Przygotowana korekta dodaje opt-in `rds_read_u64_stride`: jeden rekord
zależności przechowuje zapakowane wartości uint64 o znanym kroku.
Klucz obejmuje adres, rozmiar i krok. Zwykłe odczyty mają stride0 i tę
samą drogę, limity oraz podwójne final2. RDS pamięta wyłącznie wybrane
osiem bajtów każdego ID, nie odczytuje przerw/closure/payloadu. Każde ID
jest świeżo odczytywane w obu końcowych przebiegach. Wynik i dane znikają
przy finish; bez cache przez operację gry, klatkę, oczekiwanie lub mowę.
Limit8192 rekordów/512KiB i wszystkie terminy pozostają niezmienione.

TnfOps/TnpOps mają opcjonalny, własny adapter ID znanej FunctionList.
Runtime przekazuje dokładny stride48, a kwalifikacja zbiera po128 ID.
Pozostaje kontrola wszystkich ID i dokładnie jednego własnego wpisu;
nie ograniczono jej do końca listy ani do prawdopodobieństwa unikalności.
Brak adaptera zachowuje odczyt pojedynczych ID. Double list/header/route,
final2, jedna synchronizacja, dwie nowe pary i ledger Remove/drain/Add
nie zmieniają się. Pakowanie nie daje uprawnienia do Remove/Add lub
publikacji po nieudanej kontroli. To zmiana własnego formatu zależności,
bez nowego ABI gry; korzysta z istniejącego kontraktu FunctionList.

Granica MAP zapisuje teraz `scope->failure` w pierwotnej odmowie próbki,
zanim scope zostanie posprzątany. Limit RDS nie znika pod ogólnym
SOURCE/SAMPLE z reason0. Nie zastępuje on pierwszej semantycznej przyczyny.

Przegląd odbiorców K-READ: źródło tooltipu, zakładki, liczniki Podsumowania,
Zasady, płaska lista/sortowanie i ich wrappery nadal używają stride0.
Jedynym nowym produkcyjnym odbiorcą jest natural SYNC przez runtime;
zwykłe PRE/POST/snapshot nie używają pakowania. Sonda diagnostyczna
sortowania czyta zwykłe RdsRange.at/bytes i nie jest odbiorcą tej drogi.
Nie zmieniono natywnego wątku, modelu, binderów ani warunków aktywacji.

Własny test RDS416 PASS obejmuje obie końcowe mutacje ID, świeży odczyt
po finish, rozdzielenie identycznego adresu/rozmiaru o różnych krokach,
brak odczytu przerw, błędne granice oraz wcześniejsze testy stride0,
nieczytelności, byte limitu i izolacji TLS.
[Receipt z hashami](../build/reports/tooltip-strided-rds-selftest-20261021-01.json).
Końcowa **CD80 zbudowana, zainstalowana i uruchomiona**:
CoreCD80A9EC3AC8C4A9959A05E80E16FA28B20A20F741942159F5E84A855C0EA15C,
image9895936, Werror.18 zestawów C15451 + parser567 + osobny RDS416 =
16434 PASS. Frame779: ta sama duża lista bez pakowania odmawia przy8192/
reason2, z pakowaniem przechodzi4110 i final2. Boundary357 zachowuje
oryginalny reason2 w pierwszej i ostatniej odmowie; niezmienione poprawne
receipts zweryfikowano bez ponawiania.
[Artefakt](../build/reports/lobby-stabilization-artifact-CD80A9EC3AC8-20261020.json)
SHA9FFF2A97E2499061850D7B4BABD2EC579F4816E433936711C02B75743C4B0F48;
[audyt449/38 + RDS416](../build/reports/tooltip-sync-id-batches-audit-CD80A9EC3AC8-20261020.json)
PASS, w tym zgodność dwóch źródeł pomocniczego RDS ze wspólnym artefaktem,
kompilatorem i hashami logu/binarnego. Nie doliczono historycznych772
sprawdzeń reprodukcji drugi raz do testów nowej DLL.

Narzędzia po przeglądzie/AST:
Audit-EU5TooltipSyncIdBatches-20261021.ps1
SHAD8EC6EA575CA29F9FC56E905993E332EFB1080A6CF40557A4B28ECA8D5177F66;
Install-EU5TooltipSyncIdBatches-20261021.ps1
SHAC5E47A16DD2E26C570D4384FC02E3BE7FC7038AF6F2E1A27492439B1E1AB0FCB;
Start-EU5TooltipSyncIdBatchesTrial-20261021-59.ps1
SHAB90833A569A0DFE7392A6D17A53BDF2450D3CBE75BF76072030F348D022186AE.
Instalacja03:12 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i kopia7F78 PASS:
`build/inprocess-backups/20261021-031243-289-tooltip-sync-id-batches-d869184a/`.
Instalator bez startu. Oddzielny [start59](../build/reports/tooltip-sync-id-batches-start-20261021-59.json)
po nowej jednorazowej zgodzie01:14:11 UTC/03:14 lokalnie potwierdził
loadedCD80/files4/image9895936, PID16420/creation134370188531554442,
EXEbase140700125233152, Corebase140713117876224. Bez wejścia/kampanii.
Start59 zużyty; następny60 wymaga nowego launchera i nowej jednorazowej
zgody bez prefix_rule, oddzielnej od instalacji. Faza58 zakończona.
**Gra jest teraz potrzebna do fazy59:** dziecko Religii Alt+T → Tab →
Enter raz, po odmowie zatrzymać próbę; po zapisie raportu ewentualny powrót
tylko jeśli dziecko się otworzy. Rzeczywisty czas i treść nadal wymagają
pomiaru/NVDA. Bez kompilacji/Ghidry podczas tej próby.

## Sesja58 — 7F78, treść i lista odnośników

NVDA: użytkownik potwierdził, że treść kategorii Dyplomacji oraz lista
odnośników są czytane bez timeoutu. To wynik zleconej próby Alt+T →
Dół → Tab. Nie dowodzi jeszcze otwarcia dziecka lub wszystkich powrotów.

[Raport02:50 lokalnie](../build/reports/tooltip-read-cost-evidence-34180-134370167587376524-20261021-005052-4907076-de0b80d9fc0545238fc9f79443a41178.txt),
SHA8CBD6894123390932119694EB629636F2F9504DA3DE49D70FCD09F3B54A2D76C,
ma zgodne PRE/POST sesji58/EXE1.0/C0DB/manifest4/files4/loaded7F78/
archiwum, inputs_unchanged i reader_complete. Obejmuje33 kompletne
wersjonowane rekordy klawiszy i pięć kompletnych trace. Bez tekstu
tooltipów, pamięci gry, wywołań natywnych lub wejścia sondy.

- Wszystkie33 profile klawiszy mają committed1/result0, bez abandon lub
  invalidacji. To zapisane działania tej sesji, nie33 osobne zamówione
  próby NVDA jednej kategorii. Akcje PREVIOUS/NEXT/NEXT_AREA; każdy ma
  jeden zakres i jeden pełny proof w nim, dodatkowo2–4 jawne proofy
  poza zakresem przy bieżących kontrolach mowy. Memo nie przechodzi
  przez mowę. Job46–78ms; maksimum read19364us/final3986us. Czasy są
  zagnieżdżone; nie sumować. Oba Tab przechodzą z treści do odnośników
  z zachowaniem pozycji treści, w47/78ms. To własne profile klawiszy,
  nie liczniki odziedziczone z otwarcia ROOT.
- ROOT2935 i3261: TT_OK,30 węzłów/2 segmenty/133 znaki,2 fragmenty/
  1 odnośnik; elapsed1062/1032ms i publikacja109/94ms. ROOT3273:
  TT_OK,2135 znaków/4 fragmenty/4 odnośniki, publikacja110ms. Raport
  zawiera więcej działań niż zlecona próba; bez dodatkowego potwierdzenia
  użytkownika nie przypisywać wszystkich numerów konkretnym etykietom.
- Dodatkowe CHILD2941 (UNSUPPORTED) i ROOT3271 (UNSTABLE przy listach)
  zachowano w tym samym raporcie. Nie są wynikiem ruchu/Tab i nie mają
  na tym etapie potwierdzonej przez użytkownika etykiety Religii.

### Dziecko Religii58 i zakończenie fazy

Użytkownik: „Nie można potwierdzić stabilnej treści podpowiedzi”.
[Raport02:53 lokalnie](../build/reports/tooltip-read-cost-evidence-34180-134370167587376524-20261021-005259-9557848-891a494cd4c74390952c767c72b50901.txt),
SHA206AEC8BF637E107934C24457FB8645DD598970D621D6B6F19BE15FC5199F10E,
ma zgodne PRE/POST sesji58/EXE/manifest4/files4/loaded7F78/archiwum,
inputs_unchanged, reader_complete i siedem kompletnych trace. Zawiera
wcześniejsze rekordy; nie liczyć ich drugi raz jako nowych prób.

Child_prepare2:21952us,1 proof/18 memo/0 unscoped, key_age157ms,
queued3739. CHILD3739:1625ms/TT_UNSTABLE, nie timeout. Rodzic pozostaje
depth1/1 fragment/1 odnośnik. Snapshot odmawia LISTS_BEFORE: PRE
ENTRY_ALIGNMENT18. Jedyna kwalifikacja sync state1 kończy się PRE_READ12/
OWN_ID_READ20. W jej zakresie odczytano dokładnie8192 zależności/69117B;
to pełny RDS_RANGE_LIMIT, a końcowa odmowa próbki nie zachowała reason RDS.
45 pełnych proofów/246 memo w całym żądaniu,12 poza zakresami,
final99084us; actor1231088/source646305us są zagnieżdżone, nie sumować.
Semantyczny POST ponownie nie dotarł do modelu BlockList; brak jego
odbioru nie jest dowodem błędu formatu.

Dodatkowy ROOT3619 kończy się analogiczną odmową kwalifikacji PRE,
z8192 zależnościami/69048B. Nie przypisywać mu etykiety Religii;
wcześniejszy PRE zachował osobną odmowę właściwości węzła15, nie jest
to przyczyna terminalnego braku odczytu ID w sync.

Kod potwierdza limit8192 zakresów i osobny odczyt każdego ID podczas
nowej kwalifikacji. Zapełnienie odtworzono na własnych dużych listach,
z konkretnym reason2 RDS. Przygotowanie pakowania wyłącznie ID znanych
list, bez obcego payloadu, opisano wyżej; nie zmienia final2 lub terminu.

**Faza58 zakończona. Gra nie jest już potrzebna i można ją zamknąć
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Nie ponawiać
Religii ani udanej kategorii na7F78. Powroty i mapa nadal osobno.

## Przygotowanie po sesji57 — ruch panelu i relokacja list

Zmiana dotyczy dwóch wykazanych granic: strzałki/Tab po poprawnym
otwarciu kategorii oraz kwalifikacja synchronizacji po zmianie tablicy
callbacków. Nie zwiększa limitu ani nie zmienia dopuszczenia akcji gry.
Wynik końcowej kompilacji, instalację i ocenę NVDA podaje STATUS.

**7F78 zbudowana, zainstalowana i uruchomiona**: Core
7F78BF83B73F224ABDA3473EDBB4F4A597784E959573B9E8F2CE200EF2420B8D,
image9887744, Werror;18 zestawów C15429 + parsery567 =15996 PASS.
Frame765/provider832/boundary4004/nav1468. Poprawne niezmienione receipts
zweryfikowano; po doprecyzowaniu testu odmowy właściciela ponowiono tylko
zmieniony fixture. [Artefakt](../build/reports/lobby-stabilization-artifact-7F78BF83B73F-20261020.json)
SHA043D48D3B4916D7369245E9EEF682CBD228E65E1E063CEE3C9F0CB51D49E8FFF,
[audyt449/38](../build/reports/tooltip-panel-key-sync-audit-7F78BF83B73F-20261020.json) PASS.
Narzędzia po przeglądzie/AST:
Audit-EU5TooltipPanelKeySync-20261021.ps1
SHAFB69750FBD2E1A011DBD88B0559D161B5457926870BD56164FC28BFCFA077EAE;
Install-EU5TooltipPanelKeySync-20261021.ps1
SHA2265A61950017665FACB4B0AC39BE44BA130FD3D4492902817061953EEFAE178;
Start-EU5TooltipPanelKeySyncTrial-20261021-58.ps1
SHA981D9DA173A2B9BC84EA5F1CCF66CA4F298E8663802D6C2E5AB8B4EA2035B78F.
Instalacja02:38 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i kopia1E68 PASS:
`build/inprocess-backups/20261021-023828-020-tooltip-panel-key-sync-8951245b/`.
Instalator nie uruchomił gry. Oddzielny [start58](../build/reports/tooltip-panel-key-sync-start-20261021-58.json)
po nowej jednorazowej zgodzie00:39:16 UTC/02:39 lokalnie potwierdził
loaded7F78/files4/image9887744, PID34180/creation134370167587376524,
EXEbase140700125233152, Corebase140713952739328. Bez wejścia/kampanii.
Start58 zużyty; następny59 wymaga nowego jednorazowego launchera i nowej
zgody bez prefix_rule, oddzielnej od instalacji. Faza57 zamknięta, bez
dodatkowej próby starej DLL. **Gra jest teraz potrzebna do fazy58:**
kategoria Dyplomacji Alt+T → Dół raz → Tab raz, bez Enter na odnośniku;
po zapisaniu raportu próba dziecka Religii. Odsłuch i pełny koszt nowych
ścieżek pozostają niepotwierdzone. Bez kompilacji/Ghidry podczas próby.

### Spójny ruch i odczyt panelu MAP

`tooltip_child_read_scope.inc` obejmuje teraz także Góra/Dół/Home/End,
Tab/Shift+Tab, powtórzenie oraz Enter na treści. Jedna czysta operacja
kontrolera używa tymczasowego stosu, jednego proofu źródła i dwóch
końcowych kontroli zależności. Zagnieżdżone kontrole dziedziczą wyłącznie
ten zakres. Commit pozycji i obszaru następuje po final2; do dwóch
prywatnych zapowiedzi trafia do mowy poza RDS. Nieudana finalizacja
zachowuje stos, ticket i obie pozycje. Rzeczywista, spójnie potwierdzona
utrata źródła nadal może unieważnić panel. Aktywny producent daje BUSY
bez zmiany pozycji lub odtwarzania żądania.

Open, Escape, Invalidate i Enter na odnośniku są poza tą drogą. Ostatni
zachowuje odrębny kontrakt przygotowania dziecka; pomocnik ruchu nie
może wywołać providera ani powrotu. Limit500ms, fokus, pauza, generacja
i guard HWND pozostają bieżące, także podczas końcowej kontroli i mowy.

Każdy taki klawisz dostaje własny intent i pusty profil przed kolejką
HWND. Oddzielny `tooltip_key_read_diagnostic.inc` zapisuje numeryczny
rekord `v=1 stage=panel_key` dopiero w workerze po callback0. Obejmuje
także spóźniony lub niewykonany job, transport/abandon/invalidate,
pozycje przed/po, scoped proofs, unscoped proofs, memo, zakresy, koszt
read/final/total oraz pierwszą odmowę. Nie pożycza serialu ani pomiarów
ROOT/CHILD. Czasy są zagnieżdżone; nie sumować ich. Maksymalnie128
rekordów po mniej niż1024B, bez tekstu, nagłówków, nazw lub adresów.
Czytnik sprawdza wersję, kompletność, limity, unikalność intentów i
przypisanie do bieżącej sesji, a kopię raportu zapisuje bez nadpisania.

### Świeża tożsamość własnego callbacku po relokacji

Istniejący [kontrakt FunctionList](../build/reports/tooltip_engine_post-update-callback-contract-20261008.md)
potwierdza, że Add3297FE0 przy braku pojemności przenosi tablicę oraz
inline funktory. Pełna Ghidra Add3297FE0:1DE i Remove9ACE80:81 znajduje
się w istniejącym TEMP `tooltip-native-frame-callback-registration-20261008.txt`,
SHA6D41070B1D36584BD216752FFDAE11404B817D7BECD176B5DA71EBE4EA7231AA.
Ponowny przegląd21 października wykorzystał pełny istniejący przepływ,
bez nowej autoanalizy lub kopiowania kodu gry. Niezależne instrukcje
copy329FAF0 i relokacji85EDA0 pozostają w TEMP
`tooltip-post-callback-copy-erase-lifetime-20261008.txt`,
SHA5F798B029760807C82882F5BD7A1D9D7E8F7D41A3ED98BBF87F4B899CEF26D70.
Ten ostatni plik zawiera ograniczone regiony instrukcji; nie jest
raportem pełnej dekompilacji wszystkich funkcji. Add nie zapewnia
unikalności ID. Adres wpisu i inline funktora nie są tokenami lifetime.

Zwykły odczyt callbacków/snapshotu pozostaje ścisły. Wyłącznie pojedyncza
kwalifikacja synchronizacji może odtworzyć adres własnego wpisu z nowej
tablicy i starego logicznego indeksu. Wymaga tego samego właściciela i
listy, poprawnej starej tożsamości oraz wzrostu count ponad starą
capacity i wzrostu capacity. Dalej sprawdza własne ID, kanoniczną VT,
invoke, funkcję i opaque. Ograniczony odczyt ID obu znanych list wymaga
dokładnie jednego wystąpienia własnego ID; bez szukania payloadu lub
zastępowania zmienionej pozycji inną. Zewnętrzny funktor musi zachować
adres, a przeniesiony inline musi pozostać dokładnie entry+8.

Obie listy przechodzą ponowny pełny odczyt i końcowe kontrole źródła,
wątku i fazy. Dopiero wtedy można unieważnić poprzednie wyniki i
rozpocząć nową epokę. PRE po dopisaniu używa istniejącego
Remove → naturalny drain → Add własnego wpisu; zmiana samego POST
jedynie odświeża parę bez zbędnego Remove PRE. W obu przypadkach
potrzebne są dwie nowe zgodne pary. Nie odnawia się terminu ani
bind/Show. Druga zmiana list kończy próbę. Odmowy starego adresu mogą
uruchomić tylko kwalifikację, bez automatycznego dopuszczenia zmiany.
Szczegółowy trace zachowuje przyczynę odmowy relokacji: FRAME_LIST
detail101..107 dla PRE lub111..117 dla POST: właściciel, brak starej
tablicy, stary indeks, stara pojemność, stary adres wpisu, brak
wyczerpania starej pojemności, brak jej wzrostu. Nie udaje pełnego
maskowania BASELINE, jeśli nie odczytano wszystkich pól.

Fixtures obejmują zewnętrzne i inline funktory, relokację PRE/POST/obu,
append PRE z relokacją POST oraz odmowę duplikatu/usunięcia ID,
przesunięcia wpisu, zmienionej funkcji/opaque/właściciela i drugiej
próbki. Błędny odbiorca może rozpocząć kwalifikację, lecz odmawia
przed Remove/Add. Test ruchu używa rzeczywistego kontrolera i TTM/RDS:
oba obszary, osiem klawiszy, jeden proof, oba końcowe race, BUSY,
brak prowizorycznej mowy/pozycji oraz błąd kanału mowy.

To przygotowanie nie jest wynikiem NVDA. W1E68 Religia57 nie dotarła
do semantycznego POST, więc nadal nie potwierdzono czytnika BlockList.
Escape Zestawów/Zasad i historyczna mapa wymagają osobnych kontraktów;
ta zmiana nie omija ich blokad. Faza57 zakończona. Bieżąca faza58 wymaga
gry: kategoria Dyplomacji z Góra/Dół i Tab, potem dziecko Religii,
z raportem pojedynczego klawisza zamiast powtarzania1E68.

## Sesja57 — 1E68, kategoria Dyplomacji

Użytkownik: treść jest odczytywana; przy przejściu do kolejnych linii
zdarzają się timeouty, po których linie ostatecznie są czytane. Tab powoduje
timeout i zamknięcie panelu. Listy odnośników ani dziecka nie oceniono.
Nie powtarzać kategorii na tej DLL.

[Raport01:56 lokalnie](../build/reports/tooltip-read-cost-evidence-38408-134370138095117691-20261020-235640-1578482-7ada71a1b77943e9ad407538ef025f88.txt),
SHA BADA343AA8AD7FAFCE713DE7FF6D46D100DB9319F2A9F0288B66C3CD3B33A678,
ma zgodne PRE/POST sesji57/PID38408/creation134370138095117691,
EXE1.0/C0DB/manifest4/files4/loaded1E68/archiwum, inputs_unchanged,
reader_complete i dwa kompletne32-wierszowe trace. Bez treści lub pamięci
gry, wywołań natywnych i wejścia. Log zawiera dwa zakończone ROOT tego
samego źródła; nie są to dwa profile ruchu strzałkami:

-1528: engine TTE_OK/presentation TT_OK,30 węzłów/2 segmenty/133 znaki,
 głębokość1,2 fragmenty i1 odnośnik. Elapsed1422ms; UI job109ms/CURRENT,
 validation94ms. Całe żądanie58 proofów/237 memo,34 poza zakresem;
 final91807us. Publikacja ACTOR/SOURCE ma1 zakres,1 proof/59 memo,
 brak odmowy; zagnieżdżony HIDDEN1/nested8/96 memo bez własnego proofu.
-1544: ten sam rozmiar dokumentu, TT_OK, elapsed953ms; UI job94ms/CURRENT,
 validation78ms.55 proofów/231 memo,35 poza zakresem, final60756us.
 Publikacja znów1 zakres/1 proof/59 memo; brak terminalnej odmowy formatu.
 Czasy zakresów, źródła, aktora i walidacji są zagnieżdżone — nie sumować.

Otwarcie jest poprawą wobec500ms/BUSY/TIMEOUT w56 i ma teraz potwierdzenie
NVDA. Nie oznacza pełnego odbioru: nawigacja i dostęp do1 rozpoznanego
odnośnika pozostają niesprawne. Bieżący log zapisuje completion, Enter/
Escape, lecz nie pełny profil PREVIOUS/NEXT/NEXT_AREA ani późnego finish
tych klawiszy. Nie przypisywać liczników ROOT timeoutowi Tab. Kod nadal
kieruje te klawisze do `tt_ui_step` poza wspólnym zakresem completion;
to cel następnej poprawki/diagnostyki po zamknięciu tej fazy, bez zwiększania
500ms. Zachować wynik/profil i pozycje pojedynczego klawisza, guard oraz
informację, czy timeout cofnął pozycję, czy unieważnił cały panel.

W tym samym raporcie mapa ponownie zachowała clause22 i publiczną
tożsamość name_length27/name_idE0048806336D2EEC/VT656D6E8, znany wariant
CountryMapTooltip_political, z dwoma wpisami przodków. To nie dowód stanu
ładowania lub modalności i nie nowe dopuszczenie powierzchni.

### Religia57 i zakończenie fazy

Użytkownik: „Nie można potwierdzić stabilnej treści podpowiedzi”.
[Raport01:59 lokalnie](../build/reports/tooltip-read-cost-evidence-38408-134370138095117691-20261020-235926-8783613-d19d9e5727e74282b418814214143e55.txt),
SHA F396AB9A160AE9CBF86A6F4CC2402486520BCE6E94B1D950D5162415D8DC794F,
potwierdza PRE/POST sesji57/EXE/manifest4/files4/loaded1E68/archiwum,
inputs_unchanged, reader_complete i12 kompletnych trace, w tym32 wiersze3050.
Bez treści, pamięci gry, wywołań natywnych lub wejścia.

ROOT3047:984ms,39 znaków/1 odnośnik, odczyt rodzica zakończony.
Child_prepare1:18271us,1 proof/18 memo/0 unscoped, key_age141ms,
CHILD3050 zakolejkowane. CHILD kończy się1610ms/TT_UNSTABLE, nie timeoutem:
witness TNF_LIST_CHANGED7/stage5, PRE BASELINE56/mask136; jedyna próba sync
ma state1 (attempted, bez accepted), clause17/POST_READ, list kind2,
reason17/ENTRY_BELOW/mask0. Zachowany adres własnego wpisu POST jest poniżej
bazy aktualnej tablicy, zanim czytnik potwierdzi ID i odbiorcę. Sam wynik
nie rozstrzyga relokacji tablicy, zmiany właściciela ani zachowania callbacku.
Nie omijać kontroli ani dopuszczać listy po samym wzroście count.
Brak semantycznego POST/modelu: nowy BlockList nie został w tej próbie
sprawdzony i nie odmawia go ten raport.46 proofów/255 memo/12 unscoped,
final96041us, actor1227801us/source656046us zagnieżdżone. Parent depth1,
1 fragment/1 link zachowany przy terminalnej odmowie. Późniejszy origin_invalid
po3688ms jest osobnym zdarzeniem, nie przyczyną odmowy3050.

Raport zawiera też dodatkowe ROOT oraz navigation bez pełnego własnego
profilu klawisza; nie przypisywać im nazwy elementu lub oceny NVDA.
**Faza57 zakończona. Gra nie jest teraz potrzebna i można zamknąć ją
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Nie ponawiać prób
na1E68. Następny krok: spójny odczyt ruchu/Tab z osobnym identyfikatorem
i kosztem klawisza oraz pełna kwalifikacja tożsamości list przy zmianie
tablicy, z wymaganymi brakującymi dowodami. Limit i jeden bind/Show pozostają.

## Przygotowanie po sesji56 — publikacja i wspólny model bloków

Zmiana kosztu dotyczy czystego przygotowania panelu MAP na HWND, po
zakończeniu transportu. `tooltip_child_read_scope.inc` obsługuje także
completion korzenia/dziecka: preflight, istniejące otwarcie/push, parse,
kontrole stosu i trzy zapowiedzi wykonują się raz na tymczasowym stosie
w jednym `read_once_boundary`. Zagnieżdżone czytniki dziedziczą zakres;
pierwszy proof źródła jest pełny, kolejne korzystają z memo tej operacji.
Wszystkie zależności nadal przechodzą final2. Mowa jest tylko buforowana,
bez wywołania Controller Client, requestu providera lub powrotu wewnątrz
próbki. Po poprawnej finalizacji następuje commit i prywatna mowa poza RDS,
z dotychczasowymi świeżymi kontrolami źródła/fokusu/terminu przy API mowy.
Zakres nie przechodzi przez mowę, oczekiwanie, klatkę ani native call.

Nieudana finalizacja przywraca cały stos, ticket i serial przed pojedynczą
odmową poza zakresem. Rodzic zachowuje obszar i obie pozycje. BUSY preflight
zachowuje ticket, nie korzysta z dawnego `last.opened` i nie wysyła akcji.
Środowisko zakresu sprawdza też bieżący `thu_guard` przed/po final2.
Dotychczasowe500ms UI/publication deadline, jeden bind/Show i cleanup bez
zmian. Trace ACTOR/SOURCE opisuje nowy zakres publikacji pod tym samym
serialem; nie jest to jeden proof na całe żądanie ani cache przez mowę.

Nowy model Religii56 rozpoznano jako
`CPdxPtr<NGuiTooltips::SBlockList>`: descriptor75EE0E8/VT6325900,
extractorEB3120:6D, descriptor getterEDBAA0:5B, rejestracja128C90:F7,
dynamiczny typ pod84175E4. Pełna celowana Ghidra12.1.4 i niezależne
instrukcje potwierdziły inline/indirect aktywnego wskaźnika oraz powiązanie
obu wpisów extractora z rejestracją. Wspólny reader ma dwie dokładne
trasy TitleDesc i BlockList; każda wymaga własnego deskryptora, gettera,
VT i zarejestrowanego typu. Nie dopuszcza innych CPdxPtr przez RTTI/tag.
Obserwuje wyłącznie tożsamość aktywnej reprezentacji, bez pointee, payloadu,
gettera, evaluatora lub refcount. TPdxRef<CReligion> pozostaje osobnym
wariantem. To wspólna obsługa korzenia i węzłów wewnętrznych, bez wyjątku
dla kraju, religii lub nazwy ikony.

[Metadane PE/pdata/unwind, przypięty raport56](../build/reports/tooltip-model56-static-20261020-233926-a6ca11d5ba.json),
narzędzie `Read-EU5TooltipModel56-20261021.py`
SHA8EEC53A0A86EAE3FE02C0BE05D49CD33A93EF957240D40AB014A649357B64286.
Instrukcje wyłącznie TEMP: `tooltip-model56-instructions-20261020-233926-a6ca11d5ba.txt`,
SHA E10D2AC33EDA2A8CC6E44EFA6FD7743F15577C652D0A575C6620BBEEC9B46BF8.
Pełna Ghidra wyłącznie TEMP: `tooltip-model56-flow-20261021-267bfc85.txt`,
SHA159235D0B7E85CB02FC11F8ED27AF20168A77A5A63F4D3C70F93AB74164FE0B5.
Bez pełnej autoanalizy, procesu gry, native calls lub kopii kodu w projekcie.

Techniczne fixtures: realny kontroler completion + rzeczywisty TTM/RDS
nad własną pamięcią;1/16/128 odnośników, korzeń i dziecko, jeden pełny
proof mimo wielokrotnych kontroli źródła. Oba przebiegi final2 wykrywają
mutację: zero mowy/commitu i zachowany rodzic/ticket. Osobno BUSY ze starym
`last.opened`, terminalna odmowa, błąd mowy i kolejność trzech zapowiedzi
po wyjściu z RDS. Fixtures modeli obejmują obie rodziny × korzeń/wnętrze ×
inline/indirect, zmianę wskaźnika/typu/VT, pomieszanie getterów i brak odczytu
payloadu/prywatnego tekstu. Wynik kompilacji i stan instalacji w STATUS.
Wspólna **1E68 zbudowana, zainstalowana i uruchomiona**: Core
1E68A466235BC9A3CD8DB6C001E0BE2B953330D9F9E5C45F8FB02CEE40215A8C,
image9863168, Werror,18 zestawów C14426 + parser533 =14959 PASS.
Reader359/boundary3095/nav1464; niezmienione receipts zweryfikowane.
[Artefakt](../build/reports/lobby-stabilization-artifact-1E68A466235B-20261020.json)
SHA B4BFBF6EFAEE9BDF4CA7E4CC7C84A9271EF5955E5D2E0DF85D9C2D7C4C4FEFB3,
[audyt448/38](../build/reports/tooltip-publication-family-audit-1E68A466235B-20261020.json) PASS.
Przygotowane narzędzia/AST: Audit SHA ED98EC5884747EB1F627619E3807B2C513F2D33AB0B32B4493421651105751E6;
Install SHA4EA756A1DF16BBDB0827B67E78EB200CFC6E2979EC7750FD39B0EC9B5C76DDEA;
oddzielny start57 SHA C98E16278B26020E3E8A27D7C83DC024F9AD19E4A5E2D17CC2A698A385A1D7C9.
Instalacja01:48 lokalnie po osobnej zgodzie: fresh closed/EXE1.0/C0DB/
manifest4/files4 i kopia F27D PASS:
`build/inprocess-backups/20261021-014853-232-tooltip-publication-family-ae66728e/`.
Instalator bez startu. Oddzielny [start57](../build/reports/tooltip-publication-family-start-20261021-57.json)
po nowej jednorazowej zgodzie23:50:07 UTC/01:50 lokalnie potwierdził
loaded1E68/files4/image9863168, PID38408/creation134370138095117691.
Bez wejścia lub kampanii.57 zużyty, następny58 wymaga nowej zgody bez
prefix_rule. Faza57 zakończona; jej wyniki są wyżej. Nie ponawiać1E68.
Gra nie jest obecnie potrzebna do przygotowania, można ją zamknąć zwykłym
sposobem. Pełny odbiór treści, powroty i mapa nadal pozostają osobnymi brakami.

## Sesja56 — F27D, dziecko Religii

Użytkownik: nieobsługiwany format/źródło.
[Raport01:20 lokalnie](../build/reports/tooltip-read-cost-evidence-48772-134370117128222623-20261020-232045-6095754-b8458efbf1d6475ea79c8084efebbe89.txt),
SHA35B2F8CF6EF3B2D2ADDD5CDDF9F494E10A5D78F0FFBC53332152277CCC1074AF,
potwierdza PRE/POST sesji56, EXE1.0/C0DB, manifest4/pliki4,
loadedF27D/archiwum oraz30 wierszy trace2315. Odczyt logu po zgodzie
zakończył się poprawnie; późniejsza obawa użytkownika o przypadkową
odmowę nie oznacza utraty tego raportu ani potrzeby jego powtarzania.

- ROOT2312 zakończony969ms,39 znaków/jeden odnośnik. Child_prepare1:
 21907us, jeden pełny proof/memo18/unscoped0, key_age110ms, queued2315.
- CHILD2315 zakończony1875ms, UNSUPPORTED, bez timeoutu tej próby.
  Synchronizacja osiągnęła state31 (seam_ready/rearmed), registration_polls4,
  skipped1; pojedynczy bind/Show. Nie jest to jeszcze odbiór pełnej treści
  lub gwarancja czasu innych tooltipów.56 proofów/14 poza zakresami,
  memo313/final136336us; actor1470980us/source761141us to czasy zagnieżdżone.
- POST first epoka0 zachował LIST_CHANGED; po dozwolonej synchronizacji
  POST last epoka1 wskazał MODEL_ROUTE22: node23, VBox630FE00,
  type399/tag2/final1, descriptor75EE0E8/getterEB3120, indeks2, reader_step38.
  Czytnik przeszedł wcześniejszy TPdxRef<CReligion> i nie odmawia go w tym
  miejscu. Kolejny dokładny wariant nie może pożyczać CPdxPtr ani układu
  na podstawie samego RTTI. Wymaga pełnego powiązania extractor/descriptor/
  rejestracja i rodzina, z niezależnymi instrukcjami, po zamknięciu fazy prób.

Nie ponawiać Religii na F27D.

### Kategoria Dyplomacji56

Użytkownik: timeout. [Raport01:22 lokalnie](../build/reports/tooltip-read-cost-evidence-48772-134370117128222623-20261020-232226-1331550-1afa6c9ff22d470a9f16f6f41dcc96a6.txt),
SHA2EAC97F9349CBFA1CA553C68C50364E3C4CE735B1F0295514A798AE3C6949ED6,
ma zgodne PRE/POST sesji56/EXE/manifest4/pliki4/loadedF27D/archiwum,
kompletny31-wierszowy trace3201. Dane opisują inny etap niż dawny
UNSUPPORTED/3310:

- ROOT3201: transport zakończony, engine TTE_OK, rzeczywisty dokument
  30 węzłów/2 segmenty/133 znaki, bez opublikowanej warstwy UI. Reader
  przeszedł dotychczasowe Icon19F i VBox3310; nie ma terminalnej odmowy
  modelu/formatu. Chwilowe PAIR/PRE_MISSING w historii nie odrzuciły
  późniejszych zgodnych par; końcowy witness OK/snapshot stage12.
- Prezentacja TIMEOUT: elapsed1750ms, ui_job_calls1, ui_job_ms500,
  transport UI BUSY1, ui_job_result12/stage3. ui_validation10 pochodzi
  z TNR_CURRENT0, nie dowodzi utraty źródła. Odbioru treści NVDA brak.
  Następny cel kosztu: czyste przygotowanie/commit prezentacji w dzierżawie
  HWND; nie wydłużać jej500ms ani nie publikować przed final2.
-100 pełnych proofów,163 memo,68 proofów poza zakresem (742619us),
  final105956us. Czasy zagnieżdżone, nie sumować z actor730647us.
  registration_polls3/skipped1; brak ponowienia bind/Show lub akcji.

### Relacja Dyplomacji56 i zakończenie fazy

Użytkownik: timeout. [Raport01:24 lokalnie](../build/reports/tooltip-read-cost-evidence-48772-134370117128222623-20261020-232445-0175415-eb9cdd5cf33e41608935927d13d2ae80.txt),
SHA B957DBAFAB0B6220508458A8F43B5A0E7BCE06CE5E754E0D132B82F77B3F6C18,
potwierdza PRE/POST sesji56, EXE/manifest4/pliki4/loadedF27D/archiwum,
inputs_unchanged i kompletny31-wierszowy trace4666. Czytnik bez pamięci gry,
natywnych wywołań lub wejścia. ROOT4666 osiągnął engine TTE_OK:
30 węzłów/2 segmenty/2135 znaków. Prezentacja TIMEOUT1750ms,
jeden UI job500ms/BUSY1/stage3, ui_validation10/TNR_CURRENT0.
100 proofów,163 memo,68 poza zakresami (779065us), final106774us;
actor752495us/source384093us to czasy zagnieżdżone. registration_polls3/
skipped1. Końcowy witness OK/stage12, bez terminalnej odmowy formatu.
To potwierdza wspólną lukę publikacji obu mechanizmów Dyplomacji,
nie odczyt treści przez NVDA. Nie podnosić limitu500ms.

**Faza56 zakończona. Gra nie jest teraz potrzebna i można zamknąć ją
zwykłym sposobem; nie potwierdzono zamknięcia procesu.** Nie ponawiać
prób na F27D. Następny krok: czysta prezentacja w jednym zakresie,
tymczasowy stos do final2, mowa po wyjściu; osobno pełna rodzina modelu399.

## Przygotowanie po sesji55 — F27D

**F27D zbudowana, zainstalowana i uruchomiona; brak nowej oceny NVDA.** Dwa
rozpoznane problemy sesji55 połączono przed następną instalacją:

- `tooltip_registration_wait.inc`: dwie zgodne, wąskie próbki source/context,
  właściciela FunctionList, iteracji/pending i pełnej tożsamości własnego
  odbiorcy POST. Opcjonalna bramka TNP_REGISTER/SYNC_PAIR działa wyłącznie
  przy własnym odd maintenance (Remove wydane), nieaktywnym obserwatorze,
  właściwym HWND/serialu i bieżącym środowisku transportu. TRUE oznacza
  tylko dalsze oczekiwanie, zero Add/ARM/source proof/snapshot. Zanik pending
  lub niezgodność próbki prowadzi do dotychczasowej pełnej drogi, nie daje
  uprawnienia działania. Nie ma memo przez YIELD, native call lub klatkę.
  Transport nadal sprawdza fokus/pauzę/generację/anulowanie i pierwotny termin;
  abort przechodzi do dotychczasowego cleanup. Bind/Show i limity bez zmian.
- Osobne registration_polls/skipped są zerowane dla nowego żądania,
  publikowane dopiero po DONE/QUARANTINE z dokładnym serialem, jako
  `registration_schema=1`. Parser dopuszcza dawny zapis bez rozszerzenia,
  lecz odmawia niekompletnej/nieznanej wersji, przepełnienia, prywatnego pola
  i skipped>polls. Same liczniki nie są proofem skutku lub treści.
- VBox630FE00/applyE10470 oraz HBox630F7E0/applyE10DF0 mają wspólny
  konsument właściwości3310/3A2F E26310:145. Dokładne pola zastosowanego
  CString/controller/dirty to3B0/3E0/400, **inne niż**368/398/3B8 zwykłego
  UberWidget. Czytnik wybiera układ wyłącznie przez dokładną parę VT/apply.
  Nie uruchamia setterów/controllerów/Any-getterów. Final2 i dwie próbki
  semantic obejmują zmianę stanu przy niezmienionym body. Nie dopuszcza
  pozostałych klas z audytu78 na podstawie RTTI lub podobieństwa.

Źródła: [statyka PE/pdata/unwind i piny pomiaru55](../build/reports/tooltip-string-family55-static-20261020-225004-780996b133.json),
narzędzie `Read-EU5TooltipStringFamily55-20261021.py`
SHA ADE3707083CBEE85BF1FE08A3CF92296C0D1A0C5F78743EB1DB0411E434C3373.
Instrukcje tylko TEMP, SHA AE0830F9D53B64A759B4AFFE037659DB8325E128A3A51EDCDE8649661AD0B080;
potwierdzono wywołania wspólnego konsumenta, odczyt3E0, CString3B0
i zapis flagi400. Pełne raporty Ghidry12.1.4 wyłącznie w istniejącym TEMP:
`tooltip-string-family55-flow-20261021-4ee2d638.txt`
SHA A166D4425333FA05435990A80ACA65FDD2B90B873A9FAD2E27609FA239D17091
(E10470:414/E10DF0:414) oraz `tooltip-string-family55-consumer-20261021-7cdce09e.txt`
SHA8533A6E4BA8552CDB040BB5163BA06DC0C7D43FB55CBF61FF2A9D3EBA17D6856
(E26310:145). Deklaracja obu aliasów i zwykły consumer z sesji53 pozostają
wcześniejszym, odrębnym dowodem. Runtime55 obejmuje VBox w dwóch próbkach;
HBox ma obecnie dowód statyczny i fixtures, bez nowego odsłuchu.

Core F27D8DA2BE80…, image9859072, Werror;18 zestawów C12252 + parsery533:
**12785 PASS**. Provider832 obejmuje100 wybudzeń bez source/snapshot,
powrót do pełnego proofu po drain, utratę źródła, cancel i timeout bez
ponowienia Add/bind/Show. Nav1464 obejmuje rzeczywistą wąską bramkę nad
własną pamięcią:100 próbek, zmianę w trakcie dwóch odczytów, zmianę właściciela,
receivera, iteracji i kontekstu. Reader315 obejmuje3 rodziny × oba aliasy ×
inline/heap oraz zmianę stanu/controllera/klasy. Niezmienione receipts
zachowano po weryfikacji. To testy techniczne, bez wywołań gry lub NVDA.
[Artefakt](../build/reports/lobby-stabilization-artifact-F27D8DA2BE80-20261020.json),
SHA0C8AACDD01C1A5A8B4E23B8E619B30C519FD0D0E9695C71EB6669B8C9BB2E883;
[audyt448/38](../build/reports/tooltip-sync-family-audit-F27D8DA2BE80-20261020.json) PASS.
Instalator SHA2099502216198635CCCED2BCDC1498AB778DB5E6E78562A434720C3C278D6B1D
i odrębny start56 SHA357C4F7F4C6B74A046ED679C6938217A902D775CC8F5563DF4939D0D98698CB9
przygotowane/AST i piny przejrzane. Instalator po osobnej zgodzie01:12
lokalnie potwierdził fresh closed/EXE1.0/C0DB/manifest4/pliki4 i backupDF4E
`20261021-011216-450-tooltip-sync-family-1f160d0a`; nie uruchomił gry.
Osobny [start56](../build/reports/tooltip-sync-family-start-20261021-56.json)
po nowej jednorazowej zgodzie23:15:10 UTC/01:15 lokalnie potwierdził loadedF27D/
pliki, PID48772/creation134370117128222623. Bez wejścia lub kampanii.
Start56 zużyty; następny57 wymaga nowej jednorazowej zgody bez prefix_rule.
Faza56 zakończona, wyniki powyżej. Klawisze bez zmian; pełnej treści
Religii i odsłuchu Dyplomacji nadal nie potwierdzono.

## Sesja55 — DF4E, dziecko Religii

Użytkownik: TIMEOUT. [Raport00:39 lokalnie](../build/reports/tooltip-read-cost-evidence-31324-134370092305257690-20261020-223907-2160150-b1fb728aa5294ce1b8e958597542e87e.txt),
SHA9EEA3A4E29425FA429143ECD2FDE38EBAA581DA3F15EE033D0E177CA8C23EFF0,
ma kompletne PRE/POST sesji55, EXE1.0/C0DB, manifest4/pliki4,
loadedDF4E/archiwum i32 wiersze trace. Czytnik nie pobiera pamięci gry
ani nie wysyła wejścia. Pierwszy odczyt w sandboxie nie widział procesu;
ponowienie poza sandboxem po zgodzie potwierdziło tę samą sesję55.
Brak procesu w sandboxie nie był dowodem zamknięcia EU5.

- Rodzic ROOT1860:1156ms,39 znaków/jeden odnośnik, odczyt zakończony.
- Nowy child_prepare intent1: committed1, jeden sample, jeden pełny proof,
  memo18, unscoped0, scope1/max1; read23226us, final1687us, total25250us
  (czasy zagnieżdżone). Zaplanowany CHILD1863 został zakolejkowany,
  key_age125ms. To runtime potwierdzenie usunięcia dawnej blokady przed
  transportem, **nie odbiór pełnej treści dziecka**.
- CHILD1863: timeout2328ms; retired2422ms daje dopiero wiarygodny profil.
  Actor1787431us, source calls121/917807us (zagnieżdżone), boundary29/
  744072us. Read-cost:55 pełnych proofów,314 memo,154688us final2.
  Poza zakresem13 proofów; max1 na zakres. Właściwy koszt pozostał
  rozłożony na wiele zakresów aktora; nie przypisywać go etapowi Enter.
- PRE przeszedł; POST odmówił przed semantyką: FRAME_LIST/detail1,
  TNF_LIST_CHANGED7. Synchronizacja state7: attempted/accepted/seam_started,
  bez seam_ready/rearmed. Żądanie wyczerpało pierwotny termin w SYNC_PAIR16;
  późne ENV12 runtime to skutek zakończonego środowiska, nie przyczyna
  zastępująca pierwszą odmowę listy. Nie ma odmowy modelu lub formatowania
  pozwalającej ocenić czytnik TPdxRef w tym CHILD.

Nie ponawiać Religii na DF4E.

### Kategoria Dyplomacji55

Użytkownik: nieobsługiwany format/źródło.
[Raport00:40 lokalnie](../build/reports/tooltip-read-cost-evidence-31324-134370092305257690-20261020-224043-6164202-f83ad33b0ba5443991a246e8a2223722.txt),
SHAEE9D7F94EE0EC622DD08BF3D947C6D5D27188AAA1758F05E47CB90963B799ACB:
sesja55/EXE/manifest4/pliki4/loadedDF4E/archiwum PRE/POST PASS,
ROOT3097 ma kompletny29-wierszowy trace.

- UNSUPPORTED,859ms, bez timeoutu. Nowy renderer Icon19F/node10 przeszedł
  do późniejszej odmowy: POST first READER_REASON14/detail4, node21,
  VT630FE00, property3310, scope widget0, reader_step26. To wejście do
  `tnr_uber_string_stamp`, który dopuszcza dotąd wyłącznie VT6315CE8/
  applyE09DE0. Nie pożyczać pola368 od innej klasy bez potwierdzenia jej
  apply/delegacji i konsumenta. Późny PRE_MISSING nie zastępuje pierwszej
  odmowy. Nie ma jeszcze pełnego dokumentu ani odnośników do odsłuchu.
- PRE2/POST2;44 pełne proofy,38 memo,27 proofów poza zakresami,
  final49807us. Actor636716us/source339218us to czasy zagnieżdżone.
  Model przeszedł; brak nowego dopuszczenia klas na podstawie samego RTTI.

Relacja3723: użytkownik również odmowa formatu/źródła.
[Raport00:41 lokalnie](../build/reports/tooltip-read-cost-evidence-31324-134370092305257690-20261020-224153-4008422-7289f02f2f04441b9f5123dd142e53f7.txt),
SHA29807B7C0D809008D5FD840BF066EAAF12AA9F988CE37897C3EBAB9A031CA9DD,
ma kompletne PRE/POST i29 wierszy trace3723.953ms, ten sam POST first
node21/VT630FE00/property3310/step26;50 proofów/27 poza zakresami,
41 memo/final65988us. Potwierdza wspólny wariant odmowy obu mechanizmów,
nie jest dowodem wszystkich ikon/państw. Nie ponawiać tych prób na DF4E.

**Faza pomiarów55 zakończona. Gra nie jest teraz potrzebna i można ją
zamknąć zwykłym sposobem.** Nie potwierdzono zamknięcia procesu.
Następny krok: koszt niedokończonego SYNC_PAIR oraz pełny kontrakt
apply/delegacji VBox630FE00 dla wspólnej właściwości3310. Istniejący
audyt klas jest mapą dowodów, nie zgodą na pożyczenie layoutu.

## Przygotowanie po sesji54 — 21 października

**DF4E zbudowana, zainstalowana i uruchomiona**, bez nowej oceny NVDA:

- Enter w MAP/odnośnikach jest wykonywany w istniejącej wyłącznej dzierżawie
  własnego UI na HWND, także dla rodzica LEGACY. `tooltip_child_read_scope.inc`
  uruchamia kontroler raz na tymczasowym stosie. Pełny source proof i wszystkie
  sąsiadujące kontrole tego rodzica dzielą jeden zakres oraz dwa końcowe
  sprawdzenia zależności. Po odmowie final2 oryginalny stos, serial, obszar
  i obie pozycje zostają zachowane. Callback tylko przygotowuje rezydentne
  tożsamości dziecka; mowa jest buforowana i dostarczana poza zakresem.
  Dispatch transportu następuje dopiero na workerze po całkowitym drain
  callbacku, z nowym source proofem i kontrolą konkretnego odnośnika/aktora.
  Zakres nie przechodzi przez drain, mowę, native call ani nową klatkę.
- Osobny numeryczny `tooltip-child-preparation-PID.txt`/v1 ma własny intent
  sprzed transportu. Rozdziela pełne proofy, użycia memo, sprawdzenia poza
  zakresem i czas final2; planned_serial nie udaje wykonanego żądania.
  Logger działa dopiero na workerze poza callbackiem/RDS. Nie ma w nim
  nagłówka, podpisu, tekstu, nazwy zestawu lub profilu poprzedniego ROOT.
  Parser z kontrolą kompletności jest przypinany do nowego artefaktu;
  dotychczasowe raporty sesji54 pozostają niezmiennymi dowodami.
- Właściwość Icon19F otrzymuje pasywny wariant **dokładnego** zmierzonego
  renderera CPdxGuiGfxTypeImageSprite: widget657F3A8/apply32832B0,
  D0→renderer65824E0/VT10→32B4500. Pełna Ghidra pokazuje delegację
  renderer+60→3283D10 oraz zastosowanie wyniku3237320 do pola+30,
  czyli renderer+90. Instrukcje niezależnie potwierdzają te przesunięcia,
  rozgałęzienie19F i zapis wskaźnika. Czytnik stampuje tożsamość tej trasy
  i już zastosowanego wskaźnika tekstury (także null); nie czyta payloadu
  zasobu ani nie wywołuje gettera, który może alokować/zmieniać refcount.
  Nie jest to dopuszczenie dowolnego Any lub callbacku scope TEXTURE.
  Nadal obowiązują źródło, modele, widoczność, dwie próbki semantic i final2.

Źródła statyczne: [piny PE/RTTI i pełne zakresy unwind](../build/reports/tooltip-renderer54-static-20261020-220630-da0a886ef3.json),
narzędzie `Read-EU5TooltipRenderer54-20261021.py` SHA
7488271EFBCA450379D1EF0E2A54F0AAA5249FEEE3B55FEAEA3FEF8FC9A654B7.
Instrukcje tylko istniejący TEMP, SHA84BA52BC259DBF9A6AB23B8C1207839AB8C5D4167D28FC2178D2080AF0F65033.
Pełny raport Ghidry12.1.4 w TEMP `tooltip-renderer54-flow-20261021-2659156a.txt`,
SHA16CCA7800C4C334C1452B4E032BA56D35089F68306BC448BC5A9F2E19753F8D9:
32B4500:BC,3283D10:7CC,3237320:27C. Nie korzystano tylko z dawnego
fragmentu85B. Pdata obejmuje też tablice skoków: liniowy Capstone nie
udowadnia wszystkich gałęzi; pozorne exits po tablicy nie są nowymi funkcjami.
Pełny przepływ pochodzi z Ghidry, konkretne odczyty/zapisy z instrukcji,
a tożsamość odbiorcy z dwóch wcześniejszych próbek runtime54.

Core DF4EB2408EE1…, Werror;18 zestawów C11653 oraz parsery521:
**12174 PASS**, zachowane zweryfikowane receipts niezmienionych jednostek.
Czytnik251: root/inner Icon, null/non-null applied texture, zmiany trasy
i stanu przy tym samym body, zero odczytu payloadu zasobu/prywatnego tekstu.
Boundary965: actual Enter i TTM memo,1–128 dodatkowych sprawdzeń, jeden
pełny proof; final2 mutation odrzuca pending i zachowuje całego rodzica.
Nawigacja1353; osobny parser sprawdza numeryczny intent i kompletność.
[Artefakt](../build/reports/lobby-stabilization-artifact-DF4EB2408EE1-20261020.json),
SHA3D96D5592B66D8AF6D4FD6E749E9625FA55062C0F2DB77F46877A90261C11CD1,
[audyt447/38](../build/reports/tooltip-child-renderer-audit-DF4EB2408EE1-20261020.json).
AST/piny przejrzane; instalator SHA5F9D90101CB357183F3A61530B452EBE6B153B9AC75255D68B885FD04BAAAC50
po osobnej zgodzie00:21 lokalnie potwierdził closed/EXE1.0/C0DB/manifest4/
pliki4 i backup2A20 `20261021-002102-529-tooltip-child-renderer-72d18a74`.
Nie uruchomił gry. Start55 SHA86A68A69552A0513E6B25EFD7E90CBD786FBDDB9C8A45940A46D673E944394DC
wykonał jeden start22:33:48 UTC po odrębnej jednorazowej zgodzie bez prefix_rule.
[Raport55](../build/reports/tooltip-child-renderer-start-20261021-55.json)
potwierdził loadedDF4E/pliki, PID31324/creation134370092305257690.
Bez wejścia lub kampanii. Start55 zużyty; następny56 wymaga nowej zgody.

Klawisze i limit bez zmian. Odsłuch pełnej treści nadal wymaga jednej
nowej wspólnej próby na uruchomionej DF4E.
Powroty Escape i polityczna podpowiedź mapy pozostają osobnymi brakami.
**Gra jest teraz potrzebna do fazy pomiarów55.**

## Sesja54 — 2A20, pomiary 21:43–21:44 UTC

[Religia21:43:05](../build/reports/tooltip-read-cost-evidence-12868-134370059326987019-20261020-214305-6146672-1870fa58f9ac4e7582f5bb671d4b70a2.txt),
SHAE85937A04C91701AF7B5A1466BA503111CBFE8BE2539D7961468F1FDAC0FFA88,
oraz [Dyplomacja21:44:35](../build/reports/tooltip-read-cost-evidence-12868-134370059326987019-20261020-214435-5151254-1dd83bb6c57746ea88cdf1af01800e15.txt),
SHACF53433321AD6C50583EEFD6BA25CAFB55930D91EBE421C9D23126A607967F3E,
mają zgodne PRE/POST sesji54, EXE, manifest4/pliki4, loaded2A20/archiwum;
zero pamięci gry, nativecall i wejścia w czytniku raportów.

**Religia:** ROOT1327 zakończony1171ms,39 znaków/jeden odnośnik.
Zgłoszony timeout dziecka nastąpił na przygotowaniu stage6,500ms/status12.
`tt_transport_start` odmówił przed kolejką; wiersz navigation ma serial0,
profile_valid0, brak śladu modelu/PRE/POST i brak rozpoczętego CHILD.
Nie przypisywać mu kosztów ROOT1327 ani twierdzić, że odrzucił nowy
TPdxRef<CReligion>. Nowy model **nie został w tej próbie sprawdzony**.
Kod przed transportem wielokrotnie kontroluje ten sam parent/source;
następny krok to spójny, czysto odczytowy zakres przygotowania, bez mowy,
dispatchu, oczekiwania lub cache przez klatkę. Dokładne czasy części
tego wcześniejszego etapu nie są jeszcze zalogowane.

**Dyplomacja:** raport zachował trzy zakończone ROOT1718/1720/1722:
812/1046/1359ms, UNSUPPORTED. Wszystkie przeszły nową właściwość korzenia.
Pierwsze dwa zachowały szczegółową PROPERTY_ROUTE21/detail15: node10,
Icon VT657F3A8, property19F, rendererD0 VT65824E0, metoda VT10 RVA32B4500.
To dokładny, dwukrotnie potwierdzony odbiorca dla dalszej pełnej Ghidry.
Początkowo RVA renderera przeliczono błędnie jako65724E0; kontrola slotu
zgodnego PE odmówiła MEASURED_SLOT przed utworzeniem raportu statycznego.
Poprawny wynik odjęcia bazy sesji to65824E0. Nie zmieniano aktora gry.
Trzecia próba po synchronizacji ma first LIST_CHANGED i last PRE_MISSING;
szczegółowa przyczyna nie została w niej zachowana. Nie przypisywać jej
renderera wyłącznie na podstawie dwóch poprzednich próbek.

Proofy45/53/69, memo35/47/70, max1 na zakres; poza zakresami28/28/30.
Pierwsze dwie próbki: PRE2/POST1, czysty semantic POST około412/375us,
final51720/76282us. Treść nadal zatrzymana przed pełnym dokumentem.
Timery bez gotowej pary nie wykonały snapshotu; wait_samples0/0/1.
Czasy są zagnieżdżone, nie sumować ich jak niezależnych etapów.

Mapa: ponownie publiczny CountryMapTooltip_political/klauzula22,
21:42:07.189–21:42:18.979,11.8s. Następnie otwarcie Listy, wybór kraju
token6 i zamknięcie Listy mają świeże potwierdzenia. Ten epizod nie dowodzi
modalności ani ładowania; brak nowego dopuszczenia powierzchni.

**Faza pomiarów54 zakończona. Gra nie jest potrzebna do dalszej obecnej
analizy i można ją zamknąć zwykłym sposobem.** Nie potwierdzono zamknięcia
procesu. Nie powtarzamy Religii, Dyplomacji ani ogólnych prób Escape.

## Sesja53 — ED18, pomiary 21:11–21:18 UTC

[Religia21:11:17](../build/reports/tooltip-read-cost-evidence-32352-134370039017618506-20261020-211117-4603027-3933f39b2c134d86a1aca2f3a957741f.txt),
SHA3246111094796F35B6F82D2B97C52FC7829875D58F973FB9A6B42B7448D493A6,
oraz [kategoria Dyplomacji21:12:50](../build/reports/tooltip-read-cost-evidence-32352-134370039017618506-20261020-211250-1441843-276eb5ebc7a549fe9d587d322eae19b8.txt),
SHA30B76DDF23F14BB2216EF9007CACA400C3C7A57CB07C6B6B791EC22A9094DB01,
potwierdzają sesję53, zgodny EXE, manifest4/pliki4, loaded ED18 i archiwum
przed/po. Czytnik logów nie czytał pamięci gry ani nie wysyłał wejścia.

- Rodzic Religii ROOT2208:906ms,39 znaków i jeden odnośnik.
  Dziecko2211:2172ms, transport zakończony, engine UNSUPPORTED;
  użytkownik usłyszał odmowę formatu/źródła. POST po jednorazowej
  synchronizacji (epoka1) zachował MODEL_ROUTE22: type86/tag3/final1,
  descriptor RVA75ED540, getter RVA41AD770, indeks0, reader_step35.
  Kontener przechodzi; jest to luka konkretnej reprezentacji modelu,
  nie dowód zmiany źródła lub timeoutu. Następny krok: pełny przepływ
  tego gettera i deskryptora w Ghidrze oraz instrukcjach zgodnego EXE.
- Kategoria Dyplomacji ROOT3396:1031ms, engine UNSUPPORTED, POST
  reader_reason4/property14895 (`0x3A2F`)/scope widget0/reader_step23,
  node0/VT6315CE8. Czytnik wspólnego modelu przeszedł do sprawdzenia
  właściwości korzenia; nie jest to jeszcze dowód poprawności całego body.
  Późniejszy PRE_MISSING nie zastąpił pierwszej odmowy tej próby.
  Odrębna relacja6617 dała ten sam pierwszy warunek,954ms/UNSUPPORTED.
  [Raport21:18:30](../build/reports/tooltip-read-cost-evidence-32352-134370039017618506-20261020-211830-5296646-c7a728a2acd948e4ad291a6470c85254.txt),
  SHAF43CA0395EB004F8DD0F462896399E6177585CDEC194EE47BDF5CEA64A96E823,
  ma trzy kompletne ślady i zgodne PRE/POST instalacji/sesji. Obie próbki
  doszły do jednej wspólnej właściwości korzenia; nie ponawiamy ich.
- Profil dziecka:60 proofów,335 memo, final149812us, max1 na zakres,
 14 proofów poza zakresem. Kategoria:53/43, final78588us,28 poza zakresem,
  max1. Koszt treści nadal nieodebrany; nie sumować zagnieżdżonych czasów.

Zgłoszone wielokrotne wstrzymanie Entera: osiem `input_enter_unavailable`
21:09:40.418–21:09:45.217, reason_bits5, mode0, age16–109ms.
W tym samym epizodzie powierzchnia odmawia klauzulą22 publicznego
CountryMapTooltip_political (ten sam FNV/27 znaków, VT656D6E8, special root).
To wstrzymania **przed otwarciem Listy**, nie osiem odrzuconych wyborów kraju.
Następnie otwarcie token4/id105, wybór token6/id108 i zamknięcie Listy
token7/id105 mają świeże potwierdzenia. Notice jest emitowany przy
`game_foreground`, więc bit bramki nie dowodzi utraty fokusu gry.
Ostrzeżenie nie rozstrzyga ładowania lub modalności politycznej podpowiedzi.

**Faza pomiarów53 zakończona. Gra nie jest potrzebna do obecnej analizy;
można ją zamknąć zwykłym sposobem.** Nie potwierdzono zamknięcia procesu.
Nie powtarzamy obecnie ogólnych prób Escape Zestawów/Zasad.

### Celowana statyka i przygotowany odczyt po sesji53

[Metadane zgodnego PE/pdata/unwind i Capstone21:26:01](../build/reports/tooltip-session53-static-20261020-212601-c797e586b3.json)
wiążą dokładny descriptor75ED540 z VT62CA300,
`SAnyType<TPdxRef<CReligion>>`. Instrukcje pozostają wyłącznie w istniejącym
TEMP Ghidry, SHA9BB46FDDD11B40B4A859A11BB1EFF8732A457DA1AC9EF5A404627926121641B7.
Wspólne źródło narzędzia: `Read-EU5Tooltip53Static-20261020.py`; przypięty
raport sesji53 weryfikowany przed analizą. Zero procesu/nativecall/input/start.

Osobna Ghidra12.1.4 tego samego EXE C0DB, bez pełnej autoanalizy:

- `tooltip-session53-getter-apply-20261020-9a778b58.txt`,
  SHAC3DFBF3B1A384250F83FD453E151727BB22C9F24DECCA5B377658AE725A2BCC9;
- `tooltip-session53-consumer-registration-20261020-e0a29c39.txt`,
  SHA3A705372F3437B59B2BDB29049138D98FD6D917BCDF697A6FD77B004A9E049AE;
- `tooltip-session53-property-declaration-20261020-b4436e5b.txt`,
  SHADFDD58636172F58E24116968097CE2E6094A8F4AB633D672D9C6B9DC9823E884.

To pełne funkcje wskazane przez pdata/unwind: getter41AD770:6A,
descriptorB46AF0:5B, resolver943F50:B6, rejestracja54DD20:F7,
applyE09DE0:414, konsumentE25690:145 i deklaracjaDBBB50:227E.
Zakres apply zawiera też końcową tabelę skoków; jej bajty nie są
oddzielnymi instrukcjami przepływu. Ghidra wiąże rzeczywiste gałęzie,
a niezależne instrukcje potwierdzają offsety, stałe i wywołania.

**Model Religii:** getter rozpoznaje TPdxRef inline/indirect i wywołuje
resolver. Resolver korzysta z typed DB global83515E0, tablicy+30,
liczby+3C, dolnych24bitów indeksu, stride16/slot+8 i pełnego DWORD
obiektu+8. Porażka zwraca fallback83B44E0; samo true ekstraktora
nie potwierdza poprawnego obiektu. Rejestracja wiąże tę parę konwersji
z bieżącym typem8355E44, nie ze stałą86 z jednej sesji.

Przygotowany wariant `tnr_religion_ref_model_stamp` dopuszcza wyłącznie
tę dokładną parę descriptor/getter/VT/typu/tag3. Odczytuje pełną
referencję i zgodny slot bazy bez wywołania resolvera. NULL DB, niepoprawny
indeks/pełny ID lub brak odczytu odmawiają; fallback nie jest używany.
Stamp obejmuje aktywną reprezentację, DB/tablicę/liczbę i obiekt/fullID.
Nie czyta treści modelu za pełnym ID, nie uruchamia inicjalizatora,
evaluatora, formatowania ani refcount. Ten sam czytnik działa na korzeniu
i w środku dowolnego prefaba z tym potwierdzonym modelem; nie rozpoznaje
kraju, religii lub podpisu odnośnika. Pozostałe tag3 nadal odmawiają.

**Właściwość Dyplomacji:** deklaracja rejestruje3310 i3A2F jako aliasy
wspólnej drogi. Apply E09DE0 przekazuje je do E25690, który może obsłużyć
kontroler398, aktualizuje zastosowany CString368, powiadamia listę378
i ustawia bit2 pola3B8. To nie uprawnia do wywołania settera w czytniku.
Przygotowany pasywny wariant obserwuje rzeczywisty CString368 oraz
tożsamość kontrolera/VT i flagę3B8. Dopuszczenie tylko exact UberWidget
VT6315CE8/applyE09DE0 i scope widget. Inne klasy/tekstury/modyfikatory
nie pożyczają tych offsetów. Wartość nie jest publikowana ani logowana.
Zmiana przy niezmienionym body nadal unieważnia dokument.

Oba warianty pozostają w istniejących zakresach `read_once_boundary`,
dwóch próbkach semantic i final2. Nie zmieniają źródła, czasu, bind/Show,
obserwatora, aktora lub NativePick. Core2A20: Werror,18 zestawów C11366
i parsery504 =11870 PASS, czytnik215/215; audyt445 źródeł/38 checkpointów.
[Artefakt](../build/reports/lobby-stabilization-artifact-2A20AECAE2D3-20261020.json)
oraz [audyt](../build/reports/tooltip-model-state-audit-2A20AECAE2D3-20261020.json).
Instalacja23:36 lokalnie po osobnej zgodzie i pełnych guards/kopii:
szczegóły w STATUS. Osobny start54 po jednorazowej zgodzie21:38:50 UTC
potwierdził loaded2A20; nie wykonano wejścia. Gra jest potrzebna do tej
nowej fazy, dziecko Religii → Dyplomacja. Brak potwierdzenia treści w NVDA.
Odbiorcy K-TOOLTIP/K-MODEL/K-READ:
PRE/POST, ukryty odczyt dokumentu i bieżąca walidacja tego dokumentu.

## Czytnik i koszt

Jedna pełna walidacja źródła na spójny zakres pozostaje warunkiem.
ARM obejmuje teraz w jednym `read_once_boundary` sprawdzenia przed,
uzbrojenie własnego obserwatora i sprawdzenia po. Osobny zakres obejmuje
kwalifikację synchronizacji; Remove/drain/Add następuje już poza nim.
Odczyt ukrytej treści wraz z kontrolami źródła korzysta ze wspólnego
zakresu; końcowa kontrola dokumentu po settle otrzymuje nowy zakres.
Zagnieżdżony czytnik pożycza wyłącznie zgodny zakres tego samego żądania.
Nie przenosimy wyniku przez bind, Show, Hide, rejestrację, oczekiwanie
ani publikację. Granice final2 i bieżące kontrole środowiska pozostają.

Źródła: `tooltip_natural_provider.inc`, `tooltip_natural_frame.inc`,
`tooltip_natural_read.inc`. Miejsca ARM8, SYNC9, HIDDEN6 i RUNTIME7 są
oddzielne w istniejącym śladzie. Czas zagnieżdżonego odczytu nie jest
niezależnym kosztem do dodania do czasu zewnętrznego zakresu.

E18C Religia miała81 pełnych proofów:16 w ACTOR/UNSPECIFIED,19 przypisanych
do ACTOR/NORMAL,14 w ACTOR/RUNTIME,7 PRE/FRAME,6 POST/FRAME i19 poza zakresem.
Przypisanie do miejsca zagnieżdżonego nie oznacza drugiego proofu w zakresie.
Snapshot miał8 zakresów i0 własnych proofów, gdy proof wykonano w NORMAL.
To historyczny profil, nie wynik kosztu AD9C. Nowy profil ma potwierdzić
spadek zakresów i przypisać pozostałe wejścia poza zakresem, szczególnie
przy granicach natywnego przygotowania. Nie deklarujemy usunięcia wszystkich
powtórzeń ani dotrzymania terminu przed rzeczywistym odczytem treści.

Niegotowy POST oraz timer bez postępu nadal nie odbudowują dokumentu
i źródła. Końcowa niespójność po udanej próbce snapshotu nie staje się
`IDENTITY`: usuwa proof i gotowość, unieważnia poprzednie pary i wymaga
dwóch nowych par. Nie odnawia terminu, bind ani Show. Równoległy właściciel
otrzymuje atomowy sygnał unieważnienia, konsumowany przed użyciem gotowości.
Przepełnienie sekwencji pozostaje LIMIT. Odmowa przygotowania źródła nadal
nie dopuszcza dalszej akcji.

Czytnik odróżnia nieczytelny lub zmieniony odczyt klasy/modelu od
potwierdzonej nieobsługiwanej metody/tagu. Nieznany format nie jest
automatycznie dopuszczany. Wspólny kontener na korzeniu i wewnątrz treści,
audyt78 klas oraz diagnostyka renderer21/model20 pochodzą z
[kontraktu wspólnych klas](tooltipy-wspolne-klasy-20261020.md).
Nieudane dziecko zachowuje rodzica i pozycje.

## Jeden Escape z Zasad

Nowy `map_rules_return_admission.h` rozróżnia REFUSED, POSTED i BUSY;
READY jest wewnętrznym, chwilowym wynikiem czystego przygotowania przed post.
Kontroler zachowuje zamiar przez **300 ms od pierwotnego klawisza**,
zarówno przy BUSY odczytu zewnętrznego, jak i podczas final2 przygotowania.
Nie odkłada samej akcji ani odrzuconego requestu.

Zamiar wiąże serial właściciela, generację, fokus, pauzę, obszar, zakładkę,
pozycje i pierwotny tick. Nowe wejście, zmiana właściciela/modelu lub
przekroczenie terminu go unieważnia. Po przygotowaniu sprawdzany jest
ponownie, bezpośrednio przed nadaniem serialu i wysłaniem jednej akcji.
Transport otrzymuje pierwotny tick. Odmowa post/aktora nie jest ponawiana.
Escape przy aktywnym potwierdzeniu lub wyborze wariantu tylko je anuluje.

Pełny odczyt przygotowania ma dwie końcowe kontrole RDS. Wyłącznie
rozpoznana zmiana frame/update oznacza BUSY; zmiana źródła/modelu pozostaje
odmową. Diagnostyka zeruje wynik poprzedniej próby i zapisuje osobne etapy
1–5 odczytu,6 post,7 final2,8 końcowej kontroli zamiaru.
Istniejący aktor HWND, NativePick, modalność i świeży ACK pozostają.
Po powrocie Zestawów kontroler nie używa dokumentu sprzed otwarcia dziecka.

Pliki: `map_rules_activation.inc`, `map_rules_controller.inc`,
`map_rules_edit_controller.inc`. Konsumenci K-RDS/K-ACTION: przygotowanie
powrotu MGR; otwieranie, edycja i aktor nadal mają odrębne kontrakty.

## Zestawy: uzupełniona statyka, aktywacja nadal niedopuszczona

Geometria zmierzona wcześniej wyjaśnia trafienie w przycisk lobby.
Nie wykazano błędnego ABI lub transformacji i nie zmieniono NativePick.
Nowe metadane PE/Capstone oraz celowana Ghidra w istniejącym TEMP:

- [Konteksty przed/po stosie](../build/reports/close-route-metadata-20261020-190155-7114b64dc1.json):
  `35159C0` dopuszcza kontekst po stosie tylko przy jego obecności i braku
  flagi1 w którymkolwiek wpisie stosu. Bit2 zatrzymujący odwiedzanie stosu
  jest osobnym warunkiem. `3515B00` sprawdza trzy sloty rozwiązanego action.
- Identyfikatory przed/po stosie mają oddzielne guardy inicjalizacji.
  Nie wolno wywoływać internu ani wnioskować o inicjalizacji z samego ID.
- [Pełne instrukcje selektora i matcherów](../build/reports/close-route-metadata-20261020-191022-65b950fafd.json):
  `322D530` porównuje ścieżki przodków oraz kolejność dzieci wspólnego
  przodka; `322DD70` wybiera kandydatów bez bitu8, po odmowie callbacku
  pomija już próbowanego, a po przyjęciu kończy propagację.
  `350D870` sprawdza także normalizację klawisza, maskę modyfikatorów
  0xFC3, stan i repeat. Sam key27/mod0 nie dowodzi dopasowania.
- Ghidra dla `350D870` i `322D870` początkowo rozwinęła większe ciała niż
  pojedyncze rekordy pdata. Instrukcje sprawdzono następnie dla pełnych
  połączonych zakresów unwind:91 iFB, zamiast przypisywać pełny dowód
  fragmentom1D iF.
- [Odwołanie do zewnętrznej pompy](../build/reports/close-route-metadata-20261020-192426-c0da0cae28.json):
  `3509290` ma odwołanie wskaźnikowe w65A2560 i skok do35096A0.
  Jego dekompilacja obejmuje większy przepływ niż pdata96; nie przyjęto
  jej za kompletny sprawdzony kontrakt wywołania.

Własne narzędzie `Read-EU5CloseRouteMetadata-20261020.py` zapisuje do
projektu tylko metadane; instrukcje i dekompilacje pozostają w TEMP.
Nie odczytywano procesu, nie wykonywano klawisza ani funkcji gry.

Podczas oczekiwania na próbę Religii wykonano wyłącznie statyczny odczyt RTTI
z potwierdzonego EXE. [Raport19:47:32 UTC](../build/reports/input-pump-rtti-20261020-194732-c7e1c64042.json)
wiąże65A2560 z VT65A2558 `CSdlEvents`, pochodną `CPdxEvents`, slot+8
prowadzącym do3509290. To obiekt pompy zdarzeń, nie jej drugi argument,
który otrzymuje zdarzenie przez własne virtual+10. Nie utożsamiać obu obiektów
ani obu tablic metod. Własne narzędzie `Read-EU5InputPumpRtti-20261020.py`
zapisuje tylko metadane, bez instrukcji lub odczytu procesu.

**Nadal brakuje:** konkretnej instancji odbiorcy pompy i jej virtual+10,
konsumentów map +40/+68 oraz połączenia pełnej kolejności obsługi
z bieżącym Close Zestawów. Następnie ustalić wywołującego `CSdlEvents`+8
i pochodzenie przekazanego odbiorcy,
następnie odczytać właściwe instancje/konteksty przy otwartych Zestawach.
Nie powtarzać pomiaru listy tooltipów context+1D8 jako rzekomej listy wejścia.
Nie dodano zastępczego Hide, click na podrzędnym root ani syntetycznego Escape.

## Wynik wspólnej sesji52 / AD9C

Każdy wskazany raport logów potwierdził tę samą sesję7088/creation
134369989602564875, EXE1.0/C0DB, loadedCore AD9C, manifest4 i pliki4
przed i po. Są to odrębne dowody od zgłoszonych odsłuchów NVDA.

| Próba użytkownika | Wynik i rozstrzygający etap |
| --- | --- |
| Grafika | Treść czytana; udanej regresji nie powtarzać. |
| Dziecko Religii | NVDA: format/źródło. CHILD2702 zakończone2266ms, nie timeout. Klasa kontenera przechodzi; POST MODEL20/step35: indeks0, typ86, tag3, final1, VT656D6E8. Jedna synchronizacja, bez drugiego bind/Show. |
| Kategoria relacji1 | NVDA: format/źródło. ROOT4479:984ms, MODEL na korzeniu VT6315CE8. |
| Relacja1 w kategorii1 | NVDA: format/źródło. ROOT5423:1000ms, ten sam etap MODEL; do property19F te próby jeszcze nie doszły. |
| Otwarcie Zasad | Pierwszy Enter odmówił przed post: request stage2/view stage4, czyli okno. Drugi osobny Enter został potwierdzony. Brak szczegółowego dowodu BUSY pierwszej odmowy. |
| Otwarcie Zestawów | Jeden request1/token26/id118, actor7 i świeży ACK event5/state1 po172ms. Użytkownik potwierdził otwarte okno. |
| Escape Zestawów | Pierwsza próba request2/token27: NativePick trafia inny button w gałęzi lobby, result3/occluded, bez dispatch. Nie wykazano błędu transformacji. |
| Escape Zasad po powrocie awaryjnym | Zamiar4/request2 przeszedł admission, post po16ms, actor token29/id117 po47ms. Odmowa obu Mode, result9, global block1; nie jest to ponowne zatrzymanie przez BUSY kontrolera. |

Raporty: [Religia19:50:26](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-195026-7324173-5b52aea756ab47e0bc37f87da816d5b4.txt),
[kategoria19:53:03](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-195303-2392982-4d1b0553f8ae4a178c232aa7dca2d04c.txt),
[relacja19:54:51](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-195451-6642052-52b4122c2d2e41e8b5d086614f7dcf23.txt),
[otwarcia20:01:31](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-200131-2384246-e1eeba7a24e54403bb40691e90ae02ba.txt),
[Escape Zestawów20:09:25](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-200925-5894414-848b00bd95c448d1a5e6a32ebd12775a.txt),
[Escape Zasad20:16:04](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-201604-1356600-1c7df7686fde47c9b6cf4dc6e4aaf1e7.txt).
Ostatni raport zachował także osobny request3/token28 zamknięcia Zestawów
przed RulesClose; nie utożsamiać go z dispatch ani sukcesem wyjścia awaryjnego.
Powrót awaryjny do nawigacji Zasad zgłosił użytkownik.

### Koszt i brakujący model tooltipu

Religia:60 pełnych proofów/335 memo, max1 na zakres, final152533us,
wait_samples1/skipped2. Z tego14 pełnych proofów poza zakresem;
ACTOR/UNSPECIFIED16, NORMAL12, RUNTIME14, SYNC1, PRE2, POST1.
Wyniku nie uznawać za odbiór kosztu: treść zatrzymała się na modelu.
Dyplomacja:52/53 proofy i40/43 memo, final74793/80392us. Czasy zakresów
i semantic są zagnieżdżone; nie dodawać ich jako niezależnych składników.
Pozostałe wejścia poza zakresem wymagają przypisania do konkretnych callsite.

MODEL_DETAIL Dyplomacji został zastąpiony w last przez późniejsze PRE_MISSING;
first zawierał tylko ogólny reader reason. Przygotowana poprawka diagnostyki
wzbogaca first o szczegół tego samego scope/epoch/frame/node, aby zachować
typ/tag także po późnym callbacku. Nie jest jeszcze zainstalowana.

[Wąski odczyt dwóch zachowanych ROOT cache19:57:48](../build/reports/tooltip-model-gap-20261020-195748-5e85c5f9fa.json),
SHA32582B1283568BED9E27B4F4E32D42B7DE2C4A9DD838F3328A828763B48571DC,
potwierdził wspólny wpis indeks4/type393/tag2/final1,
descriptor75EE000, getterEB33C0. Dwie próbki/final2,360 RPM/1644B/453ms,
bez tekstu lub model payload. To bieżące ukryte cache po odmowie,
nie historyczny snapshot aktora. Religia używa prywatnego cache;
tej sondy ROOT nie wolno używać jako proofu jej własności.

PE RTTI wskazało SAnyType&lt;CPdxPtr&lt;NGuiTooltips::STitleDescTooltip&gt;&gt;.
Celowana Ghidra12.1.4: pełny getterEB33C0:6D w istniejącym TEMP
`tooltip-model393-getter-20261020-6e2450bc64ee4d44b74e91f65fb2b79e.txt`
oraz descriptorEDB980:5B w
`tooltip-model393-descriptor-20261020-f0fa903e65c24d93ab2a197793a25479.txt`.
Getter rozpoznaje descriptor i inline/indirect reprezentację wskaźnika;
nie wywoływano go w grze. Następnie zweryfikowano kompletne instrukcje
getteru, deskryptora i rejestracji1259E0:F7:
[metadane PE/Capstone20:45:26](../build/reports/tooltip-model393-instructions-20261020-204526-e850d1c704.json).
[Zweryfikowane odwołania RIP](../build/reports/tooltip-model393-xrefs-20261020-204413-87f13ee86a.json)
wiążą oba wskaźniki extractora z tą rejestracją; Ghidra w TEMP
`tooltip-model393-registration-20261020-ea83981f72f1489e8040fb34f9f966e4.txt`
i pełne instrukcje wiążą dynamiczny typ z global8417404.

Dodano pasywny wariant stampu tego **jednego wspólnego modelu**, używany
także na wewnętrznych węzłach: tag2, bieżący zarejestrowany typ,
descriptor75EE000/VT6325760 i getterEB33C0. Czyta aktywną reprezentację
CPdxPtr inline lub indirect i samą tożsamość wskaźnika, bez pointee,
stringów, konwersji, refcount lub funkcji gry. Nie rozszerza tag3 ani
pozostałych rodzin na podstawie RTTI. Nie zastępuje dalszego proofu
właściwości, frontiera, źródła i final2. To przygotowany kod, bez NVDA.

Nowa klauzula22 trace v2 przy **odmowie** nieznanego modelu zachowuje
dwukrotnie zgodne metadane descriptor/getter wewnątrz EXE. `vt` oznacza
wówczas deskryptor, `result` RVA gettera, `detail=tag|final<<8`, category
typ, property indeks; reader_step zachowuje etap odmowy. Nie czyta
payloadu i nie dopuszcza tego modelu. First jest wzbogacane wyłącznie dla
tej samej scope/epoch/frame/node, więc późny PRE_MISSING nie usuwa luki
potrzebnej do ustalenia wariantu Religii. Niepełny odczyt pozostawia MODEL20.
Parser przyjmuje klauzulę22 i nadal odmawia23; reszta schematu v2 bez zmian.

Celowane sprawdzenia po ostatniej zmianie: trace126, pełny engine636,
parser39 = **801 PASS**. Przebieg Core opisuje STATUS; powyższych wcześniejszych
760 i217 sprawdzeń nie dodawać ponownie do aktualnego zestawu. Fixtures
obejmują korzeń/wewnętrzny węzeł, obie reprezentacje, zmiany descriptor/
getter/typu/wskaźnika, brak odczytu payloadu oraz zachowanie odmowy tag3.
Logi w `build/tooltip-model-route-82285dce3ebf41e6a12c9dcf6c6d20fc/`.

### Zestawy: brakujący zwycięzca wejścia

[MRI52 20:04:45](../build/reports/rules-preset-context-gates52-7088-134369989602564875-AD9C-20261020-20261020-200445-5769649-d3ab6c07015e4c7aa1190fd9e78ce900.txt),
SHA6B72F04CE33CC7896B8EE3EE19CD59EAC63A68285BB509577508F97B878C0B6A,
potwierdził aktywne źródło MRW oraz osobno konteksty wejścia: before i after
zainicjalizowane; na stosie jeden kontekst193 akcji bez close_window,
before jedna akcja bez Close, after18 akcji z jednym Close/Escape,
after_blocked0. Dwie próbki/final2,235ms,18501 RPM/163140B.
To nie dowodzi końcowego odbiorcy ani braku innego pasującego Escape.
Pole repeat_word zawierało także padding; semantyczny repeat to wyłącznie
bajt keyboard+12. Historycznego raportu nie zmieniać ani nie interpretować
całego DWORD jako repeat. Nie dodano klawiaturowego obejścia NativePick.

### Rzeczywisty Mode i DialogConfig

RulesClose/token29: odczyt po odmowie Mode dał block1, jeden typed
CUIActionMessagePopup, completed0, ten sam context i inny manager niż
manager przycisku Zasad. To uruchomiło celowany pomiar właściciela,
bez kolejnego Escape lub sztucznego odtwarzania blokady.
Pierwsza sonda odmówiła na błędnym pinie managera (model logu nie jest
ActionManager); druga, po pobraniu managera z button+A00, zatrzymała się
na dawnym założeniu bezpośredniego wskaźnika DialogConfig. Nie ma z nich
dodatniego proofu pełnej ścieżki/canvas.

[Supply-gap20:22:07](../build/reports/rules-confirmation-supply-gap-20261020-202207-7067a9ed8f.json)
oraz [dokładny offset20:23:39](../build/reports/rules-confirmation-supply-gap-v2-20261020-202339-61fc45fc34.json)
potwierdziły w dwóch próbkach/final2: publiczne basic_confirmation_popup,
block1/completed0, Window flags4000, jeden rekord DialogConfig372/tag1/final1.
Rekord wskazuje **model+70**, czyli pole zawierające kanoniczny adres modelu;
nie wskazuje bezpośrednio jego primary ani secondary vtable. Zgadza się
z wcześniejszą Ghidrą DAA250 dostarczającą adres pola self.
Ujemne record_vtable_rva w raporciev2 nie jest VT: jest skutkiem dawnego
założenia, że wskazany slot jest obiektem. Nie używać tego pola jako RVA.
Jedna próbav2 FRAME_BUSY odmówiła przed odczytem; dokończono tylko czysty
odczyt, bez ponowienia akcji gry.

Poprawiono oba diagnostyczne samplery CFP/CPO: ścisła normalizacja
przez dokładne pole+70 i sprawdzone self, bez arbitralnego unwrap.
To nie dodaje aktywacji Anuluj ani proofu najwyższej warstwy.
Pełny poprawiony sampler i binder Anuluj nadal wymagają osobnego pomiaru.

### Mapa i pierwszy Enter

W tej sesji log zachował klauzulę22: znana nazwa27 znaków o FNV
E0048806336D2EEC, VT656D6E8, popup pod special root, nie błąd czytania nazwy.
[Statyczne dopasowanie zasobu20:12:48](../build/reports/measured-popup-resource-20261020-201248-d6844444cc.json)
wskazało **CountryMapTooltip_political**, cooltip.gui4199,
using CountryTooltip. Nie jest to wcześniej dopuszczony wariant terrain.
Brak kontraktu pełnej powierzchni politycznej podpowiedzi nadal odmawia
kontrolkom; sam zasób nie dowodzi modalności lub ładowania.

Zgłoszony pierwszy Enter Listy zatrzymała bramka input_enter_unavailable
19:48:45.855, reason_bits5 (not_ready oraz gate window), age78ms.
Nie oznacza to utraty rzeczywistego fokusu gry: notice wymaga osobno
game_foreground. Następny wybór kraju token8/id108 został potwierdzony.
Zmniejszanie lub ukrycie ostrzeżenia nie naprawia tej klasyfikacji źródła.

**Faza prób52 zakończona. Gra nie jest już potrzebna do obecnej pracy;
można zamknąć ją zwykłym sposobem.** Nie potwierdzono zamknięcia procesu.
Następny krok: domknąć wspólny wariant modelu oraz poprawiony kontrakt
DialogConfig przed kolejną wspólną instalacją. Brak nowej funkcji NVDA
wynikającej z samych powyższych zmian diagnostycznych i dokumentacji.

## Sprawdzenia i następna faza

ED18: Core `ED18F6A464093AA57C3E8C23AFD797A0582F128922F861877744F35879C568DD`,
image9826304, Werror;18 zestawów C11281 i parsery504: **11785 PASS**,
z zachowaniem zweryfikowanych wyników niezmienionych jednostek.
[Artefakt](../build/reports/lobby-stabilization-artifact-ED18F6A46409-20261020.json),
SHA2C469933DDE9A1DA0A1B39AF26EA18D5C6B22E2EA2F124D6C166D8B9356274E6;
[audyt445 źródeł/38 checkpointów](../build/reports/tooltip-models-audit-ED18F6A46409-20261020.json).
Instalacja23:02 lokalnie: closed/EXE1.0/C0DB/manifest4/pliki4 i kopia AD9C
w STATUS. Instalator nie uruchomił gry. Osobny jednorazowy start53
21:04:59 UTC potwierdził loaded ED18 i zgodne pliki; zużyty, bez ponowienia.
To nie dowód nowego odczytu treści lub naprawy powrotów. Powyższa sesja53
zachowała dokładny model Religii oraz wspólną odmowę właściwości obu
próbek Dyplomacji; jest zakończona. Gra nie jest potrzebna do analizy
tych danych w Ghidrze. Zamknięta faza52 pozostaje odrębna.

Sesja52/AD9C: użytkownik potwierdził odczyt tooltipu Grafiki.
[Raport19:44:55 UTC](../build/reports/tooltip-read-cost-evidence-7088-134369989602564875-20261020-194455-1216965-ff9a9191cda74b56809558916b54c385.txt),
SHA `6274809EC89A291CD5047A6A9CC924B98E2A7D5555F956A1673155632C2B0FD9`,
ma kompletne PRE/POST sesji, EXE, manifestu, czterech plików i loadedCore.
Zakończone ROOT106/111:672/625ms,32 węzły,2 segmenty,100 znaków,2 fragmenty,
0 odnośników. Zapis mowy jest odrębny od oceny NVDA. To źródło Ustawień,
więc zerowych agregatów proofów MAP nie należy interpretować jako kosztu
walidacji lobby. Nie ponawiać udanej regresji bez nowej przyczyny.

Core AD9C, Werror,18 zestawów C **11234 PASS**, parsery **503 PASS**:
łącznie **11737 PASS**. Niezmienione wyniki zachowano po sprawdzeniu
hashów wejść, programu i logu. Ostatnie zmienione jednostki: frame675,
provider408, reader90, Rules activation198; kontroler pełny1435.
Testy obejmują oba BUSY, pierwotny termin, anulowanie, pojedynczy post,
brak dziedziczenia diagnostyki, final2 i ponowne uzyskanie dwóch par.
To fixtures, nie wykonania gry lub odsłuch NVDA.

[Artefakt](../build/reports/lobby-stabilization-artifact-AD9C3D7C076E-20261020.json),
SHA `EA2E86EDCCB11F99F1EC0EB052D181F6DF684A9C1DCDC269FD8331F00840B08B`;
[audyt](../build/reports/tooltip-rules-admission-audit-AD9C3D7C076E-20261020.json):
441 hashów i38 checkpointów PASS. Core:
`AD9C3D7C076E6AB6662ACED87D7525E5FABFCDE53CB4E95542B3F4F4D287551B`.

Sesja52 wykonała powyższe próby. Nie ponawiać ich na AD9C bez konkretnej
nowej luki diagnostycznej. Po odmowie zachować raport i zatrzymać próbę.
Dla mapy tylko rzeczywiste ponowne wystąpienie klauzuli22; brak ostrzeżenia
w E18C nie potwierdza wszystkich wariantów. Historyczny Mode badać tylko
przy rzeczywistej odmowie. Limity czasu nie zostały zwiększone.

Klawisze tooltipów: Alt+T, Tab do odnośników, Enter dziecka, Escape po
jednej warstwie. Zasady: pojedynczy Escape; sukces dopiero po świeżym
powrocie do przycisku Zasad w lobby. Pełna edycja zestawów i kampania
pozostają poza etapem. Status instalacji i potrzeba uruchomionej gry:
[STATUS](../STATUS.md).
