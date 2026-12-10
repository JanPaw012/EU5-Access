# Przekazanie EU5 Access — tooltipy i Zasady gry, 20 października 2026

**Aktualne ograniczenie użytkownika: tylko zbieranie danych.** Przed kolejnymi
poprawkami przechodzimy do planowania implementacji. Próba17D9: dziecko
Religii nadal timeout; logi sesji50 z15:06:23 UTC potwierdzone przed/po.
CHILD1504/1508 ma66/59 pełnych proofów i342/247 memo hits, sync31/rearm,
WAIT_WITNESS i brak gotowej klatki; POST identity5 nie wskazuje dokładnej
klauzuli odmowy. [Dane i ograniczenia](tooltipy-koszt-i-powroty-20261020.md#runtime-17d9--wyłącznie-zbieranie-danych).
Nie przygotowywać kodu ani nowej DLL na podstawie samej tej obserwacji.
Próba Dyplomacji również timeout. Logi15:10:16 UTC tej samej sesji50:
ROOT3925/3927,120/140 pełnych proofów, PRE0/POST20 = UNSUPPORTED,
WAIT_WITNESS i READ_TIME; dokładna klauzula POST nieznana. Dane w tym samym
raporcie; nie utożsamiać automatycznie z POST identity5 dziecka Religii.
Zestawy: pojedynczy Escape dał „Kontrolka zestawów jest zasłonięta”. Logi
15:12:30 UTC: OPEN24 dispatch, CLOSE25 RootPick trafił inny widget;
native_rejection5/result3, wiek31ms, bez dispatch. Nie jest to timeout ani
odmowa Mode. Trafiony widget nie ma świeżo zmierzonej tożsamości. Dane:
[raport Zestawów](zestawy-admission-20261020.md#próba-17d9--pojedynczy-escape-wyłącznie-dane).
Użytkownik potwierdził następnie awaryjny powrót do Zasad przez pauzę
nawigacji, jeden natywny Escape, wznowienie i Tab. Pojedynczy Escape samych
Zasad dał „Nie potwierdzono możliwości powrotu… Akcja nie została wykonana”.
Logi15:16:44 UTC nie mają nowego requestu; komunikat pochodzi z guardu
kontrolera przed postowaniem, bez Mode i bez samplera popupu. Konkretna
klauzula serial/current_state/environment niezmierzona. Nie ponawiać odmowy
ani nie wdrażać kodu; szczegóły w kontrakcie Anuluj.
Użytkownik potwierdził jedno ostrzeżenie kontrolek mapy przy pierwszym
wejściu do lobby w tej sesji17D9; brak konkretnej klauzuli w zebranym dowodzie.
Bieżący zbiór danych zakończony. Kolejny etap to planowanie implementacji
po przejściu w tryb planowania, zgodnie z poleceniem użytkownika. Bez nowych
prób, kodu lub instalacji przed tym etapem.

**Najświeższy etap: implementacja kosztu odczytu i powrotów, 17D9 zainstalowana.**
[Bieżący raport](tooltipy-koszt-i-powroty-20261020.md) i najwyższy STATUS
zastępują dawną informację o oczekiwaniu na start49. Start49 wykonano
20 października01:00:56 UTC; zużyty. Użytkownik potwierdził utrzymujące się
unstable/timeout tooltipów, niestabilne Escape Zestawów/Zasad i ostrzeżenie mapy.
Nowa DLL 17D9 jest zbudowana (Core Werror, 10 595 PASS), audit PASS432/30.
Zainstalowana20 października05:10 lokalnie: closed/EXE/manifest4/pliki4/backup
PASS. Kopia94AD: `build/inprocess-backups/20261020-051021-424-tooltip-read-cost-07cee31d/`.
Obejmuje koszt odczytu tooltipów, synchronizację PRE/POST, otwarcie Zestawów
po BUSY i zapowiedzi mapy. Powroty są nadal badane; MRK nie znalazł odbiorcy
Escape w GUI registry. MRG z 02:27:58 UTC potwierdził pięć przypisań Escape
w profilu i brak popupu w bieżącym root przy block0. Ghidra skorygowała
hipotezę: context+1D8/BAA150/C323D0 dotyczą tooltipów, nie odbiorców Escape.
Potrzebny jest rzeczywisty rejestr close_window i pełna droga klawiatury;
[Anuluj dialogu](potwierdzenie-anuluj-kontrakt-20261020.md) również nie jest
jeszcze podłączone. MRI20 potwierdził rzeczywisty stos: jeden aktywny kontekst
bez close_window w jego akcjach; właściciel lobby ma zero popupów przy block0.
Nie dowodzi to braku innych dróg Escape ani przyczyny wcześniejszego block1.
17D9 dodaje małą telemetrię właściciela po odmowie obu Mode RulesClose;
bramki i wynik akcji pozostają bez zmian. Brak runtime/NVDA nowego kodu.
Instalator wykonany. Start50 wykonany20 października15:01:15 UTC po osobnej
zgodzie: PID49028/creation134369820776835771, loaded17D9, pliki zgodne.
Start50 zużyty. Odpowiedź użytkownika: dziecko Religii nadal timeout;
potem reader `Read-EU5TooltipReadCostEvidence-20261020.ps1` z metadanymi17D9
i hashem `CD2CF6354BFB4F32C219874D3C3AE12B9F66CCCCDA063A8549C7D85FFE9B62C3`.
Obowiązują osobne zgody na wymianę i każdy start. Pełne operacje zestawów
czekają na potwierdzony powrót. Szczegóły starych wersji poniżej są historyczne.

**Przygotowanie 94AD:**
20 października o 02:59 lokalnie osobna zgoda na wymianę, closed/EXE1.0/C0DB/
manifest4/pliki4/backup PASS. Kopia76DA+manifest:
`build/inprocess-backups/20261020-025948-775-tooltip-sync-scope-de096d5b/`.
Użytkownik wymaga osobnych zgód na instalację i każdy start; reguła w AGENTS.
[94AD](../build/reports/lobby-stabilization-artifact-94AD2D442E31-20261020.md):
Core Werror i 2769 PASS, pięć jawnych zmian względem AFAF. Zachowuje jej
zakres czystego odczytu i sześć pól sync; dodaje nieblokujący progress oraz
pojedynczy wpis retired po utracie biletu UI, bez ponownego otwarcia/mowy.
Escape/invalidate nie udają wyniku publikacji. Brak próby runtime/NVDA.
[Dalszy pomiar MRW](stabilizacja-lobby-tooltipy-20261020.md#kolejność-gałęzi-mrw-i-kandydat-94ad)
wyjaśnia kolejność: lobby slot 2 przed MRW slot 1, bez aktywnego modalu lub
innego przekierowania kontekstu. Nie ma dowodu błędu transformacji; RootPick
nie jest omijany. Badana jest odrębna droga klawiaturowa close_window.
Pełne operacje zestawów nadal wymagają stabilnego powrotu.

**76DA/start48:**
[Artefakt](../build/reports/lobby-stabilization-artifact-76DAAF4D79A8-20261020.md):
Core Werror,9C5844 +PS65 =5909 PASS;415 source hashes/closure194,
niezależny audit PASS. [Kontrakt i ograniczenia](stabilizacja-lobby-tooltipy-20261020.md).
Naprawa jednorazowego PRE append136, serial/valid profili, osobny komunikat
niestabilnej treści oraz diagnostyka Mode117 i popupstage6. Native guardów,
liczby Show/bind/Mode i terminów nie osłabiono. MRW odczyt300ms i Pick
z BFA0 pozostają. Edycja zestawów nadal za stabilnym powrotem.

20 października01:47 lokalnie: closed/EXE1.0/C0DB/manifest4/pliki4/backup
PASS, NOWA jednorazowa zgoda bezprefix i1start48. Kopia6C7C+manifest:
`build/inprocess-backups/20261020-014748-119-lobby-stabilization-97debeb1/`.
[Raport48](../build/reports/lobby-stabilization-start-20261020-48.json):
PID23452/creation134369272711482984, Corebase140714560323584/size9744384,
EXEbase140700125233152/size144310272; freshfiles/modulepre-post PASS.
48 zużyty,47 i wcześniejszych launcherów nie ponawiać. Następny start
wymaga NOWEGO launchera i jednorazowej zgody terminalowej.
NVDA76DA: ROOT Dyplomacji nadalunstable/timeout, dziecko religii timeout.
MRW Close11–18 ma rootPick!=target; reported wyjście po wielu Escape
nie ma MRW dispatch/ACK w logu. RulesClose19 przechodzi Mode i użytkownik
potwierdził zamknięcie. Użytkownik wystawił ponownie MRW do pomiaru RPH20.
Nie ogłaszać body lub własnego MRW powrotu jako potwierdzonych.
Bez kampanii. Poniżej zachowano stan wcześniejszych etapów.

**BFA0 gotowa, niezainstalowana**: [artefakt](../build/reports/preset-return-access-artifact-BFA09C0DB5AE-20261020.md),
Core Werror/2235 PASS. Dokończenie czystego odczytu MRW po BUSY do pierwotnych300ms
oraz numeryczny latch jednego istniejącego root Pick, bez dodatkowych RPM/callów.
Nie uznawać za naprawione natywne zamknięcie.408 hashów przed/po, closure182,
399 pozostałych bazowych C/H/INC bez zmian. Pierwszy Core build odmówił na kolejności
deklaracji; drugi przeszedł po forwarderze. Nie powtarzać testów po docs.

**6C7C zainstalowana, start47 potwierdzony** 19 października,02:59 UTC.
Po zwykłym zamknięciu i nowej zgodzie require_escalated bez prefix_rule:
closed/EXE1.0/C0DB/manifest4/pliki4/backup PASS. Kopia91C9+manifest w
`build/inprocess-backups/20261019-045909-171-preset-diplomacy-access-9fadaf45/`.
[Start47](../build/reports/preset-diplomacy-start-20261019-47.json):
PID13076/creation134368523522028800, Corebase140714754244608/size9732096,
jeden request, bez wejścia/kampanii.47 zużyty, nie używać zapisanej reguły
polecenia ponownie.46 odłożony,43/45 zużyte,44 nie używać. Następny start
wymaga nowego launchera i nowej jednorazowej zgody terminalowej.
20 października użytkownik potwierdził odczyt okna Zestawów. Katalog jest
pusty, więc odczyt nazw nie został sprawdzony. Nie tworzyć zestawu dla testu.
Escape nie zamyka Zestawów: odmowa zasłonięcia lub bieżącego okna.
Odczyt własnego logu 19 października22:23 UTC (20 lokalnie) potwierdził
NOWĄ sesję PID16276/creation134369197415506678, loaded6C7C,
Corebase140714753589248/size9732096; EXEbase140700125233152/size144310272.
EXE/version/manifest4/pliki4/archive/moduły przed i po PASS. Historycznego
PID47 nie używać do sondy. Close token6..20: wszystkie ACT_OCCLUDED=3,
native_rejection5, właściwy thread17676, wiek15–46ms, expired_reason0.
Root Pick nie zwraca exact Close; zwrócony widget i punkt nie są logowane.
ReturnV1 z22:30 UTC (20 lokalnie) dał trzy cykle: jeden NAV_BACK/final2
około4ms oraz dwie odmowy context-update BUSY stage4. Binder/enabled/modal/
surface/path1, Close children0, metadatafinal2;360ms bez tekstu/edytora/
nativecalls/wejścia/target writes. To nie proof historycznego fokusu lub Pick.
Raport i szczegóły: [powrót Zestawów](zasady-zestawy-powrot-20261020.md).
Nie ponawiać zamrożonego readera po zmianach produkcji.
20 października użytkownik potwierdził awaryjne wyjście z Zestawów przez
Ctrl+Shift+F12 → Escape → Ctrl+Shift+F12. Wyjście z samych Zasad nadal
było niestabilne. Nie powtarzać udanego wyjścia awaryjnego; to obecna6C7C,
nie BFA0. Brak nowego pomiaru procesu lub testów po tej ocenie NVDA.
Następny krok: sprawdzić odczyt pozycji Dyplomacji i jeden Alt+T relacji,
bez dziecka, na6C7C przed restartem. Przy odmowie zatrzymać próbę.
Nie przygotowano jeszcze instalatora ani startu48. Przy wymianie pełne
closed/EXE/manifest4/pliki4/backup i NOWY jednorazowy start bez prefix_rule.

[Artefakt](../build/reports/preset-diplomacy-access-artifact-6C7C72DBEB34-20261019.md):
Core Werror/10 suite/6708 PASS,405 source hashes przed/po i niezmieniona
pozostała baza0969. Zawiera odczyt Zestawów (Informacje/Katalog/Powrót),
źródła CUSTOM Dyplomacji i ROOT noAction obu rozpoznanych klas. V45c15/15
members/2próbki/final2 PASS na91C9; body/NVDA nadal wymagają próby6C7C.
Pierwsze dwie próby poprawiły wyłącznie nową fixture (link parsera i overlap
16/8 trigger); finalny przebieg przeszedł. Nie ponawiać testów po docs.
Edycja/zapis Zestawów, child tooltipu i Escape samych Zasad nadal ograniczone.
Installer i starter47 mają pin6C7C, przeszły AST/review i zostały użyte raz.

Poniżej stan przygotowań **sprzed zakończenia wspólnego buildu6C7C**.

Najnowsze steering: użytkownik nie potwierdził zamknięcia i odłożył wymianę.
Przed nią chce wstępną obsługę okna Zestawów, jeśli obecne kontrakty pozwalają,
oraz dostęp do ikon Dyplomacji i ich tooltipów. Dyplomacja jest otwarta do
odczytowego pomiaru. Read-only katalog Zestawów z trzema obszarami i osobnym
Powrotem jest gotowy i po review, jeszcze bez builda. Nie podłączono draftu,
edycji ani zapisu. Testowy guard main współdzieli realną source/RDS fixture.
V45 z 02:11 UTC potwierdził exact sesję45/EXE/manifest4/pliki4/Core przed/po,
dwie spójne próbki i final2: 15 CUSTOM źródeł z dwóch klas non-button.
V45c z02:33 UTC potwierdził15/15 unique membership i indeksy, IO DB/ref130,
dwie próbki/final2 i exact pre/post PASS. V45b miał błąd G VT array w sondzie;
odmówił przed modelami i został zachowany. Ghidra 7/7 ustaliła extractory;
ROOT noAction obu klas jest gotowy po review, ale jeszcze bez kompilacji.
Typed dziecko nadal TEXT-only, BUTTON odłożony. Runtimeprep przygotowuje
integrację osadzonego proofu MPP/TTM; root koordynuje jeden wspólny build.
Bez startu/instalacji. Szczegóły: najwyższy STATUS i nowe raporty z19 października.

**0969 gotowa, niezainstalowana**. [Artefakt i sprawdzenia](../build/reports/tooltip-witness-list-diag-artifact-096985099AF7-20261019.md):
Core Werror, frame360/provider81/schema64 = 505 PASS, źródła przed/po i review
zgodne. Baza917B zachowuje poprawkę osobnych warstw Zestawów; zmieniono tylko
diagnostykę listy tooltipu i jej fixtures/reader. [Kontrakt](tooltipy-lista-witness-diagnostyka-20261019.md).
Ostatnia potwierdzona instalacja nadal 91C9/start45. Użytkownik odłożył
zamknięcie. Skrypty instalacji/start46 są gotową, nieużytą bazą0969; po nowym
buildzie przygotować nowy przypięty artefakt i launcher. Nie używać45 ani
odłożonego44. Każdy kolejny start wymaga nowej jednorazowej zgody bez
prefix_rule, zamkniętej gry oraz świeżego guardu. Nie ponawiać testów po docs.

[Escape z samych Zasad](zasady-escape-mode-20261019.md) nadal nierozwiązany:
oba Mode FALSE, TLS/global/D0 w chwili odmowy nieznane. Nie usuwać Mode.
Child tooltipu nadal LIST_CHANGED przed ready; nowa DLL ma wskazać klauzulę,
nie stanowi jeszcze naprawy. Edycja/zapis zestawów pozostają niepodłączone.
Bez kampanii. Nowy bounded Capstone potwierdził normalny reset cursor/end;
nie jest pomiarem runtime i nie uprawnia do osłabienia guarda.

Poniżej szczegóły stanu **sprzed zakończenia buildu 0969**.

Najnowsza instalacja:91C9/start45. Po „Zamykam” pierwsza próba44 odmówiła
File.Replace(null backup) przed startem; old7D02 zachowane. Poprawiony helper
z jawnymi backupami przeszedł fixture7/0 i review. Druga próba po NOWEJ zgodzie
bez prefix_rule: fullclosed/EXE/version/manifest4/pliki4 guard, kopia do7D02
`build/inprocess-backups/20261019-024253-977-preset-keyboard-81283fef/`, tylko
Core91C9. [Start45](../build/reports/preset-keyboard-surface-start-20261019-45.json)
potwierdzony:PID45604/creation134368441771887268/base140714561568768/size8478720,
EXE1.0/C0DB i manifest4/all4. Zero input/kampanii.45 zużyty;44 nieużyty,
odłożony po zapisaniu allow przezUI mimo braku prefix_rule wwywołaniu.
Użytkownik potwierdził otwarcie dopiero za drugim razem (pierwszyEnter BUSY
aktualizacjaGUI), a jeden Escape odmówił „Nie potwierdzono możliwości wykonania
akcji zestawów zasad”. Wówczas pozostawił okno otwarte, bez ponawiania Escape. V45:
3fullsource/2metadatafinal2, actualsurface0/Closeenabled1/focus118120zero.
Changed32BEB70 ma receiverOTHER i tylko ustawia flagę; edited3163520/editor
nie zamyka backendudraftu. Pre/postexactsession/EXE/manifest4/all4/Core/archive
PASS. Ownlog poEscape kończy się token8/OPEN, bez nowego CLOSEdispatch.
Mapwarning45 ma2epizody stage6popup-proof, nie dowód widocznego popupa;
szczegóły w ownerreportach/API. V45b następnie dał2spójne odmowy/final2:
actual/split agreement1, stage4, context/root zgodne, layer różne. To błędne
utożsamienie warstwy Rules i lobby. Korekta tylko tego warunku+realnej
fixture dwóch poddrzew jest gotowa w917B: Core/source1038/actor118=1156PASS,
before/after identyczne, reviewPASS. V45c poprawionego helpera workspace:
1 pełna para metadanych/final2, actual/split surface1 i dalsze guardy1;
installed runtime helper proof0, nadal91C9. Artefakt917B niezainstalowany.
Użytkownik następnie wrócił do Zasad awaryjnie przez F12pause/Escape/unpause/Tab;
to nie próba poprawionego Escape. Nie powtarzać tej udanej próby.
Próba tooltipu już wykonana:91C9 child nadal unsupported/timeout; pierwszy
TooltipChildEvidenceV45 z exact pre/post PASS zachował witness_result7=
TNF_LIST_CHANGED/stage5LISTS_BEFORE, przed ready/semantyką. Pierwszy child
observedTID13564/13564, drugi0/0. Tnf konkretnej klauzuli jeszcze nie rozdziela;
engine przygotowuje tylko first list_kind/reason/mask bez zmiany guardów.
Fixed runtime/preparation reports45 istnieją — nie ponawiać wrappera.
Escape Zasad nadal wielokrotny: id117 tokens9..18 obaModeFALSE/rejection2,
token19dispatch, bez dedykowanegoACK; TLS/global/D0 niezmierzone. Validation
zapisuje ownerreport i nowy pure schemafixture; runtime przygotowuje bounded
instrukcyjne potwierdzenie resetu cursor/end z istniejącej Ghidry. Nic jeszcze
nie budowano po nowej diagnostyce. Następny krok wyłącznie wSTATUS; bez
restartu/instalacji917B lub kolejnej próby użytkownika. ReaderyV45 mają atomowe
NoClobber+AST/reviewPASS; V43historyczne, V45wyniki zachowaćbezprzebudowy.
Nie uruchamiać staregoV43c po zmianie91C9 (stary surface split).

Poniższa delta opisuje stan przed zakończoną instalacją45.

Najnowsza delta: [DLL91C9](../build/reports/preset-keyboard-surface-artifact-91C925237B4D-20261019.md)
gotowa, niezainstalowana; Core Werror/source943/actor118=1061 PASS,
źródła przed/po zgodne, review PASS. [V43b/V43c i kontrakt klawiatury](zasady-presety-kontrakty-20261018.md#klawiatura-a-hover110--kontrakt-powierzchni)
wyjaśniły dwie blokady: modalvector hidden1/count1 bez presetu oraz błędne
utożsamienie hover context110 z aktywnym oknem. Poprawione pełne źródło
przeszło 3 razy, metadane/final2 2 razy; 91C9 zachowuje świeży modalcontent
i natywne bramki aktora, usuwa tylko lokalny warunek hover MRW. Backend
edycji/zapisu nadal niezamknięty, brak nowej funkcji zapisu do próby.
91C9 zawiera diagnostykę9550 dla fatalnego witness tooltipu i ostrzeżenia mapy,
bez obietnicy ich naprawy. Nadal7D02/start43/piny niżej; użytkownik pozostawił
Zestawy otwarte. Trzy nowe skrypty instalacja/start44/wspólny entrypoint
przygotowane, AST i niezależny review PASS, nieuruchamiane. Następny krok wyłącznie w STATUS:
zwykłe zamknięcie, guard/kopia i świeża jednorazowa zgoda na jeden start44,
bez prefix_rule; potem próba otwarcia/powrotu Zestawów. Bez kampanii.
Poniższe akapity opisują wcześniejsze etapy, a nie bieżącą gotowość.

Najnowszy wynik7D02/start43: dziecko odmawia format/źródło. [V43](tooltipy-witness-i-gotowosc-mapy-20261019.md)
potwierdził Show→fatalnyWAIT_WITNESS6, DONE14/ledger191; fabryka1/12us,
frame_reason4 nadpisany przez cleanup, pierwotna bramka nieznana. Mapwarning
nadal zgłoszony; tree430ms nie jest jego dowodem. Zbudowana9550 ma wyłącznie
diagnostykę fatalnego witness i epizodu Map surface, bezguard/TTL/input/native
changes. CoreWerror/3626PASS; buildschema9, po review osobnyschema15PASS,
oryginalnyJSON/builder zachowane. Dwa review bezpozostałych blockerów.
9550 niezainstalowana, nadal7D02/start43 z pinami niżej. Użytkownik otworzył
Zestawy i pozostawił okno; to jeszcze bezfreshACK/activeMRWproof. Active
metadataV43 zbudowana i zmierzona: coherent0,7odmów106activeMap po partial
shown1/path i1viewBUSY,328ms/7448RPM/91662bytes. Reason5 tylko samplerFALSE,
pełne final2/polaadaptera nieosiągnięte. Activation-only43 freshpre/postPASS:
token23 dispatch bezACK. Wpiaskownicy uprzednio sessionmismatch to brak
wglądu, nie utrata sesji. V43bsplit106 przygotowywany, starepliki/raporty
zachowane; następnykrok tylko wSTATUS.
Edycja/zapis nadal niepodłączone, bezkampanii. Kolejne akapity są historią.

Aktualizacja instalacji: po „Zamykam” pełny guard closed/EXE/version/manifest4/
pliki4 pozwolił zainstalować tylko Core7D02. Kopia doE136 z manifestem:
`build/inprocess-backups/20261019-005412-019/`, hashCore sprawdzony. Nowa
jednorazowa zgoda terminalowa bez prefix_rule uruchomiła start43 i potwierdziła
loaded7D02; PID33608/creation134368397705827362/base140714601480192/size8470528.
Launcher43 zużyty, readery pinned41 historyczne. Aktualne piny i jeden
następny krok w STATUS: dziecko tooltipu po wyborze Anglii, bez kampanii.
Brak nowego potwierdzenia NVDA/body; edycja zestawów nadal niepodłączona.

Najnowsza delta: [Enter panelu](zasady-panel-enter-20261019.md) oraz
[ukryta stopka i audyt edycji](zasady-presety-kontrakty-20261018.md).
E136/start41: trudność działa, Ironman działa z nieprzewidywalnym Enterem,
zestawy odmówiły przed nowym tokenem. Nie ponawiać tych prób na starej DLL.
V41b potwierdziło closedFooter8; wariant ma3pełne źródła/final2, bez akcji.
Wspólna7D02 łączy memoAE34, pin15s przed RPC i jawne odmowy Entera oraz
closedFooter8 tylko pod shown0/root18; CoreWerror/5suites4237PASS/reviewOK.
Niezainstalowana, nadalE136; AE34/42 superseded, installer7D02 i launcher43
gotowe/nieużyte. Start43 zawsze nowa jednorazowa zgoda bez prefix_rule.
Edycja niepodłączona: brak include/call edytora, aktor tylkoOPEN/CLOSE,
ACK nie nadaje się do mutacji. Nowa Ghidra/instrukcje ustaliły E72A70:16hex,
callee8,receiver148/signed10,payload18; runtime pól i aktywnego widoku brak.
Nie podłączać samego notify/settera lub bezpośredniego modelu. Jeden
następny krok w STATUS: zamknięcie/guard/kopia/instalacja7D02; bez kampanii,
nazwy, zapisu, resetu i automatycznych sekwencji otwierania.

Poprzednia delta: [wynik MapSource wewnątrz boundary](tooltipy-dziecko-wynik-w-zakresie-20261018.md).
E136/start41: dziecko nadaltimeout2421ms, boundary11/1.739s; log podczasbusy,
providerNULL i stare profile source/actor nie są terminalnym phase/czasem
dziecka. Użytkownik potwierdził naE136 otwarcie i wykonywanie/potwierdzanie
zmian trudności; nie powtarzać. AE34 gotowa: exactTLS/RDS/epoch + scope-local
memo pełnego frozen MapSource;2samples/final2/native/TTL bez zmian. Expected
key tylko adapterorigin/pins, odrębne body/ancestor proofy dalej działają.
CoreWerror/3suites1997 PASS i review bez blockerów;10calls→1fullsnapshot
w fixture, bez claimu runtimebody/szybkości. AE34 niezainstalowana, nadal
E136/start41. InstallerAE34/launcher42 nieużyte; następny krok wyłącznie
w STATUS. Użytkownik odłożył zamknięcie, by sprawdzić pozostałe funkcje
E136: teraz oczekiwana odwracalna próba Ironmana, potem osobno minimalne
otwarcie/powrót zestawów. Nie wyświetlać zgody terminalowej podczas próby
potwierdzenia15s. Bez zapisu/resetu/kampanii; AE34 nadal niezainstalowana.

Poprzednia delta: [bramka Entera Zasad](zasady-enter-bramka-20261018.md).
Na ECFF otwarcie/powrót potwierdzone, zmiana wariantu nie. Świeży log bez118;
RPM39: frame/updateBUSY i jeden spójny binderPrev/Next/final2, bez dowodu
historycznej odmowy. E136 łączy08F8 z bounded purepoll10ms/300ms oraz
brakiem skip po unavailable notice w ownedRules/mode0,12; numeric input
snapshot. TTL i native gates/no replay bez zmian. Core Werror/3suites2880
PASS, źródła przed/po identyczne, review bez blockerów. Po „Zamykam” świeży
closed/EXE/version/manifest4/all4 guard pozwolił zainstalować E136, tylko
Core. Kopia doECFF z manifestem w20261018-232954-685. Nowa jednorazowa zgoda
bez prefix_rule uruchomiła start41/PID38388/creation134368328510748134;
loadedE136 base140714750050304/size8466432 i EXE/manifest4/pliki4 zgodne.
Launcher41 zużyty,08F8/40 superseded. Pinned39 readery są historyczne.
Jeden aktualny następny krok w STATUS: próba dziecka Alt+T→Tab→Enter. Nie
powtarzać potwierdzonych prób ani uruchamiać kampanii. Możliwy krótki
komunikat kontrolek po Escape pozostaje zgłoszeniem, nie usuniętą usterką.

Poprzednia delta: [timeout dziecka w BIND](tooltipy-dziecko-timeout-bind-20261018.md).
Użytkownik na ECFF/start39 potwierdził Listę→zakładki, rodzica Alt+T
i powrót Escape. Dziecko daje timeout przed REGISTER/Show, nie w publikacji.
Gotowa08F8 dodaje pure boundary/MAP token/final2 i guard po finalizacji;
native poza scope, TTL bez zmian. Core Werror/sześć suites3074/schema24
PASS, review bez blockerów.08F8 niezainstalowana; nadal ECFF/start39/PID41724.
Installer08F8/launcher40 nieużyte. Otwarcie Zasad na ECFF potwierdzone;
przed wymianą oczekiwana próba zmiany i przywrócenia trudności gracza,
bieżący krok w STATUS. Nie powtarzać udanych prób tooltipów.

Poprzednia delta: poprawka CLOSED ACK w [raporcie oferty Alt+T](tooltipy-brak-oferty-20261018.md).
Użytkownik na6ABA po wyborze Anglii utknął w lokalnej Liście. Select13 i Close7
potwierdzone logiem; brak ACK, potem stage1. V38/session38/EXE/manifest4/pliki4/
loaded6ABA zgodne przed/po:3/3 CLOSED/Varsfalse/strict1, headerflags4028,
pełny source1714/selected unique/member current/final2, bez calls/input.
Przyczyną jest wymaganie dawnego OPEN headera przy potwierdzaniu CLOSED.
ECFF rozdziela fizyczny ACK i pełny nowy source;
AlreadyClosed lokalnie, bez toggle/replay. Core Werror/siedem suites/4715
checks PASS, review bez blockerów. Po zwykłym zamknięciu i świeżym pełnym
guardzie ECFF zainstalowany; kopia do6ABA w20261018-221350-836. Nowa
jednorazowa zgoda bez prefix_rule uruchomiła start39, PID41724/
creation134368291466873127; załadowany ECFF potwierdzony. Launcher39
zużyty; aktualne piny i raport w najwyższym STATUS. Użytkownik potwierdził
Lista→wybór Anglii→Tab do zakładek oraz otwarcie rodzica przez Alt+T na
Religii podstawowej; tych prób nie powtarzać. Dziecko Tab→Enter na nazwie
religii dało timeout. Panel ma pozostać; następny krok to świeży pinned39
odczyt własnych logów i rozdzielenie etapu odmowy, bez kolejnego Entera.

Poprzednia delta: [brak oferty Alt+T](tooltipy-brak-oferty-20261018.md).
GUI4 sesji37/AEFF: trzy spójne rundy/final2, widoczna natywna Lista z typed
popupem wiersza, strict0/READ1, binding FREE; focus/receiving zerowe.
Jawny exit Listy przez pełny toggle/ACK i poprawka idle BUSY/kierunku
są zbudowane w6ABA; globalny strict tooltipów bez rozszerzenia. Odczyt
Zasad/Enter potwierdzony na AEFF, wariant nie zmienił wartości. HeaderV2
potwierdził poprawiony czysty parser władcy (lastname), etykieta+N obecna;
bez NVDA.6ABA po pełnym guardzie zainstalowany, kopia doAEFF i świeżo
zatwierdzony start38 opisane w STATUS.14suites/10954checks PASS, review bez
blockerów. Oczekiwana próba samego Tab z Listy, potem osobno Alt+T.
Aktualny build/pomiar i jeden następny krok wyłącznie w najwyższym STATUS.

Poprzednia delta: [wybór kraju i puste Zasady](wybor-kraju-i-puste-zasady-20261018.md).
Wspólny AEFF zawiera guarded Clear jedynego rozpoznanego popupu przed
całkowicie świeżą strict selekcją oraz pusty pin i opening-only NativePick
Zasad. Zachowuje wcześniejsze sortowanie/mowę. Core/surface728/Select254/
navigation1208/Rules174/readscope64 PASS; native skutek i NVDA do próby.
AEFF zainstalowany po pełnym guardzie i kopii do EFE6; nowy zatwierdzony
jednorazowo start37 potwierdził załadowaną DLL. Aktualny proces, kopię,
instalację i następny krok prowadzi najwyższy STATUS. Użytkownik potwierdził
wybór kraju na AEFF; obecnie oczekiwana próba tooltipu religii i powrotu,
bez powtarzania udanej selekcji.

Wcześniejsza delta: [odmowa sortowania przy popupie wiersza](sortowanie-podpowiedz-wiersza-20261018.md).
RPM EFE6 strict0/READ1 trzy razy/final2. Gotowy A42E ma osobny precondition
MLS przed pełnym NativePick/blocked/mode/repeat/eventem; bez dismiss lub
zmiany Select/global strict. Zawiera mowę72E8; Core/surface635/actor90/
readscope64/nav1002 PASS, jeszcze niezainstalowany. Użytkownik chce dalszych
prób przed wymianą. Wybór kraju na EFE6 także odmówił przed postem; to osobny
mechanizm. Aktualna próba i jeden następny krok wyłącznie w STATUS.

Wcześniejsza delta: na EFE6 użytkownik potwierdził odczyt kluczy/grup i poprawne
zastosowanie filtra. Gotowy72E8 ogranicza [powtarzanie mowy](sortowanie-filtry-odczyt-busy-20261018.md#ocena-nvda-i-poprawka-mowy72e8):
przygotowanie raz na begin, odmowa Map po ciągłych500ms i rearm po stabilnych
500ms. Input blokowany od pierwszej odmowy; proof/aktor/Enter bez zmian.
Core Werror/Sort604/Map588/navigation1002 PASS, review bez blockerów.
Niepewne niewielkie spowolnienie filtra nie jest jeszcze zmierzone.
Instalacja i jeden następny krok w STATUS; nie powtarzać udanej próby projekcji.

Wcześniejsza delta: [odmowy sortowania i filtra](sortowanie-filtry-odczyt-busy-20261018.md).
Użytkownik potwierdził odczyt Listy na7F9E, lecz klucze często odmawiają,
a filtr udostępnił tylko Wszystkie kraje. Odczytowy katalog1714/22 grupy
przeszedł z88 BUSY; gotowy EFE6 zachowuje czysty zamiar i postęp pod
pierwotnymi terminami. Core/kontroler560 PASS, strict akcje bez replay.
Instalacja, dokładne sprawdzenia i jeden następny krok w STATUS.

Wcześniejsza delta: [podpowiedź wiersza blokująca Listę](lista-krajow-podpowiedz-blokujaca-20261018.md).
Wąski READ oddzielony od strict akcji; V3 w odmowie5860 potwierdził dwa razy
READ1/strict0. Gotowy7F9E po kontroli zamknięcia/EXE/manifest4 zainstalowany,
kopia do5860 w20261018-035514-837. Core i celowane fixtures PASS. Użytkownik
potwierdził na7F9E odczyt nazw i pozycji Listy; odmowa filtra opisana wyżej.
Aktualny start i następny krok wyłącznie w STATUS.

Aktualny zakres obejmuje [płaską listę i sortowanie](plaska-lista-krajow-20261018.md),
[aktywne ustawienia Zasad](zasady-aktywne-ustawienia-kontrakty-20261018.md)
oraz [minimalne otwarcie i powrót zestawów](zasady-presety-kontrakty-20261018.md).
Zachować też poprawki rodzica CHILD i pierwszego czystego klawisza BUSY.
Artefakt, instalację, aktualne wyniki i jeden następny krok podaje najwyższy
STATUS; stare1E9D/710 nie zawierają rozszerzonego zlecenia.

Użytkownik następnie odroczył też843B i zlecił lokalne filtry geograficznych
podgrup drzewa. Gotowy5860 zainstalowany po zwykłym zamknięciu oraz pełnej
kontroli EXE/manifest4; rollback do D0C4 w20261018-025836-449. Domyślne ALL
bez geografii, przygotowanie dopiero po Tab do Filtrów; natywne indeksy
i kolejność zachowane. Core Werror/filter210/UI76/Sort308/Map545/nav1002 PASS,
NVDA jeszcze do próby. Aktualny start/PID i krok wyłącznie w STATUS.

Płaski widok jest domyślny, nazwy partiami16, sortowanie przez pięć natywnych
przycisków i sześć rzeczywistych definicji; drzewo pozostaje do porównania.
Zmiany wariantów, Ironman i reset mają drugie potwierdzenie; nazwa/zapis/
usunięcie i wybór presetu nie są jeszcze gotowe. Observer z DLC ma osobną
niepodłączoną gałąź potwierdzenia. Wyszukiwarka i pozostałe wizualne kontrolki
są odłożone; kampanii ani Graj nie testować.

Ostatnie odczyty18 października: PID38748/creation134367496735580201,
EXE/manifest4/załadowany D0C4 zgodne przed/po. Użytkownik wrócił z Zasad;
RPM potwierdził widoczną listę1714 krajów. Timing źródła51–60 ms vs13–15 ms
w analogii RDS, bez nazw/getterów/NVDA; nie jest porównaniem z całym drzewem.
V6 metadanych ukrytego edytora final2: maximum240, validatorNULL, odrębne
changed/edited bez poznanego layoutu callbacków. Nie daje aktywnego modala.
Klawisze i granice przygotowania są w uzgodnieniach obsługi.

## Wcześniejsze etapy — dane historyczne

Historyczne wstrzymanie15 października: [dwie awarie wyboru państwa](awarie-wyboru-kraju-pamiec-20261015.md).
Windows potwierdził wyczerpanie commit w obu próbach; SteelSeriesCaptureSvc.exe
86–87 GiB, EU5 8,6–9,7 GiB. Po awariach zeroEU5, SteelSeries nadal87 GiB.
D0C4 pozostał zainstalowany; asystent nie startował gry ani nie kończył procesów.
Użytkownik zakończył proces Moments; GG potrzebne do słuchawek. Bieżący odczyt
potwierdził brak CaptureSvc, wolny RAM17 GiB oraz działające Engine/Sonar.
Trwałe wyłączenie Moments do wykonania w osobnym menu „Turn off Moments”
według dokumentacji producenta; asystent nie zmieniał ustawień. Krok w STATUS.

Najnowsza delta15 października: [wszystkie zakładki i dodatkowy panel Zasad](zasady-gry-wszystkie-zakladki-i-panel-20261015.md).
Użytkownik odroczył wymianę85E7; zlecił oba zakresy, w tym Ironman/zestawy.
GotowyD0C4 zawiera też przodków512 i oczekiwanie300 ms opisane w
[poprzednim raporcie](tooltipy-przodkowie-i-odczyt-zasad-20261015.md).
Runtime32092 na F9F9: komplet14 Historycznych, panel6/presets0/index-1,
bez native calls i nazw zestawów w logach. Core Werror/panel39/controller883/
actor88/nav822 PASS; wcześniejsze engine519/frame91 bez zmian.
D0C4 zainstalowany po świeżej kontroli zamknięcia/EXE/manifestu4;
kopia do F9F9: build/inprocess-backups/20261015-024429-925/.
Start31 wykorzystany po nowej jednorazowej zgodzie; załadowany D0C4
potwierdzony w PID34280/creation134365674163241299. Bieżąca sesja,
zamknięcie i jeden następny krok wyłącznie w STATUS. Body/powrót tooltipu
i nowa obsługa/NVDA do próby. Nie ponawiać Alt+T w kwarantannie F9F9.

Najnowszy wynik: [własny prefab dziecka](tooltipy-dziecko-wlasna-warstwa-20261014.md).
Na E64C użytkownik potwierdził widok tekstu i odnośnika „Prawosławie”;
dziecko zamknęło panel. RPM11988/Ghidra/instrukcje wskazują własne dopisanie
layer jako przyczynę fałszywej utraty źródła i kwarantanny. Gotowy20CB,
Core Werror/map_layer72/engine501/navigation816 PASS, jeszcze niezainstalowany.
Użytkownik odroczył wymianę: najpierw próba Zasad na E64C. Następny krok
wyłącznie w najwyższym STATUS; nie ponawiać Alt+T w tej kwarantannie.

Jeszcze nowsze zlecenie przed wymianą: [przygotowanie liczników Podsumowania](podsumowanie-szybsze-przygotowanie-licznikow-20261014.md).
Odczytowy katalog341→17 ms, pełna kontrola wpisu167→8 ms;16/16 current,
bez getterów w sondzie i bez zmiany ABI/limitu pracy HWND. Wspólny CoreE64C
zawiera wszystkie poniższe poprawki, jeszcze niezainstalowany. Użytkownik
odroczył zamknięcie na rzecz tej optymalizacji. Stan i następny krok w STATUS.

Najnowsze zlecenie przed wymianą: [szybszy odczyt zakładek kraju](zakladki-kraju-szybszy-odczyt-20261014.md).
Jedna porównawcza próba rzeczywistego Podsumowania dała321→37 ms dla dokumentu,
150→9 ms dla pozycji i134→8 ms dla podpisu, identyczne bajty wyników.
Wspólny CoreC167 zawiera także niżej opisane poprawkiA9DC; jeszcze niezainstalowany.
Klawisze bez zmian, konieczna ocena NVDA po instalacji; użytkownik nie potwierdził
zamknięcia w odpowiedzi na wcześniejsze pytanie, lecz zlecił tę optymalizację.
Bieżący stan instalacji i jeden następny krok wyłącznie w STATUS.

Najnowsza delta: [tekst elementu i zajęte GUI reguł](tooltipy-tekst-elementu-i-zasady-busy-20261014.md).
Użytkownik na7FC2: tooltip odmówił formatu, powtarzanie mowy Zasad ustało,
opis odczytany, potem lista utraciła odczyt. Przygotowane wspólne poprawki
w CoreA9DC jeszcze niezainstalowane. Bieżący następny krok wyłącznie w STATUS.

Nowszy wynik14 października: użytkownik potwierdził wejście/powrót Zasad
naF853 i zlecił [odczyt oraz zmianę reguł](zasady-gry-odczyt-i-zmiana-20261014.md).
Gotowy wspólny Core7FC2 zawiera tę obsługę, poprawkę powtarzanej mowy oraz
[kosztu tooltipów](../build/reports/tooltip-map-source-contract-20261014.md).
Build i celowane tests PASS; zainstalowany i załadowany w nowym starcie28,
z kopią doF853. Nowa obsługa/NVDA niepotwierdzone.
Zakres i ograniczenia nowej funkcji w raporcie; bieżący jeden następny krok,
stan zamknięcia/instalacji i zgody wyłącznie w najwyższym STATUS.

Aktualizacja14 października: użytkownik zlecił przygotowanie bezpiecznego
przejścia do panelu po wyborze państwa przed instalacją poprawki tooltipów.
Powstało osobne wejście [Zasady gry](zasady-gry-punkt-wejscia-20261014.md),
z Enter/Escape jako powrotem; bez odczytu i edycji reguł oraz bez kampanii.
CoreF853 zawiera tę funkcję oraz niezainstalowane wcześniej poprawki971A/B626;
został zainstalowany i załadowany w nowym starcie27, z kopią doFEC5.
Build i celowane fixtures przeszły; panel zasad i nowe tooltipy wymagają
próby runtime/NVDA. Bieżącą instalację, sesję i następny krok podaje wyłącznie
najwyższy STATUS; opisy instalacji/PID poniżej są historyczne.
Użytkownik chce testować najpierw tooltipy, dopiero potem Zasady gry.

Projekt: `%USERPROFILE%\Documents\Codex\EU5 Access`.
Użytkownik zlecił dostępność tooltipów przed rozpoczęciem kampanii.
Bieżący wynik próby i jeden następny krok opisują najwyższy STATUS oraz
[panel i silnik](tooltipy-panel-i-silnik-20261008.md). Nie powtarzać
historycznych prób, startów ani adresów bez świeżej kontroli.

## Co przeczytać

1. [AGENTS](../AGENTS.md) i najwyższą sekcję [STATUS](../STATUS.md).
2. [Tooltipy — punkt startowy](tooltipy-punkt-startowy-20261007.md).
3. [Ustawienia i podpowiedź](ustawienia-podpowiedz-20261007.md): Ghidra, pomiar otwartej podpowiedzi i próba odwrotna.
4. [Indeks API](api-index.md), sekcje Tooltipy, Fundament i Ustawienia; [uzgodnienia](uzgodnienia-obslugi.md).
5. Dla podpowiedzi mapy: [Podsumowanie](podsumowanie-kategorie-kontrakt-20261004.md), [Zawartość](zawartosc-kategorie-kontrakt-20261004.md), [semantyka pól kraju](panel-kraju-semantyka-pol-20261004.md). Pozostałe raporty dobierać z [katalogu](README.md), nie czytać całej historii.

## Bieżąca instalacja i wycofanie

- Ostatnia instalacja: `build/EU5AccessCore.tooltip-hwnd-ui-FEC54F7C49BC.dll`, SHA256 `FEC54F7C49BC852E0F35C33B681BA55BA4522E0B2ECBA5C06F45D15950942866`; PDB obok. Core Werror/hwnd_ui410/controller391/navigation795 PASS. [Cała operacja panelu na HWND](../build/reports/tooltip-hwnd-ui-contract-20261009.md) łączy proof/use, trzyma UI do drain, ma Speech PIN i deferred child/return. Użytkownik potwierdził tooltipy Grafiki; log13084 ma dwa udane otwarcia i zamknięcia, links0. Rzeczywiste dziecko niepotwierdzone.
- Gotowa, niezainstalowana poprawka [źródła przypisań](../build/reports/tooltip-input-source-contract-20261009.md): `build/EU5AccessCore.tooltip-input-source-B62696B85113.dll`, SHA256 `B62696B851133457BAD146C728735D91FD7A54978A1703D6AE75E522CE7D0BF3`. Core Werror/settings_source645 PASS; nowa sonda w13084 potwierdziła oba sloty i puste własne źródła. Użytkownik odłożył instalację: najpierw tooltipy ekranu wyboru państwa na FEC5. Nie zakładać zamknięcia gry.
- Nowsza gotowa, niezainstalowana DLL: `build/EU5AccessCore.tooltip-lobby-971A2C41FAE4.dll`, SHA256 `971A2C41FAE43E8179690E200D6913472C0AA2A079A0BEA03E6D9F4D22F8F322`. Zawiera B626 i osobny thread-owner lobby używany przez aktora oraz odczyt panelu. Core Werror/lobby_thread_owner100/navigation816 PASS. [Kontrakt lobby](../build/reports/tooltip_engine_lobby-thread-contract-20261009.md). Oczekiwanie na zwykłe zamknięcie EU5 przed instalacją do próby wyboru państwa.
- [Manifest](../build/inprocess-install.json): Active, cztery własne pliki. Proxy/Controller/licencja bez zmian. Kopia do Core0FE2: `build/inprocess-backups/20261009-001601-557/`.
- EXE: `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`; przy instalacji i pomiarze8 października sprawdzono SHA256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Przed kolejną zmianą sprawdzić ponownie.
- Zakończony start23/Core3F32: PID1448, creation134359679650978948. Pięć żądań ma native COMPLETE/OK, dokumenty32/2/100 lub254; UIpresentation6/STALE, użytkownik potwierdził zmianę źródła. Te piny są historyczne.
- Historyczne sesje55932/Core5D03 i35096/Core0FE2 pobierały dokumenty, ale publikacja kończyła TIMEOUT. W35096 ostatni HWND CURRENT/stage6 przechodził w worker UI BUSY15/15 lub16/16; log nie rozdziela podgałęzi receipt. Obie gry zwyczajnie zamknięte. Start26 po nowej jednorazowej zgodzie:8 października22:19:03UTC; PID13084/creation134359715454095611, proces od22:19:05UTC. Świeży odczyt potwierdził załadowany CoreFEC5/EXE/manifest. Launcher/marker26 i wcześniejsze wykorzystane; następny start27 wymaga nowego launchera i nowej jednorazowej zgody.

**Każdy start EU5 przez asystenta: nowa jednorazowa zgoda terminalowa
`require_escalated`, bez `prefix_rule` lub trwałej reguły allow.**
Wymiana własnych DLL: sprawdzona zamknięta gra, dokładny EXE, manifest
czterech plików i kopia do wycofania. Nie zabijać gry. Stały pomocnik
wykluczony; ograniczona diagnostyka dopuszczona.
Zgody terminalowe pojedynczo, dopiero po reakcji na poprzednią: NVDA może
zatrzymać fokus, a Escape odblokowujący fokus może odrzucić kolejną zgodę.

## Potwierdzone funkcje i istotne ograniczenia

- Menu/tester OK, Twórcy/Wstecz, Osiągnięcia jako drzewo, kopiowanie wersji/sumy, formularze konta/profilu, Ustawienia w trzech obszarach oraz puste Wczytaj grę mają datowane próby użytkownika w STATUS/raportach.
- Powitanie/rekomendacje, mapa wyboru kraju, drzewo kontynentów/subkontynentów/krajów, wybór kraju, cztery obszary Tab/Shift+Tab, treści zakładek, liczniki Podsumowania i kategorie Zawartości działają. Użytkownik potwierdził również naprawione nazwy wpisów. Kampania nie jest udostępniona.
- Mody i DLC: cztery obszary, wybór/tworzenie zestawu, przełączanie DLC, dwie listy modów (wybrane w kolejności wczytywania/dostępne), dodawanie/usuwanie, Zapisz, ostrzeżenie i menu przejściowe potwierdzone. Zmiana kolejności modów, zmiana nazwy/usunięcie zestawu nie są zlecone.
- Apply potrafi przeładowywać długo; menu przejściowe działa. W PID50060 końcowa zgodność składu nie została potwierdzona. Późniejszy read-only PID19360 wykazał selected=active14, trzy mody w tej samej kolejności i zgodne stany trzech widocznych DLC. Jeden dodatkowy enabled klucz backendu i źródło problemów+80 nadal niewyjaśnione; dawny prywatny pin utracony. [Raport](mody-dlc-biezaca-zgodnosc-20261007.md). Nie ponawiać Apply dla sprawdzenia ani deklarować pełnej kompatybilności.
- Wyjątek Ustawień rozpoznaje pojedynczą podpowiedź własnego ustawienia, aby nie blokowała nawigacji. Naprawa grafu z Core4913 ma test646 PASS i potwierdzenie użytkownika Góra/Dół/Tab. Panel Alt+T ma parser, dwie listy i stos16 warstw; tooltipy Grafiki działają według użytkownika na FEC5 i numeric log pokazuje open/close. Źródła przypisań wymagają gotowej niezainstalowanej B626. Dzieci i inne ekrany pozostają do próby; nie deklarować obsługi wszystkich typów.
- CMM/Faster Universalis: tylko [analiza](ustawienia-modow-cmm-20261007.md). Domyślne M, menu pauzy/pasek akcji; autor i skrypty przewidują odczyt także w lobby bez kraju gracza. Własne wejście/odczyt niewdrożone. Użytkownik odłożył ten etap przed rozgrywką; teraz priorytetem są tooltipy.

## Jak kontynuować tooltipy

Użytkownik chce najpierw tooltipy ekranu wyboru państwa. Pytanie dotyczyło
Podsumowanie → Religia podstawowa → Alt+T. W trakcie wykryto jednak blokadę
statyczną: ttm/ng_lobby wymagają idler62DBCF0, naturalny Tto wyłącznie62BD958.
Powiedziano użytkownikowi, że Alt+T nie jest potrzebne; wystarczy pozostawić
otwarty wybór kraju. Zakończono Ghidrę dokładnego EXE w istniejącym TEMP;
EC2720/EC2750 warunkowo dochodzą do DC9980→313AB50, taski mają primary policy.
Świeży read-only13084 potwierdził dwie zgodne próbki lobby/TLS/primary HWND;
sam odczyt tożsamości nie dowodzi ramki lub widoczności. Gotowy Core971A
przeszedł testy100/816; poproszono o zamknięcie do instalacji. Nie powtarzać
udanej Grafiki lub niezmienionej odmowy. Nie rozpoczynać kampanii.
Użytkownik zgłosił timeout „Religii podstawowej” na FEC5; ponowny log13084
nie ma nowego rekordu (tylko6 poprzednich z FrontEnd), więc faza timeoutu
nieustalona. Zapytał o niepewne miejsca, bez potwierdzenia zamknięcia.
Nie instalować ani nie uruchamiać gry na podstawie samego pytania.
Naturalny provider i reader pobierają dokumenty; rozdzielono CURRENT/BUSY/
CHANGED i zachowano terminalny wynik bez ponownego poll. BUSY nie uprawnia
do starej mowy lub akcji. Cała operacja UI naturalnego dokumentu działa na
HWND, bez race do worker receipt. Timeout500/pozostały publicationTTL2500
nie zwalnia UI/source/reader/Speech do callback0. Worker nie czyta nawet
last/pending do drain. Child dispatch i powrót dopiero po drain na workerze.
Nie wydłużać TTL ani ponawiać bind/Show/native aktora. Szczegóły i ograniczenia
RPC w nowym kontrakcie; fixtures nie są odsłuchem NVDA.

Naturalny provider/read/nested kontrakty w indeksie API zastępują dawną
ręczną trasę poniżej. Poniższa diagnoza stanowi historię przed Core3F32.

## Historia ręcznej trasy

Core82C8 zawiera [wspólny model roota](../build/reports/tooltip_engine_root-model-contract-20261008.md)
oraz [rozpoznany captured callback TEXT](../build/reports/tooltip_engine_captured-visibility-contract-20261008.md).
Root zachowuje oryginalny definition cache i ma 256 trwałych slotów właścicieli,
oddzielnych od 8 slotów typed cache; nie ustawiać `actual_text`, aby obejść
proof roota. Captured callback wymaga dynamicznego borrowed self, pełnego
resolvera F8/parent, własnego ukrytego TEXT leaf i nieaktywnego indeksu
canvasu. Własne PROPERTY381 na tym TEXT odmawia przed dispatch; 101=0 zachowuje
rozpoznaną trasę no-op. Nie ma surowych zapisów 101/flag ani Show roota.
Pełna świeżość/ukrycie ponawiane są po preflight bezpośrednio przed
dispatch i flush, a gotowy dokument ponawia proof callbacka/modelu.

Core Werror i [silnik 301/301 PASS](../build/reports/tooltip-engine-root-captured-selftest-20261008.txt).
Nowe fixtures obejmują dynamiczny type77, foreign/duplicate/override,
request i DocCurrent, granicę 256 oraz utratę świeżości podczas preflight
z pełnym cleanup. Nawigacja646 i transport223 są wcześniejszymi PASS;
nie utożsamiać ich z udanym otwarciem panelu.

W PID47220 użytkownik po Alt+T usłyszał odmowę nieobsługiwanego formatu
lub źródła. [Dwie próby](../build/reports/tooltip-runtime-requests-47220-134359501189167161.txt):
COMPLETE/UNCONFIRMED, stage280, expression_calls=0, environment_reason=0,
source_failure=0, bez dokumentu. To ówczesna odmowa bramki przed fabryką
modelu, nie potwierdzona utrata źródła ani timeout.
[Sonda RootGate](../build/reports/tooltip-root-gate-47220-20261008.txt):
148 odczytów/1180 B, dwa zgodne snapshoty; nagłówki modeli, idle i brak
UIAction poprawne. ExtraTooltipInfo208 pozostaje tag0/final0/null.
Widget filter index1 ma VT6563ED0 i funkcję 328D870, nieznane ówczesnemu
preflight. [RootFilterMember](../build/reports/tooltip-root-filter-member-47220-20261008.txt)
potwierdza pierwszy filtr3286BF0 jako bezpośredniego własnego potomka:
180 odczytów/1468 B, dwa zgodne snapshoty. Ghidra obu filtrów complete=true
i niezależne instrukcje potwierdzają dla helpera328D870 event4 no-op.
[Minimalna delta](../build/reports/tooltip_engine_root-event4-contract-20261008.md)
akceptuje tylko exact VT/fn przy geometryFALSE; inne guardy zachowane.
Sonda po aktorze nie dowodzi jego stanów chwilowych.

Delta event4 przeszła Core Werror i [silnik313/313](../build/reports/tooltip-engine-event4-selftest-20261008.txt).
DLL/PDB `build/EU5AccessCore.tooltip-event4-3C1AB936625E` zachowano,
zainstalowano z kopią do82C8 i uruchomiono po nowej zgodzie (start21).
Odebrana próba użytkownika w Ustawieniach nadal daje odmowę.
[Siedem żądań PID53916](../build/reports/tooltip-runtime-requests-53916-134359532571822597.txt):
COMPLETE/UNCONFIRMED; pierwsze dla każdego z dwóch źródeł stage280/expr0,
pięć późniejszych stage275/expr5. Env0/source_failure0, bez timeoutu
i dokumentu. Panel, odczyt/Escape i dzieci nadal niepotwierdzone.

**Następny krok:** domknąć fazową trasę Show → naturalny GUI update → Hide
→ odczyt, z rzeczywistym completion proof. Nie ponawiać Alt+T ani obiecywać
otwarcia panelu: wyjątek ukrytego Box nie obejmuje zagnieżdżonych Layout.
Pełne metadane widoczności191/33 TEXT/17 listenerów były stabilne w dwóch
próbkach; layout counters w dwóch innych pomiarach zmieniały się i zostały
odrzucone. [Show/full update/Hide](../build/reports/tooltip_engine_native-open-contract-20261008.md)
pozostaje niewłączoną alternatywą. NativeHide może defer effective8 przez
canvas31B2DF0; to możliwa przyczyna pierwszej381, bez actorowego snapshotu
bitów. Stemple2C4/2C6 są zapisywane przed dispatch/rekursją, a4C4 na
początku update; nie przedstawiać ich samych jako ukończenia treści.
Najnowszy wynik sprawdzić
w [STATUS](../STATUS.md); nie używać narzędzia z przypiętym historycznym
PID w nowej sesji. Starsza diagnoza timeoutu/pustego tekstu jest w
[raporcie](../build/reports/tooltip-timeout-diagnosis-20261008.md), a naprawa
nawigacji Ustawień w [kontrakcie i teście646](../build/reports/frontend-settings-recovery-regression-20261008.md).

Silnik [odświeża cztery listy właściwości](../build/reports/tooltip_engine_refresh-contract-20261008.md)
i rozdziela widget/teksturę/modyfikator dla PROPERTY306. Dzieci korzystają z buildera
C35DC0 na prywatnym manager-view/cache i fabryki ExtraTooltipInfo C348E0.
Nie dodawać getterów body dla każdego typu ani 1F4BB10 (może Show).
DATA/UIAction/tag3/wiele sekcji, nieznane callbacki/filtry i cursor listener
odmawiają; zmiana Progress wymagająca layoutu także odmawia (stage213).
Szczegóły w [raporcie panelu](tooltipy-panel-i-silnik-20261008.md).

Panel, odczyt/Escape i zagnieżdżenia nadal niepotwierdzone runtime/NVDA.
Po naprawie bramki sprawdzić jedną rzeczywistą opcję Ustawień: lewy Alt+T,
Dół, Tab, Escape; oczekiwane „Podpowiedź…”, dwie listy i powrót do tej
samej opcji. Dopiero po sukcesie jeden rzeczywisty odnośnik.
[Kontrakt UI](uzgodnienia-obslugi.md#tooltipy--uzgodniony-panel-i-zagnieżdżenia):
Enter do dziecka, Escape o jedną warstwę lub do źródłowego ekranu,
zachowane pozycje. Fixtures, pomiar i odsłuch pozostają osobnymi dowodami.

Nie wymagać celowania myszą: użytkownik nie widzi wskaźnika. Bez OCR w DLL,
zgadywania współrzędnych, syntetycznych kliknięć lub natywnego Tab/Enter.
Dotychczasowy wyjątek Ustawień nie pozwala pomijać obcych popupów/modalności.
3136970 usuwa kandydatów, nie otwiera ani nie czyta tooltipów;3136AD0 nie jest
metodą usuwania według źródła. Nie używać starych adresów usuniętych widgetów.

Ghidra: istniejący projekt
`%USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static\EU5Static.gpr`.
Najpierw raporty, potem celowane funkcje zgodnego EXE; bez pełnej autoanalizy
i kopiowania gry/dekompilowanych ciał do workspace.
[Punkt startowy](tooltipy-punkt-startowy-20261007.md) wskazuje kod, dowody
i minimalną próbę otwarcie–tekst–powrót.

Zachować Ctrl+Shift+F12, skróty NVDA/systemu i wyjście po błędzie/fokusie.
**SI_INPUT_ACTIONS_ENABLED=0:** nie włączać remapu, capture ani operacji profilu
sterowania po incydencie blokady klawiatury. Bez przywracania OCR/news
lub przycisków przesuwania Twórców. Większy tekst bez prefiksu „Tekst”
przed każdą linią; żadnych prywatnych wartości konta/pól w logach/sondach.
Render50%/FPS30 to ostatnio ustalona konfiguracja, nie świeży pomiar;
nie zmieniać jej ani modów. EN i kanał diagnostycznego sterowania asystenta
pozostają planami. Nie rozpoczynać kampanii, logowania lub zapisu automatycznie.

Sprawdzaj jedną funkcję: najpierw konieczne celowane testy, potem pomiar stanu
i osobna ocena NVDA. Po etapie aktualizuj STATUS/API/raport, bez dopisywania
pełnej historii do tego przekazania. Nie testować po zmianie samej dokumentacji.

