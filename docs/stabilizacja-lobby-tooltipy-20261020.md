# Stabilizacja tooltipów i diagnostyka powrotu — 20 października 2026

Etap realizacji zatwierdzonego planu: wspólna DLL76DA jest zbudowana
i zainstalowana. Obejmuje odtworzenie własnego obserwatora tooltipu,
wiarygodne pochodzenie pomiarów, osobną odmowę niestabilnej treści i dane
potrzebne do rozstrzygnięcia dwóch różnych blokad Escape. Nie oznacza
potwierdzonego odczytu body, powrotu w grze ani gotowej edycji zestawów.

## Pochodzenie diagnozy

W fazie planowania odczytano wyłącznie własne logi sesji
PID16276/creation134369197415506678 z Core6C7C. EXE1.0/C0DB, manifest4,
pliki4, archiwum i moduły były zgodne przed/po. To pomiar historyczny;
przy kolejnej próbie trzeba ustalić świeżą sesję.

Pierwszy ROOT Dyplomacji: witness LIST_CHANGED7, LISTS_BEFORE5,
list_kind1/reason56/mask136. Własny wpis przeszedł ID/route/function/opaque,
idle i powtórzenie nagłówka. Zmieniły się count i stamp, a array/index/entry
pozostały zgodne. Ponieważ poprzednio PRE był ostatni, za nim dopisano wpisy.
Nie ustalono autora dopisania. Wcześniejsze dziecko kończyło się w tej samej
fazie, bez dowodu identycznej szczegółowej maski.

Serial2 odziedziczył profil serial1: logger używał ostatniego zakończonego
profilu, zanim bieżący timeout zakończył cleanup. Nie są to nowe pomiary kosztu.
Pozostałe timeouty nie dowodzą tej samej przyczyny listy.

Zestawy odmawiały na root NativePick przed Mode; Zasady odmawiały później
na Mode. [Powrót Zestawów](zasady-zestawy-powrot-20261020.md) i
[Mode Zasad](zasady-escape-mode-20261019.md) zachowują oddzielne dowody.
Stage6 mapy oznacza odmowę całego proofu popupu, nie obecność widocznego okna.

## Wspólny obserwator tooltipu

Zmiana dotyczy K-TOOLTIP/K-HWND/K-BUSY i wszystkich naturalnych tras
ROOT/CHILD FrontEnd/lobby. Zachowano istniejące ABI z raportów Ghidry
rejestracji/dispatchera i niezależnych instrukcji; nie dekompilowano ponownie
potwierdzonych funkcji ani nie kopiowano nowych ciał do projektu.

- Nowy `tnf_sync_append` ponownie potwierdza dokładną PRE mask136,
  wzrost count, dawną pozycję last, aktualną pozycję przed ogonem oraz oba
  zgodne idle nagłówki i pełny POST baseline. Źródło/thread/context pozostają
  aktualne. Inne ListChanged odmawiają.
- `sync_attempted` jest ustawiany przed pierwszą mutacją. Stare okno
  obserwacji zostaje zamknięte; nowa epoka odrzuca stary proof, pre/prior/ready
  i opóźniony POST. Nie publikuje się wcześniejszej treści.
- `TNP_SYNC_PAIR=16` korzysta z istniejącego native Remove → naturalny
  drain → Add wyłącznie własnego PRE. Następne ARM wraca do WAIT_WITNESS,
  bez ponownego bind lub Show. Wymagane są dwie nowe zgodne pary klatek.
- Rezydentny ledger rejestracji jest monotoniczny: nieparzysty oznacza
  wydane Remove i oczekujący drain, parzysty niezerowy wydane Add;
  zero oznacza brak operacji. Osobny
  `maintenance_add_confirmed` wymaga exact ID/wrapper/function/opaque
  i nowej pozycji last. Cancel nie zeruje ledgeru ani nie odtwarza Add.
  Niepotwierdzony/partial Add przechodzi do istniejącej quarantine/poison.
- Guard wyboru kraju odmawia również dla pending3/5 i parzystego
  niepotwierdzonego Add. Zdrowa, nieaktywna para rezydentna pozostaje dozwolona.
- Terminy, pełne source/owner/idle/NativePick/modal guards i cleanup Hide
  pozostają. Druga zmiana listy kończy tę próbę, bez odnowienia czasu.

`TT_UNSTABLE=13` dodano na końcu istniejącego enum. Mapowanie wymaga
COMPLETE, TTE_UNCONFIRMED, zakończonego bieżącego providera i zachowanego
fatal LIST_CHANGED. Busy/drain nie pozwala dereferencjonować providera.
Timeout, źródło i parser zachowują odrębne wyniki. Komunikat:
„Nie można potwierdzić stabilnej treści podpowiedzi”. Nieudane dziecko
zachowuje rodzica i jego pozycje; Escape nadal wraca jedną warstwę.

## Pomiary i numeryczna diagnostyka

Profil transportu ma serial/valid oraz własne kopie stage/expression/boundary.
Snapshot jest dostępny dopiero po DONE/callback0 i zakończeniu transportu,
wyłącznie dla właściwego issued serial. Dane niedostępne mają valid0/zera;
nie są dowodem zerowego kosztu. Log nie pobiera globalnego starego stage.
Nieopublikowany profil podczas drain nie służy do porównywania czasu.

Naprawiono draft czytnika: składnię, powielony ogon, ścisły format,
CreateNew/GUID i pin hash. Default wymaga pełnej nowej proweniencji;
legacy dopuszczono wyłącznie jawnie dla exact6C7C, z nieznaną proweniencją.
Nowy release reader wiąże artifact hash, własne skrypty, EXE, manifest4,
pliki4, archiwum oraz świeżą sesję/moduły przed/po. Nie czyta pamięci gry.
Activation log dopuszcza dokładne numeryczne krotki MRW Pick, bez payloadów.

Mode117 ma osobne, ograniczone próbki tuż przed/po dwóch już wykonywanych
Mode, po zwykłym Pick/Block. Pasywnie mierzy byte83570CC, TLS slot0/4A28/
47A8/registry occupied i obecność service oraz exact single/tag0/D0/codes.
Nie dereferencjonuje service, nie inicjalizuje TLS i nie wywołuje gettera.
Każda próbka ma prywatne final2 i limit5ms; niepełna lub zmieniona para
pozostaje UNKNOWN. Zgodne pre/post nie wykluczają zmiany wewnątrz Mode.
Guardy, liczba Mode i zdarzenia12/13 nie zmieniły się. Nowy numeryczny
event `rules_mode_diagnostic` jest zapisywany po zakończeniu aktora.

Mapstage6 zachowuje pierwszą klauzulę odmowy z JUŻ wykonywanych odczytów:
sample, node/child, known mask, raw flags, rozpoznane counts/candidate.
Nie dodano RPM lub powtórzeń proofu. Niewykonana surface i udana alternatywa
popupu wiersza nie dziedziczą starego TLS. Limit to24 read + najwyżej24 popup
events. Istniejąca deduplikacja mowy500ms pozostała. Klasyfikacja initial
loading wymaga wyniku nowych danych; nie odblokowano niepotwierdzonego GUI.

## Sprawdzenia i granice

[Artefakt76DA](../build/reports/lobby-stabilization-artifact-76DAAF4D79A8-20261020.md):
Core Werror,9 fixtures C5844 i PS65 — razem5909 PASS. Niezależne reviews
produkcji, fixture, czytników i audyt artefaktu PASS. Wszystkie415 hashów
przed/po/current zgodne, closure194. Z407 bazowych C/H/INC zmieniono20,
dodano3; pozostałe387 bez zmian. Archiwum i kompilator/logi/binarki zgodne.

Frame fixture używa rzeczywistych guardów nad własną pamięcią. Provider
seamuje canonical registration; actual-Core fixture testuje rzeczywiste
readback/unique-ID/idle helpers. Żaden test nie wykonuje native Remove/Add
w EU5 ani nie dowodzi body/NVDA. Osobno sprawdzono stare proof/POST, dwie nowe
pary, kolejną zmianę listy, cancel/timeout/drain/fault, serial profilu,
rodzica po błędzie dziecka i niemożność nadpisania raportów.

Pierwszy build odmówił na linku NtCurrentTeb przed testami. SDK-equivalent
intrinsic GS/TIB Self rozwiązał ten call. Drugi przebieg zatrzymał nowy test
mapy: mutował nagłówek wewnątrz pierwszej próbki zamiast między próbkami.
Poprawiono wyłącznie moment mutacji fixture; finalny przebieg przeszedł.

Instalacja20 października01:47 lokalnie: po zwykłym zamykaniu przez
użytkownika i nowej jednorazowej zgodzie, closed/EXE/manifest4/pliki4/backup
PASS. Kopia6C7C+manifest w `build/inprocess-backups/20261020-014748-119-lobby-stabilization-97debeb1/`.
[Start48](../build/reports/lobby-stabilization-start-20261020-48.json):
PID23452/creation134369272711482984, Core76DA/base140714560323584/9744384,
EXEbase140700125233152/144310272; jeden request, zero wejścia/kampanii.
48 zużyty, każdy kolejny start wymaga nowego launchera i jednorazowej zgody.

## Próba76DA —20 października, pierwsze wyniki

Użytkownik nadal otrzymuje odmowę stabilności lub timeout w Dyplomacji;
osobno zgłosił timeout dziecka Religii podstawowej. Nie potwierdzono body.
[Pierwszy odczyt własnego logu](../build/reports/lobby-stabilization-evidence-23452-134369272711482984-20261019-235416-4371666-29e72370d9a4498b9419d24ea4dbaa58.txt)
oraz [odczyt powrotów](../build/reports/lobby-stabilization-evidence-23452-134369272711482984-20261019-235805-1091534-b809f8092d264158a532a90d8059cc11.txt)
potwierdziły tę samą sesję23452/creation134369272711482984, EXE1.0/C0DB,
Core76DA, manifest4/pliki4/archive przed i po. Zero pamięci gry/callów/wejścia.

- ROOT serial1924: COMPLETE, engine UNCONFIRMED, presentation13,1375ms;
  witness LIST_CHANGED7/LISTS_BEFORE5/PRE1/reason56/mask136. Z kodu wynika
  wejście w jedyną próbę synchronizacji, ale obecny suffix nie rozróżnia
  odmowy kwalifikacji helpera od drugiej zmiany po rearm. Nie osłabiać POST
  baseline ani nie powtarzać Show na tej podstawie.
- Serial1926: timeout2063ms, profile_valid0 i zera. To poprawna niedostępność
  profilu, bez dziedziczenia danych1924; nie wyznaczać z tych zer kosztu.
- Serial1928: timeout2172ms, profil własny/valid1, READ_TIME5, source102
  wywołania/1075336µs, actor1727114µs. Serial1924 miał source52/597275µs
  i actor1135095µs. Source jest częścią actor, a bezpośrednie sourceproof
  poza adapterem nie są liczone w source_calls; różnica nie jest czasem native.
  boundary_calls0 wskazuje brak istniejącego memo na tej trasie ROOT.
- MRW OPEN token10 przeszedł dispatch7. CLOSE11–18: każde root Pick trafiło
  w ten sam inny element, native_rejection5, result3; identyczna geometria.
  Użytkownik ostatecznie wyszedł z MRW i Zasad wielokrotnym Escape, lecz brak
  MRW CLOSE dispatch/ACK w tym przedziale. Nie uznawać tego za udaną własną
  akcję ani przypisywać jej natywnemu Escape bez osobnego dowodu.
- Rules CLOSE19: dispatch7, Mode single1/confirm0, obie próbki pełne/zgodne,
  TLS7, blokada0, D0=99. To poprawny przypadek kontrolny; nie wyjaśnia
  historycznej odmowy Mode. Użytkownik potwierdził faktyczne zamknięcie.
- Początkowa odmowa mapy: clause22/node3, czyli nazwa popupu inna niż
  dopuszczony terrain; po wyborze kraju125ms epizod clause16, niezerowy origin.
  Nie dowodzi to rozpoznanego ładowania ani widocznego obcego okna.

## Trafiony element MRW i kandydat AFAF

Użytkownik ponownie otworzył MRW i pozostawił okno do odczytu. Nowa sonda
`native/rules_preset_pick_hit_probe_20261020.c` jest kompilowana osobno,
nie do Core. Pierwszy pomiar00:08 UTC odmówił na aktualizacji GUI
(3 cykle297ms,10496 RPM/118525B); brak danych hit nie był wynikiem dodatnim.
Jeden ponowny odczyt niezmienionego helpera dał
[dwie pełne spójne próbki](../build/reports/rules-preset-pick-hit-23452-134369272711482984-76DA-20261020-20261020-001103-0624309-dabcdf0711dc4a78917701787e519fb2.txt),
3 cykle313ms,49414 RPM/528966B, bez osiągnięcia limitu. Przed i po:
sesja48, EXE, Core76DA, manifest4/pliki4/archive, helper/closure zgodne.

Każdy dodatni cykl ma pełny świeży active MRW source, rzeczywisty odczyt
NAV_BACK pomijający teksty, dwie próbki metadanych oraz sourcepair/final2.
Historyczne target/hit/root/token11 są tylko seedami. Bieżący exact Close
pozostał zgodny; obie ścieżki są wzajemne do tego samego root/context.
Close631BF20 ma26×26, raw364/10, scale1/0.6, modes18/18, TNC_OK i materiał
6581A40/slot30=32BDEC0. Bieżący hit631BF20 ma jedno dziecko i ścieżkę
całkowicie poza MRW i Zasadami, w lobby. Nie dowodzi to historycznej tożsamości
elementu ani trafienia w obecnej chwili; brak nowych NativePick/Rect/callów.
Metadata/material nie stanowią dowodu trafienia w materiał. Trzeba ustalić
warunek pominięcia gałęzi lub różnicę transformacji, bez osłabiania guardów.

[AFAF](../build/reports/lobby-stabilization-artifact-AFAF11BECC06-20261020.md)
zbudowana00:11 UTC, niezainstalowana: Core Werror i3594 PASS; niezależny
audit445 SHA PASS,415 wejść przed/po/current, closure187, delta5 wobec76DA,
405 bazowych C/H/INC bez zmian. Przygotowana granica `tnp_normal_current`
obejmuje tylko niezmienione dwa ready/sourceproof i cleanup_owned. Kończy się
przed bind/Show/Hide/rejestracją/YIELD. Istniejący MAP runner wykonuje sample
dwukrotnie, memo i final2; następny call tworzy nowy scope. NULL zachowuje
dotychczasowy odczyt. Runtimowy spadek kosztu nie jest jeszcze zmierzony.

Nowy suffix6: `sync_state/result/clause/kind/reason/mask`. State jest prefiksem
bitów1 helper,2 kwalifikacja,4 rozpoczęty seam,8 READY,16 ponowne ARM,
32 kolejna fatalna odmowa witness. Helper zapisuje pierwszą klauzulę0..25
i szczegół listy z już istniejących odczytów. Pierwotny witness pozostaje.
Snapshot wymaga terminalnego providera dokładnego request serial; dane nie
są ważne na podstawie samego profilu czasu. Nowe3PS czytają wyłącznie nowy
schemat, nie zastępują zamrożonych czytników76DA. Fixture obejmuje odmienną
odmowę POST podczas kwalifikacji oraz drugi PRE append po nowym ARM,
cancel/cleanup/serial/reset, pure sample2/NULL i odmowę finalizacji.

Obecne czasy nadal nie rozdzielają całej walidacji, oczekiwania i sprzątania:
source_us to adapter, actor_us obejmuje cleanup, a różnica względem elapsed
zawiera również kolejkę/polling/publikację. Taki szczegół pozostaje dalszą
pracą planu; nie zgadywać go przez odejmowanie liczników.

## Dalsze rozróżnienie timeoutu i geometrii — 20 października

[Kolejny odczyt logu 76DA](../build/reports/lobby-stabilization-evidence-23452-134369272711482984-20261020-002021-4066656-38b117b78aa94f0690a72d38a50842f5.txt)
zawiera rodzica 4433 oraz dziecko 4437. Rodzic powstał z odnośnika w tekście
elementu: jedna linia i jeden odnośnik, engine NO_TOOLTIP, publikacja OK.
Dziecko przekroczyło termin po 2407 ms, z profile_valid=0. ui_validation=3
oznacza zajętą własność grafu; zerowe liczniki HWND i prezentacji nie dowodzą,
że aktor nie rozpoczął pracy. Nie można z nich wyznaczyć miejsca zatrzymania.
Przegląd kodu wykazał lukę: końcowy wynik dostarczony po timeoutcie UI był
zwalniany bez zapisania profilu. Osobna przygotowywana zmiana obejmuje
nieblokujący odczyt własnej fazy transportu oraz pojedynczy zapis końcowy
przed zwolnieniem wycofanego żądania. Nie przedłuża terminu i nie wznawia akcji.

Celowana Ghidra w istniejącym TEMP, na zgodnym C0DB, zakończyła dwie funkcje
pozycjonowania 30DBAF0 i 30DBC50. Ich granice ograniczono do potwierdzonych
rekordów PE, a transakcję zmian projektu wycofano. Niezależne instrukcje
potwierdzają, że każdy z bajtów +151/+152 zawiera oba tryby osi: low&7 dla
poziomej, high&70 dla pionowej. Nie są to osobne bajty osi. Przy skali lokalnej
1 i trybie 0x12 pozycji Close nie zmieniają te korekty. Nie wykazano błędu ABI.

[Metadane VT](../build/reports/preset-pick-geometry-metadata-20261020.json)
wiążą slot +58 kontenerów z DBAB20. Pierwszy odczyt odmówił dekompilacji,
ponieważ nie miał granic funkcji. Osobny
[ograniczony CFG](../build/reports/preset-point-test-cfg-20261020.json)
objął wszystkie osiągalne ścieżki: 25 instrukcji, dwa RET, 87 kolejnych bajtów,
bez CALL, pośrednich skoków lub wyjścia poza limit. To dowód instrukcji
Capstone, nie kolejna dekompilacja Ghidry ani dowód .pdata. Funkcja sprawdza
wyłącznie 0 <= x < width i 0 <= y < height. Instrukcje i dekompilacje pozostały
w TEMP; raporty projektu zawierają własne metadane i wnioski.

## Kolejność gałęzi MRW i kandydat 94AD

[Pomiar geometrii](../build/reports/rules-preset-pick-geometry-23452-134369272711482984-76DA-20261020-20261020-004515-8436694-89706671d5c64c238f62c1ae71206516.txt)
z 00:45 UTC ponownie potwierdził sesję i instalację 76DA przed i po odczycie.
W ośmiu ograniczonych cyklach uzyskano jedną pełną, spójną obserwację:
dwa odczyty metadanych, dwa pełne źródła oraz final2. Pozostałe cykle odmówiły
na BUSY. Łącznie 500 ms, 44 422 RPM, 488 470 B, bez osiągnięcia limitów,
bez tekstów, wywołań gry, klawiszy lub zmian w procesie.

Warstwa MRW ma indeks 1 w root, warstwa lobby indeks 2. Picker przegląda
od końca. Obie listy priorytetowe są puste; jedyny modal jest rozpoznanym
ukrytym oknem przygotowania, capture i focus są zerowe. Natywna droga
kontekstu również wybrałaby root. Geometria zachowuje punkt z logu wewnątrz
przycisku lobby; test materiału obu przycisków ma rozpoznaną metodę,
pustą maskę i właściwego właściciela. Zgodnie z istniejącymi instrukcjami
pusta maska nie odrzuca trafienia. To wyjaśnia wcześniejsze zwrócenie
przycisku lobby; brak dowodu błędnej transformacji lub potrzeby korekty ABI.
Nie wolno zastępować tego testu bezpośrednim Pick na MRW. Poszukiwana
odrębna droga klawiaturowa close_window wymaga własnego kontraktu.

[94AD](../build/reports/lobby-stabilization-artifact-94AD2D442E31-20261020.md)
zbudowano o 00:49:58 UTC, Core Werror i 2769 sprawdzeń PASS, bez instalacji.
Zawiera AFAF oraz nieblokujący progress transportu i pojedynczy wpis retired
po końcowym wyniku utraconego biletu UI. To własne dane dokładnego żądania,
bez odczytu obecnego stosu, treści, ponowienia i mowy. Fixture wykonuje
rzeczywiste tta_poll, Escape/invalidate pending, publikację, formatter i
zwolnienie; parser osobno rozróżnia current78 oraz retired40. Nowe czytniki
Retirement zachowują historyczne czytniki 76DA/AFAF.

Następny krok: potwierdzić kontrakt klawiaturowego powrotu MRW oraz sprawdzić
94AD w runtime po kontrolowanej wymianie. Bez kampanii. Pełne operacje
zestawów pozostają za stabilnym powrotem i nie zostały włączone.

Przygotowane, nieużyte skrypty próby 49 mają przypięte 76DA → 94AD,
SizeOfImage 9752576 i hash metadanych 0FE963…08C9. AST trzech skryptów,
przegląd instalatora, jednorazowego startu oraz niezależny przegląd pinów
przeszły. Marker i raport 49 nie istniały podczas przeglądu. Nie wykonano
instalatora ani startu. Odpowiedź użytkownika o zwykłym zamknięciu jest
oczekiwana; następnie konieczna jest nowa jednorazowa zgoda terminalowa,
bez prefix_rule. Użytego startu 48 nie wolno ponawiać.

## Osobna droga klawiaturowa close_window — kontrakt jeszcze niezamknięty

Odczyt istniejących dowodów 20 października nie daje podstawy do korekty
wywołania RootPick. Aktualna geometria i kolejność gałęzi wyjaśniają trafienie
w przycisk lobby. Poniższa droga klawiaturowa jest odrębnym kandydatem;
**nie jest dopuszczona do wywołania ani zaimplementowana**.

Zasób `game_rules.gui:1099–1108` zachowuje dla Close Zestawów odziedziczone
`button_close_alt`. Definicja `main_menu_buttons.gui:1194–1214` deklaruje
`close_window` i `use_global_input_instance=yes`. Główny Close Zasad jawnie
usuwa ten blok w `game_rules.gui:33–39`; nie przenosić kontraktu między oknami.
Deklaracja zasobu nie dowodzi bieżącego przypisania klawisza ani odbiorcy.

Istniejące [instrukcje klawiatury](../build/reports/settings-input-event-bounds-20261003.txt)
(:921–1083, `3135A40:239`) potwierdzają ABI `char(Context*, RawKeyEvent*)`:
DWORD klawisza na +0, modyfikatory SDL na +4 i stan na +8. Down=1 tworzy
GUI event0x16, up event0x17. Tylko down, nieobsłużony przez fokus i dopuszczony
przez `31359D0`, wywołuje `322E3D0(registry, focus, key/mods)`. Nie należy
zastępować tego parą myszy12/13. Receiving `context+4F8` musi pozostać zerowe:
inna gałąź zapisuje przypisanie. `SI_INPUT_ACTIONS_ENABLED=0` pozostaje bez zmian.

Ghidra w istniejącym TEMP (`tooltip-alt-t-key-and-match-20261007.txt:123–202`,
`tooltip-alt-t-map-active-20261008.txt:5–438,736–796`) pokazuje lookup key/mods,
wybór odbiorców w scope fokusu, następnie fallback i dalszą listę odbiorców.
Callback `322D410` odmawia widgetowi z `D8&0xA` i widgetowi poza aktywnym
modalem; dopiero potem wysyła action event0x1C przez `31337A0`.
[ButtonHandleEvent](../build/reports/tool-dialog-ghidra-render-20261001.txt)
(:811–836) oraz [niezależne instrukcje](../build/reports/menu-activation-release-20261001.txt)
(:4–59) potwierdzają obsługę1C przez `3291E20` i listy `328F3F0`. Ta gałąź
nie wykonuje jawnego mouse NativePick/Mode; bezpośrednie wysłanie1C lub Hide
omijałoby nierozpoznany wybór odbiorcy i nie jest proponowaną aktywacją.

Pozostałe luki są konkretne:

- Statyczny selektor `322D530`, używany przez fallback `322DD70`, nie ma
  pełnego raportu w przejrzanych materiałach. To minimalny cel następnej
  celowanej analizy po ustaleniu granic; przy dopuszczeniu niezerowego fokusu
  potrzebne jest także znaczenie scope z `322D870`.
- Świeży wąski odczyt musi powiązać publiczne `close_window`, aktualny klawisz
  i cały zbiór jego kandydatów z jedynym wybranym MRWClose, callbackiem oraz
  tym samym root/context. Sam bucket lub obecność listenera MRW nie wystarcza.
  [Checker Alt+T](../build/reports/tooltip-alt-t-contract-20261008.md) celowo
  zatrzymuje się na konflikcie i nie dowodzi odbiorcy.
- Przyszły aktor wymaga oddzielnego kontraktu HWND, pełnego down/up, świeżego
  źródła i enabled exact Close, niezmienionego resolvera przed dispatch oraz
  jednej akcji bez replay. Obecne odczyty z procesu diagnostycznego nie
  dowodzą tego wątku. Sukces wymaga świeżego CLOSED tego samego MRW, powrotu
  do Zasad i zachowania kraju, reguł, Ironman oraz katalogu zestawów; dispatch
  lub samo Hide nadal nie są ACK.

Nie wykonano nowych wywołań gry, sond, Ghidry ani testów. Statykę i świeży
odczyt rejestru można dokończyć po ponownym otwarciu MRW na nowej DLL;
adresy z sesji48 nie stają się pinami kolejnej sesji. Ta dokumentacja nie
dodaje nowej funkcji do próby użytkownika.
