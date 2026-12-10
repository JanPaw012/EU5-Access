# Dziecko tooltipu i gotowość mapy — 19 października 2026

## Pomiar 7D02, start43

Użytkownik zgłosił „Nieobsługiwany format lub źródło” przy dziecku religii
oraz nadal występujący komunikat kontrolek mapy po wczytaniu lobby.
Nie ponawiano tych akcji. [Odczyt własnych logów V43](../tools/Read-EU5TooltipChildEvidenceV43-20261019.ps1)
potwierdził przed/po PID33608/creation134368397705827362, EXE C0DB/version1.0,
Active manifest4/pliki4 i loaded7D02 base140714601480192/size8470528.
[Pełny raport](../build/reports/tooltip-child-evidence-33608-134368397705827362-7D02-20261019-v43-20261018-233657-9012624.txt)
nie zawiera treści tooltipu ani odczytu pamięci gry. Stałych raportów tej sesji
nie należy nadpisywać kolejnym wywołaniem tego wrappera.

[Log tooltipu](../build/reports/tooltip-runtime-requests-33608-134368397705827362.txt)
ma trzy wpisy. Rodzic jest udanym panelem inline: engine1/NO_TOOLTIP,
presentation0, segment1/link1. Nie dowodzi naturalnego popupu. Dziecko ma
terminalne engine3, phase14/DONE, failure_phase6/WAIT_WITNESS, ledger191,
elapsed2313ms, boundary22/515227us i factory1/12us. Build/bind/register/Show
zostały osiągnięte, a cleanup wykonał Hide/abort/settle bez fault64.
Stage141 to ostatnia etykieta natywna, **nie dowód odmowy fabryki**.

`frame_reason4/INACTIVE` został ustawiony przez późniejsze `tnf_disarm`.
Nie zachował pierwotnego wyniku `tnf_snapshot`. `read_reason0` nie wyklucza
odmowy semantyki, a faza READ9 nie została osiągnięta. W istniejącym kodzie
WAIT_WITNESS tylko wynik niezerowy i niewaitable przechodzi do tej odmowy.
Nie wybrano na tej podstawie hipotetycznej przyczyny ani nie osłabiono proof.

[Log aktywacji](../build/reports/social-profile-activation-33608-20261018-233658.txt)
potwierdza wybór i zamknięcie Listy z pełnym świeżym źródłem. Zdarzenie
tree_validation_begin/recovered trwa430ms, ale dotyczy lokalnego odczytu
pozycji/nazwy MPC po Select, nie bramki kontrolek mapy. Stare logi nie mają
tej bramki, początku epizodu ani informacji, czy dokument był już committed.
Nie uznajemy więc ostrzeżenia za fałszywe albo za rozwiązane.

## Diagnostyka bez zmiany kontraktu

`TnpTxn` zachowuje pierwszy fatalny wynik witness, etap snapshotu, reason
czytnika i dwa zaobserwowane identyfikatory wątku **przed abort/cleanup**.
Wyniki waitable nie są zatrzaskiwane. Inicjalizacja i rearm zerują pola;
cleanup zachowuje je. `TnfObserver.snapshot_stage` zmienia tylko konsument
snapshotu: input/lock/active/thread/listy/tożsamość/gotowość/capture/semantyka/
final/complete. Callback i disarm nie nadpisują tej etykiety.

Opcjonalny numeryczny suffix logu to `witness_result`, `witness_stage`,
`witness_reader_reason`, `witness_pre_thread`, `witness_post_thread` oraz
`witness_prefab` (adres, tylko przy fatalnym witness). Zera oznaczają brak
latch, nie dowód poprawnej klatki. [Reader](../tools/Read-EU5TooltipEvidence.ps1)
przyjmuje całe sześciopolowe rozszerzenie albo jego brak i nadal odrzuca
treść spoza ścisłego schematu. Limity64wiersze/64KiB i bufor2048 zachowane.

Map surface ma wyłącznie lokalną dla wątku etykietę istniejącej odmowy:
1argument,2controls,3binding,4context,5lists,6popup,7focus,8capture,9roots,
10wrapper precondition. Zero oznacza brak odmowy; przy snapshot_ok0 oznacza
**niewykonany surface**, a nie jego sukces. Log `map_read_diagnostic` zapisuje
tylko pierwszy failure, przyjęte ostrzeżenie i recovered, do24wpisów na proces
oraz w granicach wspólnego limitu192. Pola obejmują committed_document_loaded,
snapshot_ok, stage, known/selected/listvisible, same_owner, failed_age i notice_said.
Bootstrap recovered zachowuje committed0 sprzed skopiowania dokumentu.

Nie dodano odczytów GUI, skanów, callbacków, ponowień akcji lub cache.
Predykaty, kolejność guardów, blokada wejścia od pierwszej odmowy i timery
500ms/300ms/15s pozostają bez zmian. To diagnostyka własnego przepływu;
nie wymaga nowej dekompilacji ani nowego kontraktu natywnego EU5.

## Sprawdzenia i granice

[Builder](../tools/Build-EU5TooltipWitnessMapDiagnostic-20261019.ps1) zachował
hash wszystkich źródeł baseline7D02 poza dziewięcioma jawnymi zmianami,
a zestaw przed/po buildzie był identyczny. Core Werror i jeden celowany
przebieg: frame104, provider81, actual surface950, controller1238,
navigation1253 = **3626/3626 PASS**. Build zapisał schema9/9: brak nawiasów
PowerShell sklejał trzy negatywne próbki w jedną. Review to wykrył; zachowano
oryginalny builder i nie zmieniano historycznego JSON. Po poprawie wyłącznie
[osobny test schematu](../build/reports/tooltip-witness-map-diag-schema-9550-20261019.json)
przeszedł15/15, z trzema niezależnymi odmowami dla każdego starego wpisu,
sprawdzeniem hash archiwum i niezmienionych skompilowanych źródeł. Nie
powtarzano suites C. Dwa niezależne review nie wykazały pozostałych blockerów.
Fixtures sprawdzają
rzeczywistą fatalną bramkę list snapshotu, zachowanie wyniku po disarm,
bootstrap,430/500ms, brak replay i limit metadanych. Nie są pomiarem gry/NVDA.

Artefakt9550ED4980CE561AD4203F1314354DDDC4ABFDEE628A9AA4B74C3A73DE13B052
jest zbudowany, **niezainstalowany**. W grze pozostaje7D02/start43.
Nie ogłaszamy naprawy tooltipu lub ostrzeżenia. Przed wymianą wykorzystujemy
otwarte przez użytkownika okno zestawów do odrębnego pomiaru odczytowego;
edycja i zapis nadal nie są podłączone. Bez kampanii i zmiany zestawów.

## Instalacja91C9 i pierwszy log mapy — start45

Diagnostyka9550 weszła do wspólnej91C9; [start45](../build/reports/preset-keyboard-surface-start-20261019-45.json)
potwierdził loaded91C9/PID45604/creation134368441771887268. Użytkownik ponownie
zgłosił ostrzeżenie kontrolek po wczytaniu lobby. [Ownlog45](../build/reports/rules-activation-evidence-45604-134368441771887268-91C9-20261019-v45-20261019-005127-4544679.txt)
ma exact sesję/EXE/version/manifest4/pliki4/Core/archive przed i po.
Nie wykonano jeszcze próby dziecka tooltipu na91C9, więc jego fatalny witness
pozostaje oczekiwanym odczytem, nie ustaloną nową przyczyną.

Dwa epizody mapy: snapshot_ok1, vars_known1/selected0, list_known1/visible0,
surface_failure_stage6. Pierwszy committed0/sameowner0, warning547ms,
recovery766ms; drugi committed1/sameowner1, warning563ms/recovery3219ms.
Pierwszy sameowner0 oznacza brak poprzedniego commitu, nie zmianę właściciela.

Stage6 w `map_activation.inc` oznacza `mp_popup_ready==FALSE` i odmowę
alternatywy `mp_list_popup_ready`. Ta druga kończy się przy list_visible0.
Nie wynika stąd, że widoczny jest popup lub znana rodzina CountryRow.
`mp_popup_sample` obejmuje także root/special/modalheader/othercounts,
popupheader, tożsamość i dwie równe próbki; każda niespójność może dać6.
Istniejący terrain kontrakt w `mapa-wyboru-kraju-20261003.md` i wariant
otwartej Listy z18 października nie dowodzą konkretnej przyczyny45.
Dzisiejszy odczyt otwartych Zestawów nie odtwarza stanu ładowania lobby.

Potrzebna dalsza diagnostyka to numeryczny pierwszy podetap odmowy i już
odczytane validity/counts/flags/type-relations, zachowane podczas tego samego
epizodu. Bez dodatkowego skanowania, odczytu tekstów i działań. Nie zmieniać
500ms ani globalnych bramek na podstawie obecnego stage6.

## Pierwszy fatalny witness91C9 — lista callbacków, przed readerem

[TooltipChildEvidenceV45](../build/reports/tooltip-child-evidence-45604-134368441771887268-91C9-20261019-v45-20261019-011819-8337331.txt)
po wyborze Anglii ma exact pre/post session/EXE/version/manifest4/all4/Core/
archive i immutable readers PASS. [Runtime](../build/reports/tooltip-runtime-requests-45604-134368441771887268.txt)
zachowuje dwie próby: parent inline OK,1 segment/1link; child1 engine3/
presentation2/2235ms, child2 transport3/presentation12/2485ms/env_reason5.
Oba wykonały factory1 (13/20us), boundary22/25 i doszły do Show, następnie
fatalnego WAIT_WITNESS6→DONE14/ledger191. Stage141 jest ostatnim native label.

Nowy zatrzask rozstrzyga wspólną bramkę: witness_result7 = TNF_LIST_CHANGED,
witness_stage5 = TNF_SNAPSHOT_LISTS_BEFORE, witness_reader_reason0. Odrzucono
pierwszy `tnf_lists_current(o,-1)`, przed identity_current/ready/capture/
semantic reader. Pierwszy request miał observed pre/postTID13564, drugi0/0;
TID dowodzi tylko wejścia callbacka, nie ukończenia walidacji, a zera nie
dowodzą złego wątku. Cleanup nadal nadpisuje last_reason4, ale fatalny wynik
został zachowany. Nie zakładamy nieobsługiwanego typu tekstu.

Dokładne źródło ListChanged pozostaje nierozdzielone: shape/pending, stare
entry po relokacji, own/tail identity, cursor/end, repeat lub baseline mask.
Istniejąca pełna Ghidra `tooltip-native-post-update-and-canvas-20261008.txt`
w TEMP, funkcja3168680:19A, zeruje razem cursor18/end1C na normalnym powrocie;
instrukcyjny callsite `tooltip-post-remove-refs-20261008.txt` dowodzi tego
samego walkera dla pre i post. Pending30 drenowane jest na wejściu, więc
późniejszy callback może legalnie zakolejkować Remove z zakończonej pre-listy.
Nie jest to dowód konkretnej przyczyny45 ani powód do zdjęcia idle0/0.

Fixture relokacji sprawdza udaną parę dopiero po nowych callbackach; nie
bada snapshotu w szczelinie przed pierwszą nową parą. Provider może w tej
szczelinie potraktować ListChanged jako fatalny. To pewna możliwość kodu,
nie zmierzona przyczyna. Następny krok to consumer-only numeric first
list_kind/reason/mask z JUŻ wykonywanych odczytów, bez zmiany guardów,
waitability, nowego Show i automatycznego ponowienia. Stare V45 raporty
runtime/preparation już istnieją; czytnik ma odmówić ich nadpisania.
