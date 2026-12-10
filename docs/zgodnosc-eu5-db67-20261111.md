# Zgodność EU5 Access z EXE DB67 — 11 listopada 2026

## Zakres i bieżący stan

Trwa dostosowanie DLL do Steam build **26377361**, EXE SHA-256
`DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`,
272090232 B, SizeOfImage `0x10562000`. Punktem odniesienia jest C0DB /
24187685 i Core 0217 z czytnikiem542F oraz kanałem diagnostycznym MCP.

11 listopada zainstalowano **ograniczony Core362D98CD7381** dla DB67,
zastępując Core0217. Zakres: publiczne menu ID1–9, aktywacja Twórców/Wstecz,
fizyczny Enter/Escape i kanał MCP. Pełny dokument oraz pozostałe akcje/okna
pozostają poza tym etapem. Budowa: 68178 PASS / 9 fixtures / -Werror;
MCP: 28 testów PASS. Nie ma jeszcze startu Core362D, natywnego ACK lub NVDA.
[Instalacja i bieżąca granica](#instalacja-core362d-i-pointowy-preflight).
Poniższe wcześniejsze sondy i kandydaci07DA/756B zachowują swoje datowane
wyniki; ich ówczesne odmowy nie opisują nowej instalacji.

## Dowody i zależności

- [Inwentaryzacja własnych źródeł](../build/reports/compat-inventory-20261111.json):
  konserwatywne domknięcie192 plików Core, bez interpretowania gałęzi kompilacji.
  Zidentyfikowano70 różnych RVA w99 jawnych konstrukcjach adresów funkcji oraz
  dalsze callbacki pośrednie.518 różnych liczb wielkości RVA to kandydaci
  tekstowi, nie518 potwierdzonych wywołań. Worker ma odbiorców mapy i tooltipów
  przed normalną obsługą menu; rozpoznanie menu nie dopuszcza całego workera.
- [Porównanie deklaracji GUI](../build/reports/compat-gui-20261111.md): wyniki
  profili menu/Twórców nie zmieniły się względem24 października;11 sprawdzonych
  rozwiniętych ścieżek rodziców również pasuje. Zachowano informację o
  niejednoznacznym przypisaniu Wstecz. Zgodność deklaracji nie dowodzi runtime.
- [Metadane PE i RTTI](../build/reports/compat-pe-20261111.json) oraz
  [świadkowie instrukcji](../build/reports/compat-layout-20261111.json): dokładny
  hash przed/po, COL/primary vtable, zakresy.pdata i jawne luki.
- [Profil badawczy](../native/compat_db67_profile.h) ma osobno
  `PRODUCTION_ADMISSION=0` i `RUNTIME_CONFIRMED=0`.
  [Kontrola profilu](../build/reports/compat-profile-guard-20261111.json):82 PASS po wydzieleniu profilu C0DB,
  zgodność metadanych i zachowanie bramki produkcyjnej; nie próba w grze.

## Ustalenia statyczne do pomiaru

| Rola | C0DB | DB67 | Dowód / ograniczenie |
| --- | --- | --- | --- |
| Tabela kontekstów | `75DE0A8` | `FB86328` | manager`FB86310`+18,16slotów po16B, zajętość+8; Ghidra i instrukcje |
| Korzeń w kontekście | `+D8` | `+D8` | konstruktor i tworzenie warstw |
| Widget: kontekst / rodzic | `+E0 / +F0` | bez zmiany | instrukcje i Ghidra; wzajemne linki wymagają runtime |
| Widget: dzieci / count | `+F8 / +104` | bez zmiany | capacity+100; próba musi odrzucać zmiany i duplikaty |
| Widget: nazwa / flags | `+198 / +D8` | bez zmiany | flags nie stanowią samodzielnego dowodu widoczności |
| Textbox: publiczny tekst | `+3C8` | `+3C0` | getter`53E9580`, setter`53D0660`; odczyt9 podpisów potwierdzony w sesji65 |
| Button: zachowane dziecko podpisu | `+908` | `+900` | użytkownik pola `A0B8D90`;9 powiązań menu potwierdzonych strukturalnie w sesji65 |
| Button: manager akcji | `+A00` | `+9F8` | press`73DE750`; pozostały kontrakt akcji jeszcze niezatwierdzony |

Nie istnieje jedno przesunięcie dla wszystkich pól. Zmieniły się także
niektóre sloty vtable. Nie stosować globalnego odejmowania8 lub translacji RVA.

## Ghidra

Własny helper `Eu5CompatDecompiler.java` importuje bieżący EXE do programu
przejściowego, bez pełnej autoanalizy i bez zapisu programu. Ciała i instrukcje
pozostają w istniejącym TEMP`eu5-ghidra-static`; repo zawiera tylko narzędzia,
metadane i wnioski. Zapis poza projektem zatwierdzono osobno terminalowo.

Pierwszy przebieg12 funkcji dał dekompilację, lecz sekcja instrukcji obejmowała
tylko początkową instrukcję zastanej funkcji loadera. Poprawiono ograniczone
czyszczenie jednostek kodu i ustawienie zakresu funkcji. Drugi przebieg23 funkcji
zakończył się `decompile=true` dla wszystkich celów, z instrukcjami w zadanych
zakresach. Wyłączono również wyszukiwanie bibliotek/ordinali podczas importu.
Decompiler może analizować przepływ przez tail-call poza zakresem.pdata;
wnioski należy porównywać z instrukcjami, nie uznawać etykiety za kontrakt.

Potwierdzono niezależnie łańcuch`5ABD640→5ABD660→5B00F20→5B01100`
rejestru kontekstów, konstruktorWidget`90B91C0`, zmianę widoczności`90C63E0`
i modelTwórców`A988070/A9880C0`. Show/Hide nie są samodzielną drogą aktywacji.
Wspólne zdarzenieButton`A0B7AD0`, press/release`73DE750/73DE9A0` i listy
`A0B2FB0` są badane statycznie; nie wykonano ich w procesie gry.

## Profil C0DB i narzędzia offline

Wydzielono stare stałe w `compat_c0db_profile.h`, bez dodania DB67 do bramki
Core. Manifest kontroluje17 mechanicznych zamian i odwraca je do całych
plików źródłowych0217. Kontrola profilu82 PASS; pełny builder daje4500 PASS
(bridge258, nawigacja1468, aktywacja2014, korzenie32, konto83,
tooltip-settings645) i CoreDCB92AA9489D z -Werror. To artefakt C0DB,
nie instalacja ani kompatybilność nowej gry.
[Receipt pełnej budowy](../build/reports/diagnostic-bridge-artifact-DCB92AA9489D-20261111.json).

Oficjalne CLI offline rozpoznaje teraz dokładnie C0DB/24187685 i
DB67/26377361; nieznany hash nadal odmawia. Wyniki menu/Twórców zachowane,
próbka historyczna oznaczona osobno, `runtime_admission=false`.
[Test trzech przypadków i raport](../build/reports/compat-gui-cli-20261111.md).

## Pierwszy pomiar runtime: sesja65

Gra została uruchomiona11 listopada02:38 UTC za nową, jednorazową zgodą.
Sonda miała tylko QUERY/VM_READ/SYNCHRONIZE; bez zapisu pamięci,
wywołań funkcji gry, wejścia, NVDA i instalacji. Nie wymagała fokusu EU5.
[Start i pochodzenie](../build/reports/compat-read-start-20261111-65.json).

[Pomiar menu](../build/reports/compat-probe-runtime-20261111-menu-024416-4593070.json):
2 korzenie,10 przycisków,9 publicznych powiązań Button+900→Textbox
z wzajemnym rodzicem/dziećmi i kontekstem. Nagłówki16B pod Textbox+3C0
pasują do wariantów inline/heap. ID0 nie odczytuje pola zapisu; żaden
payload tekstu nie był dereferencjonowany. Obie części Twórców i Wstecz
istnieją także w tym stanie; sam ten fakt ani pusty podpis Wstecz nie
stanowią dowodu otwarcia/zamknięcia. `phase_state_proven=false`.
1918 odczytów,23876 B,172ms — zakres i czas tej sondy, nie benchmark DLL.

Sonda28391A02024B:96 PASS z -Werror, dwa snapshoty i końcowe świadki
niezmienności, jawne limity oraz wyzerowanie po odmowie.
[Receipt](../build/reports/compat-probe-build-20261111.json).
Zainstalowane cztery pliki pozostały takie same; stary Core nie został
zaobserwowany jako załadowany w sesji65. Nie utożsamiamy tej obserwacji
z osobnym pomiarem wykonania jego bramki hash.

## Odczyt menu po zamknięciu testera

Pierwszy [pomiar czytnika 542F](../build/reports/compat-legacy-read-runtime-20261111-menu-033231-1754472.json)
zwrócił `CONTEXT_BLOCKED` mimo rozpoznania 9 pozycji. Główny kontekst miał
niepustą listę `+2FC`; jej zawartości nie potraktowano jako wyjątku od modalności.
Ekran CUA pokazał Tester sprzętu. Zamknięto go zwykłym przyciskiem OK,
bez nowej DLL i bez osłabiania warunków czytnika. Odrębna
[sonda dialogu](../build/reports/compat-dialog-probe-runtime-20261111-040009-9773703.json)
zachowała odmowę `list_unrecognized_widget_type`; nie jest dowodem typu tego okna.

[Ponowny odczyt menu](../build/reports/compat-legacy-read-runtime-20261111-menu-040442-2631447.json)
dał `read_confirmed`, `CONTEXT_MENU`, 2 korzenie i9/9 podpisów zgodnych
zarówno z historycznym czytnikiem, jak i dekoderem PdxString. Treści nie
zapisano w raporcie: zawiera identyfikatory, zgodność i długości UTF-16.
Odczyt obejmował publiczne ID1–9, bez payloadu Kontynuuj, konta i edytorów;
`game_calls=0`, `private_payload_reads=0`, `id0_payload_reads=0`.
Zachowano niezmienione `read_menu()`, maskę i parę stanów542F:
Settings `204018` / Osiągnięcia `224018` po masce `FFFFF` dają `4018 / 24018`.
Nie dodano globalnej maski 22 bitów ani nowego wyjątku stanu.

Sonda wykonała 5747 odczytów, 65815 B; 48 prób wykraczających poza jej jawny
zakres zostało odrzuconych przed RPM. Ten licznik nie oznacza odczytania
prywatnych danych; raport nie przypisuje osobnej kategorii każdej próbie.
Historyczny czytnik pobiera również
64 B pola wokół 16-bajtowego nagłówka; ten zakres różni się od pierwszej sondy
samych nagłówków. Wynik nie jest pomiarem kosztu docelowej DLL.
[Budowa i fixture 126 PASS z -Werror](../build/reports/compat-legacy-read-build-20261111.json)
zachowują rzeczywiste hashe źródeł. Jedyna późniejsza normalizacja wspólnego
pliku usuwa dokładny wrapper `#ifndef DB_CORE_BUILD` wokół stałego tagu
transportu; nie zmienia czytnika ani bramek. Pierwszy wynik 126 i źródła
pozostały w `build/diagnostics/legacy-read-probe-126-20261111`.

## Metadane akcji po usunięciu zasłonięcia

[Pomiar modeli po zamknięciu testera](../build/reports/compat-action-probe-runtime-20261111-menu-041005-5049920.json)
potwierdził w obu kontekstach zerowe pięć liczników modalności, fokus i capture.
Dla TwórcówID8 oraz zewnętrznego WsteczID16 obserwowano pojedynczy model
`CCEE658`, zgodnego ownera, primary 0, brak modelu confirm oraz jeden deskryptor
tag0/primary 0/kind0/required_mask0, D0=`FF`. Surowy stan`+8F0` wynosił
odpowiednio 33 i 1. Są to dane stanu, nie samodzielny warunek aktywacji;
Wstecz i jego model pozostają w pamięci zamkniętych Twórców.

[Pomiar preflightu](../build/reports/compat-native-preflight-probe-runtime-20261111-menu-041947-0178732.json)
dał stabilne metadane policy, backendu wejścia, managerów, list i materiałów.
Backend ma oczekiwany typ/metody i gotowe wskaźniki dispatch, marker
inicjalizacji 1. Policy ma indeks 1/wartość 1. Dla obu przycisków sześć list
callbacków jest pustych, before/pending/confirm są NULL; maska primary 15,
maski blokujące 0. Zarejestrowano materiały `D010818` oraz wewnętrzny Wstecz
`D010798`, oba ze slotem30=`A435880`; nie wywołano tej metody ani natywnego
pickera. Pozycje cache nie wskazują rekordu animacji (`animation_index=-1`).

Ten pomiar obejmuje 4239 odczytów, 50550 B i 188 ms; jest jedną próbką sondy,
nie benchmarkiem DLL. `mode_evaluated=false`, `action_ready=false` oraz
`phase_state_proven=false` pozostają jawne. Sama gotowość backendu i zgodność
materiału nie dopuszczają zdarzenia. Sonda nie mierzyła pola maski materiału
`+238`; warunek jego użycia należy do osobnego, świeżego preflightu.
[Budowa sondy:90 PASS z -Werror](../build/reports/compat-native-preflight-probe-build-20261111.json).
## Aktywacja: różnice i granice pierwszego etapu

[Kontrakt Mode](../build/reports/compat-mode-contract-20261111.md) porównuje
stareCE0110 z nowymi ścieżkami inline. Natywny getter47ADA40 zwraca maskę
wejścia, nie zegar. CurrentGUI ma inicjalizację TLS i ścieżkę assert;
przed jego wywołaniem potrzebny jest dowód gotowości na właściwym wątku.
Predykaty modelu mogą aktualizować cache. Nie należy uruchamiać ich
w sondzie tylko do odczytu ani zastępować odczytem bitów.

[Projekt integracji](../tools/compat_20261111/db67_mode_adapter_design.md)
ogranicza pierwszy etap wykonawczy do menuID8/Twórcy i WsteczID16.
Pełny worker zawiera nieprzeniesione ścieżki już przed obsługą menu;
sama zamiana hasha lub kilku vtable nie może go dopuścić. Pozostałe
okna wymagają osobnych potwierdzeń, a pełny dokument Twórców nie jest
warunkiem metadanych/ACK dwóch powierzchni.

[Wykaz luk preflight](../build/reports/compat-preflight-gaps-20261111.md):
między innymi nowy konstruktor inicjuje22 bity D8 zamiast dawnych20;
porównanie starej pary stanów Settings/Osiągnięć w menu opisano powyżej. Nie
rozszerzamy maski ani nie wycofujemy bramki na podstawie samej statyki.

## Izolowany etap DLL i zakończone badanie CK3

[Adapter Mode](../native/db67_mode.inc) ma oddzielną kontrolę odmowy i enabled,
ścisłe TLS oraz provider wejścia, a natywne wywołania należą do aktora HWND.
[Fixture 759 PASS z -Werror](../build/reports/db67-mode-build-20261111.json)
wykorzystuje atrapy i ma `game_calls=0`; nie potwierdza wykonania w EU5.

Zbudowano osobny TU [db67_stage_core.c](../native/db67_stage_core.c):
współdzielony kod 542F jest włączony z `READONLY_RESEARCH`, bez historycznego
AutoRun. Nowy worker, keyhook i aktor ograniczają zakres do publicznego
odczytu menu ID1–9 oraz otwarcia Twórców ID8 i Wstecz ID16. Kanał MCP
zachowuje osobne pochodzenie żądania, sesję i identyfikator; dispatch i ACK
obu powierzchni są odrębne. Pełny dokument Twórców i pozostałe okna nie
należą do tego pilota. [Mapa modułów](api-index.md#izolowany-etap-db67).

[Pełna budowa 064526-039](../build/db67-stage-20261111/20261111-064526-039/receipt.json)
dała Core SHA-256
`07DA2283A7B8513302027F738DB885B1FD0985BDD0DF01C7F53FE767AE9C8F53`,
tag `DB67-stage-menu-credits-v1-20261111`, z `-Werror`. Osiem fixtures:

| Moduł | PASS | Zakres dowodu |
| --- | ---: | --- |
| Mode | 759 | kolejność, odmowy, TLS i świeżość; atrapy wywołań |
| Gotowość wejścia | 1099 | exact typ/metody, gotowy dispatch, stabilność metadanych |
| Native preflight | 49688 | ograniczone odczyty policy, modeli, materiałów, cache i zdarzeń |
| Propagacja | 14733 | zamknięte publiczne poddrzewa, exact non-PushButton przodkowie, final2 i odmowy |
| Picker | 97 | ograniczony graf, geometria, typy, odmowy i brak prywatnego payloadu |
| Reader | 132 | publiczne podpisy, role i korzenie, prywatne payloady 0, ID0 payload 0 |
| Aktor | 89 | rzeczywisty transport/dispatch z atrapami helperów; game calls i hooks 0 |
| Worker | 154 | ticket, osobne pochodzenie, deadline, ACK, odmowy, status i nawigacja |

Łącznie **66751 PASS**. Worker po fault/niepełnym zdarzeniu zatrzaskuje
wyłączenie akcji i raportuje `ready=false`; publiczny odczyt oraz nawigacja
pozostają dostępne. Fixture potwierdza również odmowę kolejnego postu.
Sprawdzenia używają sztucznej pamięci, okien lub helperów zgodnie z zakresem
modułu; nie dowodzą zgodności natywnego ABI i efektu akcji w grze.

Builder najpierw emituje zoptymalizowany LLVM IR, sprawdza niepusty zbiór
definicji oraz trzy wymagane symbole nowego entry/aktora/keyhooka. Nie
występują wskazane definicje dawnych odbiorników, w tym `keyboard_proc`,
`input_thread`, `post_activation`, `activation_message_proc` i stare
kontrolery. Następnie linkuje **dokładnie ten sprawdzony IR**, ponownie
sprawdzając jego hash oraz domknięcie źródeł. IR SHA-256:
`DB5D65C2C82C09F2C5A2DAEFAB9B7B0FD4A759AFDE7B8093AFA0AA699AF43431`.
[Wynik audytu IR](../build/db67-stage-20261111/20261111-064526-039/optimized-ir-receiver-audit.json).
Dowód dotyczy nazwanych definicji: nie wyklucza inliningu i nie jest pełnym
grafem wywołań ani dowodem ABI. Nie deklaruje obecności tablicy symboli COFF.
Historyczne źródła są porównane z zamrożoną bazą C0DB; jedyna normalizacja
transportu usuwa dokładny wrapper `#ifndef DB_CORE_BUILD` wokół tagu.

### Pomiar końcówki zdarzenia: aktualna odmowa

[Świeża sonda event preflight v2](../build/reports/compat-event-preflight-probe-runtime-20261111-menu-051848-9354600.json)
dała stabilne metadane ID8 i zachowanego Wstecz ID16: 5040 odczytów,
56352 B, 188 ms, bez wywołań gry i payloadów tekstowych/prywatnych.
Maska materiału `+238` była NULL w obu zewnętrznych przyciskach oraz
wewnętrznym Wstecz, przy zgodnym exact typie i metodzie. Ta obserwacja
uzupełnia wcześniejszą sondę; nadal nie wykonuje natywnej metody materiału.

Oba zewnętrzne przyciski mają **`+8F8=1`**. Pięć indeksów animacji końcówki
zdarzenia wynosi odpowiednio `[-1,-1,261,262,-1]` dla ID8 oraz
`[-1,-1,2308,2309,-1]` dla ID16. Wcześniejsze `animation_index=-1` dotyczyło
innego pola cache pickera i nie wyklucza tych gałęzi zdarzenia. Obserwator
`+8D0` jest NULL, ale to nie usuwa propagacji ani animacji.

Pierwszy kandydat 756B odrzucał zarówno propagację, jak i animacje. Zachowany
[receipt 756B](../build/db67-stage-20261111/20261111-061711-460/receipt.json)
dokumentuje ten wcześniejszy etap; nie uruchomiono go w grze.

[Połączony pomiar propagacji i animacji](../build/reports/compat-animation-probe-runtime-20261111-menu-054048-6264888.json)
dał stabilne metadane obu publicznych kotwic: 6051 odczytów, 63969 B,
187 ms, `game_calls=0`, bez payloadów tekstowych lub prywatnych. ID8 ma
jeden liść Textbox; Wstecz ma liść Textbox i wewnętrzny Button bez dzieci.
Po siedmiu exact przodkach spoza rodziny PushButton łańcuch dochodzi do
korzenia. Ten zamknięty graf ogranicza ścieżkę propagacji kind0.

W **Core 07DA** [getter propagacji](../native/db67_propagation_metadata.inc)
zastąpił samą odmowę `+8F8==1`. [Integracja](../native/db67_stage_native.inc)
wymaga depth9, tych samych publicznych ról, rodziców, kontekstu i typów,
łączy metadane ze stanem preflightu oraz dwoma końcowymi odczytami wspólnego
RDS. Zdarzenie jest ograniczone do typów12/13 z button2. Bramki materiałów,
callbacków i animacji pozostają; nie jest to dopuszczenie dowolnej rekurencji
lub innych typów zdarzeń.

Wszystkie cztery rekordy animacji mają `record_id==index`, exact publicznego
ownera, pustą nazwę, `active2A0=0`, pustą listę callbacków stop i **po jednym
callbacku startowym**. Sześć obserwowanych list cache jest pustych. Samo to
nie usuwa gałęzi kopiowania, kolejkowania i zwalniania callbacku startowego;
[kontrakt animacji](../build/reports/compat-animation-contract-20261111.md)
pozostawia ją do celowanej analizy i pomiaru bez payloadów.

Kandydat 07DA nadal wymaga wszystkich indeksów animacji równych −1.
Z porównania pomiaru z kodem wynika więc, że **odmówiłby aktywacji przed
natywnym zdarzeniem dla tych obiektów**. Kandydata nie uruchomiono w grze.
`action_ready=false`, `mode_evaluated=false` i `phase_state_proven=false`
pozostają jawne. Nie należy instalować go jako działającej obsługi Twórców
ani usuwać bramki animacji dla uzyskania PASS. Następny kontrakt dotyczy
pojedynczego callbacku startowego każdego z czterech rekordów.

### Autostart i późniejsza zgodność MCP

Odczyt 11 listopada potwierdził hash zainstalowanego `VERSION.DLL`
`3BCDE059A9691052A4655C94DA48BED8A8A91754317FB5DE0C551A6B26944554`,
zgodny z [manifestem instalacji](../build/inprocess-install.json) oraz
[wdrożeniem proxy z 1 października](wczesniejszy-start-testera-20261001.md).
Aktywny wariant [version_proxy_passive.c](../native/version_proxy_passive.c),
budowany z `EU5_ACTIVE`, po forwardowanym API uruchamia worker, czeka 2 s,
ładuje sąsiedni `EU5AccessCore.dll` i wywołuje eksport `EU5AccessAutoRun`.
**Proxy nie ma bramki hasha EXE.** Exact-C0DB jest bramką dotychczasowego
Core przed uruchomieniem mowy/hooka; osobny etap DB67 ma własną tożsamość
EXE/PE. Nieobecność Core w chwilowym spisie modułów nie dowodzi, czy proxy
nie wywołało go wcześniej i czy Core odmówił.

Bieżący plik `build/EU5AccessVersionActive.dll` ma inny hash (`2754B31C…`)
niż zainstalowane proxy; nie użyto go ani nie podmieniono instalacji.
[Dotychczasowy instalator](../Install-InProcess.ps1) nadal wymaga C0DB.
Serwer [winpipe.py](../tools/mcp_eu5/winpipe.py) wymaga exact-C0DB, manifestu
czterech plików i starego tagu `542F-diagnostic-v1-20261028`, a decoder
[bridge.py](../tools/mcp_eu5/bridge.py) odrzuca inny tag odpowiedzi.
Sama przyszła wymiana Core nie wystarczy do MCP. Po ukończeniu kontraktu
DB67 potrzebne będą osobno sprawdzone profile pochodzenia instalacji,
procesu i wersji mostu; w tym etapie serwera ani instalacji nie zmieniono.

[Badanie CK3 jest zakończone](ck3-zgodnosc-aktualizacje-20261111.md).
Potwierdza przydatność generatorów kandydatów i ponownej kontroli po patchu,
bez gwarancji automatycznego portu ABI lub aktywacji. Własny generator RTTI
EU5 wyprowadził 16 ról zgodnych 16/16 z dotychczasowym zestawem DB67;
4/4 testy, `candidate_only`, `dll_admission=false`. Nie przejęto kodu CK3
do nowej DLL ani nie zmierzono oszczędności czasu przygotowania okna.

### Dalsze pomiary: otwarci Twórcy i rzeczywisty graf pickera

W tej samej sesji65 Computer Use potwierdził menu, następnie kliknął widoczny
przycisk Twórcy. Ekran pokazał Wstecz i kontrolki przewijania napisów.
To otwarcie przez Computer Use, bez nowej aktywacji DLL/MCP i bez odbioru NVDA.
[Kontrola menu przed otwarciem](../build/reports/compat-probe-runtime-20261111-menu-064354-8855051.json)
zachowała dwie kotwice zamkniętych Twórców; podpis Wstecz był jeszcze pusty.

[Pomiar otwartych Twórców](../build/reports/compat-action-probe-runtime-20261111-credits-open-065352-0830717.json)
przeszedł stabilne odczyty: 5670 RPM / 67035 B / 203 ms. Te same adresy,
typy, kontekst i rodzic powierzchni zostały zachowane. CreditsView ma
flags22 `206020`, CreditsDocument `206000`, obie alpha `[1,1]`; panel menu
ma `206038`, alpha `[0,1]`. Wstecz ma `204000`, alpha `[1,1]`.
W obu kontekstach pięć liczników modalności oraz focus/capture wynosi zero.
Sam podpis lub alpha nie stanowi osobnego dowodu aktywacji; obserwacja ekranu
i zmiana względem zamkniętego stanu są niezależnymi świadkami otwarcia.

[Capture w menu](../build/reports/compat-animation-capture-probe-runtime-20261111-menu-063157-1640238.json)
i [capture po otwarciu](../build/reports/compat-animation-capture-probe-runtime-20261111-credits-open-073636-8851391.json)
potwierdzają cztery exact inline callbacki `CB665F8`: entry-owner i capture-owner
są właściwym publicznym przyciskiem, allocator wskazuje `base+EC427A8`,
statement jest poprawnym wskaźnikiem bez dereferencji. Po otwarciu tablica
rekordów zmieniła adres/capacity/count, zachowując indeksy i publicznych ownerów.
Kolejka158 ma wtedy **array=0/capacity=0/count=0**, podczas gdy przed otwarciem
miała capacity1. To rzeczywisty stan wymagający natywnej alokacji kolejnego
batcha. Przygotowany getter animacji odmawia mu (`BOUNDS=3`), bo wymaga
miejsca w istniejącym buforze. Przyszła poprawka musi objąć tę ścieżkę
alokatora, bez pominięcia native eventu, własnego kopiowania lub wykonania statementu.

Nowa sonda uruchamia rzeczywisty `s67p_walk`, wspólny RDS i geometry preflight
przez zewnętrzny RPM. Nie wywołuje NativeRect, PointToLocal, NativePick,
Blocked ani zdarzeń. `native_hit_proven=false` i `action_ready=false` pozostają
bezwarunkowe. Pole `requested_phase` jest etykietą próby, nie samodzielnym
dowodem ekranu. Liczniki głównej próby są drukowane przed dodatkową,
osobno stabilizowaną diagnostyką miejsca odmowy.

| Wariant / dowód | Wynik i wniosek |
| --- | --- |
| [v1](../build/reports/compat-picker-probe-runtime-20261111-credits-open-065639-9178152.json) | odmowa przed RPM: własny uchwyt sondy nie miał SYNCHRONIZE; poprawiono w v2, bez osłabienia kontroli procesu |
| [v2](../build/reports/compat-picker-probe-v2-runtime-20261111-credits-open-071325-5010065.json), [v3 z diagnostyką](../build/reports/compat-picker-probe-v3-runtime-20261111-credits-open-073314-3104326.json) | po34 nagłówkach odmowa na dokumencie; metoda90C8E90 i cache zgodne, lecz modes151/152=`44/44`, poza dawnym limitem11 |
| [v4](../build/reports/compat-picker-probe-v4-runtime-20261111-credits-open-074754-9479405.json) | bitowe wyrównanie dopuszczone w osobnym wariancie; po43 nagłówkach odmowa na exact Window CECDD28, metoda90DB9A0, size0/0, bez bitu20000 |
| [v5](../build/reports/compat-picker-probe-v5-runtime-20261111-credits-open-075353-2425574.json) | pusty Window dopuszczony w osobnym wariancie; po61 nagłówkach odmowa na Textbox CCF8A08 dokumentu, metoda53DA0F0, modes14/14, bez przyjętej wczesnej ścieżki |

[Ghidra trzech funkcji geometrii](../build/reports/compat-ghidra-compat-db67-20261111-073422-df80b91b536c47158a500b7d34766b22.json)
potwierdza maski wyrównania `7/70`, POPCNT i TZCNT: format jest bitowy,
`44` jest poprawnym wariantem. Nowy wariant zachowuje zero oraz po jednym
bicie każdej osi, odrzuca kombinacje wielobitowe i bity88.
[Ghidra WindowContainsPoint](../build/reports/compat-ghidra-compat-db67-20261111-074931-5fce4921a60b4f2eae60626a4bcbc879.json)
oraz instrukcje potwierdzają powrót false dla zerowej osi przed D0/material;
przy braku bitu20000, dla parametrów pickera0/0, WidgetPick nie przechodzi
do dzieci tej kontrolki. Nie dopuszczono dowolnych widocznych Window.

[Budowa sondy v5](../build/reports/compat-picker-probe-v5-build-20261111.json):
`-Werror`, **124 PASS** wariantu pickera oraz **1351 PASS** modułu animacji.
Fixture sprawdza m.in. odmowy niewłaściwej metody/rozmiaru/bitu20000,
zmiany zależności i brak prywatnych odczytów. Pliki wcześniejszych sond,
ich źródła i wyniki pozostawiono bez zmian. Warianty wyrównania/pustego Window
są narzędziami badawczymi; **Core07DA nadal ich nie zawiera**. Wyników nowych
fixtures nie należy dodawać do historycznej sumy budowy Core.

W poprzedniej turze próba odwrotna **nie została wykonana**: po odrzuceniu zgody terminalowej
Computer Use zgłosił zatrzymanie fizycznym Escape i zakazał dalszego sterowania
w tej turze. Na późniejsze wyraźne polecenie użytkownika powtórzono zgodę
na budowę; budowę i odczyt v5 zakończono, bez wznowienia Computer Use.
Ten historyczny brak uzupełniają poniższe wyniki; nie zmienia to zakresu
ówczesnych sond.

### Dokończenie próby odwrotnej i metadane dokumentu

Po nowym poleceniu użytkownika 11 listopada oraz krótkim wstrzymaniu lokalnej
klawiatury/myszy Computer Use zakończył próbę powrotu.
[Zapis obserwacji](../build/reports/compat-credits-return-observation-20261111.json):
Wstecz → menu, ponowne otwarcie Twórców, jeden Escape → Twórcy nadal otwarci,
Wstecz → menu. Nie ponawiano Escape. To wejście Computer Use i obserwacja
ekranu, bez natywnego wywołania przez sondę, nowego Core/MCP lub oceny NVDA.
Ujemna próba Escape nie jest wynikiem obsługi Escape w nowej DLL: stage
[keyhook](../native/db67_stage_keyhook.inc) i worker mają własną trasę Back,
która w tej sesji nie działała. Przyczyny braku zamknięcia po natywnym klawiszu
nie rozstrzygnięto samym screenshotem.

[Końcowy pomiar zamknięcia](../build/reports/compat-action-probe-runtime-20261111-credits-closed-080419-3496244.json)
przeszedł dwa końcowe odczyty metadanych: 5670 RPM / 67035 B / 187 ms,
bez wywołań gry i prywatnych/tekstowych payloadów. Adresy, typy, rodzice
i kontekst obu powierzchni oraz Wstecz są zgodne z pomiarem otwarcia.

| Rola | Otwarci Twórcy: flags22 / alpha | Po powrocie: flags22 / alpha |
| --- | --- | --- |
| mainmenu_panel | `206038` / `[0,1]` | `206020` / `[1,1]` |
| CreditsView | `206020` / `[1,1]` | `206038` / `[0,1]` |
| CreditsDocument | `206000` / `[1,1]` | `206018` / `[1,1]` |
| Wstecz | `204000` / `[1,1]` | `204008` / `[1,0]` |

Dokument zachowuje alpha1/1 także po zamknięciu. Osobny hidden/requestedHidden
i kontekst są konieczne; nie wolno zastąpić ich samą alpha lub obecnością
podpisu. To ukończona próba odwrotna dla tych obiektów w sesji65, bez dowodu
ACK nowego aktora DLL.

[Sonda metadanych dokumentu v2](../build/reports/compat-credits-metadata-probe-v2-runtime-20261111-084151-8696035.json)
potwierdziła cztery Textboxy w znanej części publicznego poddrzewa Twórców:
4284 RPM / 50412 B / 234 ms. Pierwszy to ten sam adres, na którym zatrzymał
się picker v5. Wszystkie mają zero dzieci i wskaźników1D0/1D8/3A8,
niezerowy E8 oraz renderer D0 typu VT `D0108D8`. Pierwszy ma flags408=`11`,
pozostałe `10`; żaden nie ma wczesnego bitu20. Nie odczytano wnętrza E8,
treści Textboxów ani prywatnych wartości. Pomiar zamkniętego poddrzewa nie
dopuszcza aktywacji i nie zastępuje jego późniejszego odczytu przed akcją.

Dokładny alokator kolejki158 został tym razem dereferencjonowany tylko
w polach tożsamości: VT `C3B5BF8`, slots8/10=`5180/5200`, przy pustym
buforze array/capacity/count0. Wstecz jest hidden i zachowuje nagłówek
podpisu o długości6; nie odczytano jego payloadu.

[PE/RTTI dla zmierzonych typów](../build/reports/compat-credits-picker-types-20261111.json),
odtwarzalne przez [własne narzędzie](../tools/compat_20261111/credits_picker_types.py),
rozpoznaje renderer jako `CPdxGuiGfxTypeTextbox`, alokator jako
`CPdxNewDeleteAllocator`, a pominiętą klasę `CABCCD8` jako `CPdxGuiScrollBar`.
To metadane exact EXE sprawdzonego przed/po, nie analiza Ghidry ani dopuszczenie
natywnej ścieżki materiału, kontrolera lub scrollbara.

Pierwsza [sonda dokumentu](../build/reports/compat-credits-metadata-probe-runtime-20261111-082157-1406370.json)
odmówiła przed publikacją wyniku, bo wymagała znanej klasy każdego potomka.
V2 pomija nieznane klasy i potomków Textboxów; **omitted_nodes=1**,
**full_subtree_coverage=false**. To celowany pomiar znanych Textboxów,
nie pełna zgodność poddrzewa/pickera. Nie rozszerzono akceptacji DLL.
[Budowa v2](../build/reports/compat-credits-metadata-probe-v2-build-20261111.json):
`-Werror`, 19 sprawdzeń PASS, w tym własna próbka dodatnia, odmowa złego
renderera/klasy/cyklu, zmiana alokatora, pominięta klasa i zerowanie odmowy.

Użytkownik poprosił też o wyłączenie globalnego Escape zatrzymującego
Computer Use. Udostępnione API sky nie ma takiej opcji; nie zmieniano
konfiguracji ani mechanizmu zatrzymania. Oficjalna
[dokumentacja Computer Use](https://learn.chatgpt.com/docs/computer-use#windows-foreground-use)
opisuje działanie na aktywnym pulpicie Windows, bez równoczesnej pracy w tle
w tej samej sesji. Przyszły kanał MCP EU5 jest osobną drogą działania bez
OS foreground; jego próba nadal wymaga zgodnego Core DB67.

### Instalacja Core362D i pointowy preflight

Użytkownik zlecił wymianę DLL po zakończeniu powyższych pomiarów. Zamiast
dopuszczać dalszą ścieżkę renderer/kontroler nieużywaną dla danego punktu,
nowy [preflight punktu](../native/db67_stage_picker_point.inc) odtwarza granicę
natywnego przejścia: wszystkie cztery exact metody Widget/Button/Textbox/Window
sprawdzają lokalne `0<=x<sizeX`, `0<=y<sizeY` przed materiałem/kontrolerem.
Źródła: Ghidra033725, Ghidra074931 i instrukcje wskazane wyżej. Przy wyniku
false, opcjach pickera0/0 i braku D8&20000 native nie odwiedza dzieci.
Nie wolno pominąć tego ostatniego bitu lub traktować disabled jako hidden.

Geometria dziecka jest najpierw odczytana i stabilizowana w RDS, także dla
hidden. Dla odwiedzanej widocznej gałęzi aktor wywołuje potwierdzony czysty
helper90C5200 na wątku HWND, z własnym buforem wynikowym i świeżością/TTL.
Żaden aktywny RDS nie obejmuje wywołania native. Kopie już sprawdzonych
zależności trafiają do własnego, ograniczonego proof; po transformacjach są
jeszcze raz czytane w całości dwoma przebiegami. Limity8192 zakresów/512KiB
pozostają. To dane dopuszczenia, nie emulacja trafienia: właściwy NativePick
nadal musi zwrócić zewnętrzny publiczny button, a special roots nie mogą go
zasłaniać. Wewnątrz granic Textbox nadal wymaga znanej wczesnej ścieżki;
nie rozszerzono obsługi materiału Textboxu lub ScrollBar. Zmiana geometrii,
typów, zależności lub żądania daje odmowę. Wyjątek native wyłącza akcje.

[Getter animacji growth](../native/db67_animation_contract_growth.inc) zachowuje
poprzedni kontrakt i dodatkowo dopuszcza wyłącznie zmierzony batch158 o
array/capacity/count0. Native append5B5F620 wykonuje zwykłą alokację przez
exact allocator EC427A8/VT C3B5BF8/slots5180,5200. Nasz kod nie alokuje ani
nie kopiuje bufora gry i nie wywołuje statementu. Wzrost pełnego niepustego
batcha lub primitive128 pozostaje odmową. Po press nowa kopia closure musi
być znanej rodziny, zgodna ze źródłem, właścicielem i statement pointerem.
Sourceproof żyje lokalnie przez jeden dispatch; drugi INITIAL i RELEASE
porównują go, zamiast odnajdywać nowy cel. Wszystkie wcześniejsze kontrole
tożsamości/stanu/modelu/fokusu/modalności/wątku/TTL i niezależnego ACK pozostają.

[Receipt budowy](../build/db67-stage-20261111/20261111-101714-004/receipt.json):
Core SHA-256 `362D98CD738117BD47B115C9EB6A84791AF8EF7F66865B87E890242EAFEA1838`.
68178 sprawdzeń PASS w9 fixtures; -Werror, domknięcie źródeł oraz ten sam
audyt/link IR co poprzednio, z tą samą granicą nazwanych definicji/inliningu.
Picker163 sprawdzenia, animacje1361. Fixtures obejmują pominięcie poddrzewa
po bounds, wymuszone przejście20000, brak wczesnej ścieżki w granicach,
zmiany w trakcie transformacji, wygaśnięcie, pusty batch → nową kopię,
odmowy złego alokatora i zachowanie źródła press/release. To nie runtime gry.

Serwer [winpipe.py](../tools/mcp_eu5/winpipe.py)/[bridge.py](../tools/mcp_eu5/bridge.py)
wiąże teraz exact hash EXE z jego tagiem: C0DB →542F-diagnostic-v1-20261028,
DB67 →DB67-stage-menu-credits-v1-20261111. Nie akceptuje dowolnego nowego EXE
lub zamienionych tagów. Wciąż wymaga czterech własnych plików, manifestu,
tożsamości procesu i ścieżki Core, a ACK pochodzi z DLL. [28 testów MCP](../build/reports/mcp-db67-tests-20261111.json)
PASS poza sandboxem; testy named pipe dotyczą własnego procesu, nie EU5.
Świeży proces `Provenance.install_identity()` po instalacji potwierdził DB67
i Core362D. Długo działający serwer musi wczytać zmienione moduły ponownie;
jednorazowy klient STDIO uruchamia świeży proces bez zmiany konfiguracji Codex.

[Instalator](../tools/Update-EU5Db67StageCore.ps1) przed zmianą i ponownie przed
kopią sprawdził zamknięcie gry, EXE, manifest czterech własnych plików oraz
źródła/IR/logi testów. Nie zmieniał proxy, Controller Client ani licencji.
[Receipt instalacji](../build/reports/db67-stage-install-20261111.json) potwierdza
hash skopiowanego Core i nowy manifest DB67. Kopia czterech plików i starego
manifestu: `build/inprocess-backups/20261111-093324-7924921-db67`.
Core0217 pozostaje materiałem do wycofania; nie działa z nowym EXE.
Gra nie została uruchomiona, `RuntimeConfirmed=false`, `NvdaConfirmed=false`.

## Następny krok

Osobny start i odbiór zainstalowanego Core362D: odczyt menu Góra/Dół/Home/End,
Enter na Twórcach, Enter na Wstecz oraz osobno Escape. Oczekiwane komunikaty
po świeżym ACK: „Twórcy otwarci” i „Powrót do menu potwierdzony”. Ctrl+Shift+F12
pozostaje pauzą. Następnie MCP bez OS foreground i ocena NVDA; źródło mowy/API
nie zastępuje odsłuchu. Inna pozycja menu ma jawną odmowę etapu. Brak pełnego
dokumentu i pozostałych okien pozostaje materialnym ograniczeniem.
Instalacja jest zakończona, **gra jest zamknięta i nie jest do niej potrzebna**.
Każdy start asystenta wymaga nowej jednorazowej zgody terminalowej.
