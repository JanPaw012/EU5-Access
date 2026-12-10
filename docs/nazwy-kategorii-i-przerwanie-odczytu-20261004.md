# Nazwy wpisów Zawartości i przerywanie odczytu Podsumowania — 4 października 2026

## Stan pomiaru

Użytkownik zgłosił w zainstalowanej Core6BEE brak dodatkowych liczników, nieodczytane wpisy rozwiniętej Zawartości i odmowę zwinięcia lub rozwinięcia kolejnej kategorii. Zgłosił też zatrzymanie nawigacji po wyborze kraju, ustępujące po zmianie okna i powrocie. Badania wykonano w PID40164, creation134356112416293419. To inny proces niż wcześniej uruchomiony przez asystenta PID31876; powodu zmiany procesu nie ustalono. Ponownie sprawdzono ścieżkę, zgodny EXE C0DB…3683EF, zainstalowaną Core6BEE i manifest własnych plików. Sondy są ograniczonymi odczytami; nie wykonują callbacków ani nie pobierają danych konta.

## Kategorie: dowód przekroczenia czasu w walidacji

[Własny log](../build/reports/social-profile-activation-40164-20261004-182348.txt) ma jedno wykonane żądanie kategorii id115/token58/result16. Kolejne tokeny59–65 kończą się result4, expired_reason5, repeat500–532ms oraz dispatch4294967295. Oznacza to odmowę przed callbackiem, podczas ponownej kontroli świeżości. Dotyczy zarówno zwinięcia, jak i rozwinięcia innej kategorii. Nie jest to timeout potwierdzenia już wykonanego callbacku. Odczyty stanu zajmują około250–297ms i wykonywane są ponownie.

Poprawka zachowuje500ms na wejście żądania z kolejki na HWND. Dla wyłącznie tego samego resident żądania MCC zapisuje jednokrotny znacznik wejścia i pozwala dokończyć walidację w pierwotnym terminie3s od fizycznego klawisza. Token, serial, intent, sent, czas klawisza, HWND, wątek i generacja muszą być zgodne. Czas nie jest odnawiany; zakończenie zużywa znacznik. Pozostałe akcje zachowują500ms, a ACK kategorii pozostaje osobne. Nie usunięto sprawdzeń fokusu, pauzy, tożsamości, stanu, warstw i zasłonięcia.

Celowany przebieg zmienionych aktora i transportu: **635 oraz1605 PASS**, razem2240. Fixture obejmuje pełną walidację trwającą600/900ms, odmowę od3s, niezgodny token/czas/stan i brak replay. Są to własne substytuty i HWND testowe, bez callbacków EU5 oraz oceny NVDA.

## Wpisy: potwierdzony błąd parsera nazw

[Pierwsza sonda produkcyjna](../build/reports/content-proof-40164-20261004.txt) potwierdziła6/6 nagłówków, ale0/8 dzieci. [Publiczny odczyt](../build/reports/content-public-40164-20261004.txt) pokazał nieodczytane pary Name:Type. [Dwie zgodne próbki widocznych tekstów](../build/reports/content-text-proof-40164-20261004.txt) potwierdziły wszystkie8 modelItemów i członkostwo w rozwiniętej kategorii „Kraj osiadły”, przy stable1 i native_calls0. Typy parsowały się poprawnie; każda nazwa była odrzucana na pierwszym znaczniku.

Pięć nazw miało otoczkę `TOOLTIP:COUNTRY_INTERACTION,<klucz>`, a trzy `TOOLTIP:GENERIC_ACTION,<klucz>`. To odnośniki otaczające **widoczną nazwę**, bez pobierania body tooltipu. Dodano wyłącznie te dwie zmierzone rodziny do istniejącej ścisłej gałęzi kluczy. Nadal wymagane są dopuszczalny klucz, kompletne i zrównoważone znaczniki, właściwe ścieżki Name/Type, model oraz członkostwo. Nie dodano aktywacji linków ani zastępowania nazw na podstawie klucza.

Celowane testy parsera i panelu: **491 oraz212 PASS**, razem703. Parser używa ośmiu rzeczywistych próbek publicznych nazw i dwóch typów oraz odmów dla błędnych kluczy, resetów i podobnych nieznanych rodzin. Panel sprawdza obie pary Name:Type, świeży odczyt, odmowę po zmianie nazwy i zachowanie nieodczytanego wpisu przy niepełnym znaczniku. To wynik techniczny; świeży odczyt produkcyjny i NVDA są osobnymi potwierdzeniami.

Po przebiegu testów przebudowano sondę zWerror. Użytkownik ponownie otworzył Zawartość. [Świeży odczyt rzeczywistym poprawionym czytnikiem](../build/reports/content-proof-fixed-40164-20261004.txt) dał **6/6 nagłówków oraz8/8 dzieci current1**, stable1, native_calls0. Potwierdza naprawę parsera w tym panelu bez luzowania typed readera. Zainstalowana DLL pozostaje6BEE; odsłuch poprawionych nazw wymaga jej wymiany i próby.

## Podsumowanie: wcześniejsze odmowy bez dokładnego etapu

Pierwszy przebieg w40164 zakończył11/16 żądań nazw id114/result15, następnie abortreason5/next11: odmowa przygotowania kolejnego żądania **przed jego wysłaniem**. Nie było apply. Po ponownym wejściu użytkownika do Podsumowania, poprawnym Tabie do treści i oczekiwaniu, liczniki nadal nie były dostępne. [Log nowej próby](../build/reports/social-profile-activation-40164-20261004-183721.txt) ma dwa result15, następnie id114/token69/result2/age609ms i abortreason4/next2, foreground1. Tym razem żądanie zostało wysłane i odrzucone przez aktora. Nie wolno uznać obu odmów za ten sam potwierdzony warunek ani przypisać ich wyłącznie cache.

Przygotowywanie nazw obecnie wstrzymuje klawisze nawigacji. Pierwszy przebieg trwał około8s do przerwania; to czas całej sekwencji, nie samego getteru. Jest to możliwe wyjaśnienie części zgłoszeń zatrzymania po wyborze kraju, lecz brak dowodu, że wyjaśnia każde zatrzymanie. Potrzebne są liczbowe etapy pierwszej odmowy admission i aktora, bez dodatkowych odczytów ani payloadów nazw.

Poprawka własnej prezentacji ma jawnie zapowiadać przygotowanie i pozwalać Tab/Shift+Tab/Escape przerwać jego prezentację. Już wysłane żądanie i serial pozostają własnością aż do odbioru; anulowany wynik nie publikuje nazw ani nie tworzy cache. Świadomy przycisk ponowienia ma rozpoczynać odczyt od początku dopiero po świeżym sprawdzeniu panelu, kraju, modeli, źródła i lokalizacji. Nie ma automatycznego ponowienia ani odtworzenia klawisza.

## Pochodzenie i granice

Wykorzystano wcześniejsze celowane raporty Ghidry zgodnego EXE dla getterów, callbacków, formatu PdxString i lokalizacji: [kontrakt Podsumowania](podsumowanie-kategorie-kontrakt-20261004.md), [kontrakt Zawartości](zawartosc-kategorie-kontrakt-20261004.md), [lokalizacja](lazy-nazwy-lokalizacja-20261004.md). Nowe zmiany dotyczą własnego parsera, transportu i prezentacji; nie zmieniają ABI gry. SI_INPUT_ACTIONS_ENABLED=0, brak OCR/news/stałego pomocnika, proxy2s i okres60s wąskich odczytów pozostają.

W40164 log przygotowania drzewa wykazał734ms/5partii/source1714. To dodatkowa obserwacja jednej sesji, bez gwarancji czasu wszystkich nazw. Log rozpoznania testera ma potwierdzenie dwukrotnie; nie jest to nowa ocena odsłuchowa użytkownika.

Na etapie pomiarów gra działała zCore6BEE. Późniejszą instalację6749 i nowy start opisano poniżej; sama instalacja nie potwierdza wyniku NVDA.

## Gotowy kandydat

Core6749: SHA256 `6749366D610982B94A1EB02FD16D8BD2D4170DEEEB984094594215ACED098697`, zachowany `build/EU5AccessCore.6749-category-text-overview-navigation.dll`,826880B. Core i ProductionProbe przeszłyWerror. Zmienione odczyt/pending/retry: overviewactor131, workspace1103, controller539 PASS. Razem zMCC635, transport1605, publictext491 i panelem212: **4716 PASS**. Nie powtarzano udanych zakresów po dokumentacji. Niezależny odczytowy review lifecycle nie znalazł blokera.

Nowe logi admission1..7 i actor1..19 wskazują pierwszą nieudaną kontrolę w istniejącej kolejności. Nie wykonują nowych odczytów, nie zapisują nazw ani danych konta. Cancel zachowuje własność wyniku i serialu; po nim nie jest tworzony cache z częściowych nazw. Jawny retry istnieje tylko na terminalnym markerze Podsumowania wobszarze treści przy idle i wymaga świeżego identycznego layoutu oraz nowego katalogu/lokalizacji. Ta wersja umożliwia kolejne ustalenie przyczyny liczników; sama diagnostyka nie jest ich naprawą.

## Instalacja i bieżąca próba

Po odpowiedzi użytkownika „Zamyka” początkowy odczyt wykazał nadal40164; nie wykonano wymiany. Kolejny odczyt dałzeroEU5. CheckOnly i updater zweryfikowały exactEXE oraz manifest4; updater ponownie sprawdził zamkniętą grę przed copy. Wymieniono wyłącznieCore6749. Kopia6BEE i manifestu: `build/inprocess-backups/20261004-204431-625/`, hashCore i zgodność wszystkich4 zainstalowanych plików niezależnie potwierdzone. Launcher pin6749/CheckOnly PASS.

Każdy start nadal wymaga nowej zgody. Bieżący39124 uruchomiono dopiero po świeżej jednorazowej zgodzie terminalowej bez prefix o18:45:18.0193014UTC. Proces od18:45:19.6999218UTC, creation134356131196999218. Użytkownik otrzymał próbę przygotowania Podsumowania i polecenie pozostawienia odmowy przed retry; gdy tester nieodczytany, ma pozostawić go do pomiaru. Odczyt liczb, kategorii i NVDA nadal wymaga oceny w tej sesji. Asystent nie wybiera kraju ani rozpoczęcia rozgrywki.

## Podsumowanie39124: potwierdzona kontrola modyfikatora

Użytkownik po wejściu do treści usłyszał przygotowanie liczników, potem odmowę i przycisk ponowienia. [Ograniczony własny log](../build/reports/social-profile-activation-39124-20261004-192612.txt) potwierdza5 udanych żądań id114/result15 (640–672ms), a następnie token55/result2/age625ms. Pierwszy nieudany warunek to **stage14, index5, serial6, first5, count4, completed0, elapsed610ms**. Abortreason4/next5/count16, foreground1; nie było apply.

Stage14 jest kontrolą `activation_modifiers()` po próbie odczytu nazwy. Funkcja obejmuje Ctrl/Shift/Alt/Win oraz Insert/Caps — także modyfikatory używane zNVDA. Jest to dowód przyczyny tej odmowy, bez dowodu poprawnego payloadu nazwy lub przyczyny wszystkich wcześniejszych odmów. Przygotowanie nazw jest odczytowe i powinno umożliwiać korzystanie zczytnika, zachowując właściwe okno, wątek i stan.

Przygotowywany wyjątek dotyczy wyłącznie resident MCO-read id114/kindLIST ze zgodnym niezerowym serialem, aktualnym własnym panelem/źródłem/katalogiem i ograniczonym zakresem oraz bez innych flag akcji. Predykat ma być czysto lokalny, bez odczytów gry. Zastępuje jedynie kontrole modyfikatorów przy postowaniu, wejściu naHWND i wewnątrz MCO; pauza, fokus, generacja, tożsamość, lokalizacja i terminy pozostają. Aktywacje przycisków, MCC i MPCREAD nie otrzymują wyjątku. Nie ma automatycznego retry ani częściowej publikacji.

Wykorzystano istniejący kontrakt celowanej Ghidry i instrukcji zgodnegoEXE: `PlainConcept.GetName` CB97B0:B2 przyjmuje sprawdzony member i własnyPdxString16, bez akcjiGUI i zależności od klawiatury. Nie zmieniamy ABI ani nie wywołujemy nowej funkcji. Odsłuch nazw oraz pełne zakończenie nadal wymagają późniejszej próby DLL.

## Kategorie39124: nazwy czytane, zwijanie nadal wadliwe

Użytkownik potwierdził odczyt nazw rozwiniętych podstawowych wpisów, lecz każde przejście ma wyraźne opóźnienie. Przy zwijaniu „Kraju osiadłego”, a następnie „Monarchii”, słyszał potwierdzenie zwinięcia, potem odmowę po3s i nieczytelny nagłówek. To wynik NVDA, bez niezależnego potwierdzenia końcowego widoku.

[Świeży własny log](../build/reports/social-profile-activation-39124-20261004-193231.txt) ma cztery żądania115/token57–60 zresult16, desired1/0 i actual0/1 przed callbackiem. Wszystkie pełne callbacki weszły na właściwymHWND, dispatch516–594ms i expired_reason0; pierwotny termin intencji pozostał bez odnowienia. Potwierdza to naprawę drugiego500ms wwalidacji z6749. Nie dowodzi świeżego ACK po zmianie. Obecny problem jest badany wpotwierdzaniu/odświeżaniu kategorii i świeżych odczytach nawigacji; nie ponawiamy automatycznie akcji ani nie wydłużamy terminu jako zastępstwa diagnozy.

## Próba odwrotna: ukryta lista zachowuje dzieci

[Ograniczony pomiar po zwinięciu](../build/reports/content-collapse-metadata-39124-20261004.txt), sonda zWerror, zweryfikował ten samPID/creation/exactEXE i publiczny panel Zawartości:215nodes/source1714. Dwie zgodne próbki wszystkich sześciu nagłówków mają pełne świeże bindingi. Cztery nigdy nierozwinięte listy są ukryte i puste. Dwie wcześniej rozwinięte listy są także ukryte, ale zachowują dzieci:

| Nagłówek prezentacji | Vars found/selected | Strzałki rozwinięta/zwinięta | Lista flags/count | Model items | Wynik |
| --- | --- | --- | --- | --- | --- |
| 15 | 0/0 | 4038/4020 | 4038/15 | 15 | metadata1/stable1/stage8 |
| 16 | 0/0 | 4038/4020 | 4038/8 | 8 | metadata1/stable1/stage8 |

Stemple mająroot/layout/source current1, kontrolę rzeczywistych typów/alpha, wszystkich zachowanych połączeń parent/context i braku duplikatów. Stage8 oznacza wyłącznie odmowę istniejącego `mcc_expanded_flags`, który wymagałcount0. Nie odczytano ukrytego body ani payloadów nazw. To potwierdza końcowe zwinięcie po akcji oraz przyczynę odmowy ACK; samo wcześniejszecount0 nie opisywało tego stanu po rozwinięciu.

Poprawka ma dopuszczać przy ścisłym Vars.selectedFALSE i ukrytych flags tylko listcount0 albo dokładnie bieżący, ograniczony model.items.count, nadal z dwoma zgodnymi stemplami i wszystkimi sprawdzeniami wzajemnych połączeń. Ukryte dzieci nie są prezentowane ani aktywowane. Nie dodajemy automatycznego Toggle ani kolejnego wywołania.

## Koszt odczytu na strzałkę

Audyt własnego kodu ujawnił7 pełnych `mcc_binding_current` dla nagłówka oraz19 dla dziecka. Dziecięcy odczyt zagnieżdża21 `mpp_panel_layout`/42 próbki i około542 `mp_snapshot`. To statyczna liczba wywołań na udanej gałęzi, a nie osobny pomiar czasu klawisza. Requestlog pokazuje około110–125ms dla części pełnej walidacji bindingu, co wspiera wyjaśnienie opóźnienia bez dowodu dokładnego czasu każdego odczytu.

Przygotowywana gałąź wyłącznie odczytowa ma sprawdzać dwa pełne bindingi przed i po tekście, dwa bezrekurencyjne stemple rozwinięcia i typed Item/membership/path oraz publiczne Name:Type w tym samym zakresie. Weryfikacja przed aktywacją i osobnyACK zachowują pełne dotychczasowe bramki. Nie zastępujemy świeżego tekstu historycznym cache, nie dodajemy formatterów ani tooltipów.

## Końcowy kandydat2D27 i celowane sprawdzenie

Scoped wyjątek MCO, retained closed policy, odrębny szybki reader mowy i routing testera są w jednej Core2D27. Wszystkie pozostałe18 flag wykonawczych wykluczają wyjątek modyfikatorów; świeże source/model/locale/window/thread/pause/generation i pierwotne terminy pozostają. Stages6/14 zachowują historyczne numery; pozostałe operacje nie otrzymały wyjątku. Dwie pełne koperty nowego czytnika publicznych wpisów otaczają rzeczywisty tekst oraz podwójne stemple expansion i typedchild/member/path. Native getter ani callback nie jest częścią szybszej nawigacji. Aktor/ACK nadal korzystają zpełnych wrapperów.

Core/ProductionProbe oraz przebudowany ContentCategoriesProbe przeszłyWerror. Jeden dobrany przebieg zmienionych testów: OverviewActor227, Transport1838, CategoryBinding1164 i WorkspaceContent302 — **3531PASS**. Pierwszy sandbox odmówił cache, więc po terminalowej zgodzie wykonano ten sam przebieg poza nim; nie powtarzano ukończonych testów. Fixtures włączają rzeczywiste produkcyjne nowe read/stamp helpery na własnej pamięci, zjawnie podstawionymi granicami sesji. Sprawdzają między innymi mixed18flags, modyfikatory przed/po, stale/focus/pause/thread/timing/replay, mutacje rekordów Item, członkostwa przy niezmienionym nagłówku, VT, Vars, Name/Type/path/source oraz retained8/15 i częściowe/niepodłączone dzieci. Odmowa zeruje wynik, dalsza pozycja jest osobno weryfikowana. Niezależny read-onlyreview MCO oraz fastnav nie znalazł blokera. Routing64PASS z wcześniejszego etapu zachowany bez powtarzania.

[Końcowy publicznyRPM](../build/reports/content-collapse-read-fixed-39124-20261004.txt) wtej samej sesji i stanie po zwinięciu daje6/6headers state1 i6/6 transakcji readable1, stable1. Dwie wcześniej odrzucane ukryte listy nadal mają15/15 i8/8; otrzymują expanded0 wyłącznie po zgodności Vars/flags i obu próbek. Bez publikacji tekstów, nativecalls, prywatnych payloadów i skanu.

Na pierwszym nagłówku odtworzony stary envelope (preflight binding/expansion, paneltext, post binding/expansion) odczytał ten sam tekst w1734ms, nowy407ms, equaltext1. Pozostałe nowe nagłówki375–453ms. To ograniczony zewnętrznyRPM, a nie czasNVDA ani pomiar nowego odczytu dzieci. Statycznie childscope redukuje19 fullbindings/~542 mp_snapshot do2/~48; nowa próba użytkownika sprawdzi postrzegane opóźnienie. Nie deklarujemy gwarantowanego tempa wszystkich pozycji.

SHA256 Core2D27: `2D27485D2A432B2AE8F50E60C385F82B2F90AC861AD00761700B5ACA3007C38F`,830464B, zachowana `build/EU5AccessCore.2D27-overview-modifiers-content-read-tester.dll`. Poprzedni numericProbe zachowany jako `build/EU5AccessContentCategoriesProbe.39124-retained-before.exe`; stare cztery raporty testów zachowano w`build/reports/6749-before-read-scope/`. Na tym etapie nadal zainstalowana6749, gra działa. Wymiana nastąpi dopiero po zamknięciu, niezależnej kontroli i przygotowaniu rollbacku. SI_INPUT_ACTIONS_ENABLED=0; brak OCR/news/stałego pomocnika i działań rozpoczynania gry.

## Instalacja2D27 i rozpoczęta próba

Po zamknięciu sesji39124 root niezależnie potwierdził zeroEU5. CheckOnly i rzeczywisty updater zakończyły się poprawnie; wymieniono wyłącznie Core. Zainstalowany hash to `2D27485D2A432B2AE8F50E60C385F82B2F90AC861AD00761700B5ACA3007C38F`. ExactEXE i wszystkie4 własne pliki w instalacji są zgodne z manifestem. Zweryfikowana kopia poprzedniej Core6749 i manifestu znajduje się w `build/inprocess-backups/20261004-215609-902/`; rollback SHA256 `6749366D610982B94A1EB02FD16D8BD2D4170DEEEB984094594215ACED098697`.

Launcher przypięto do2D27, MapTrial -CheckOnly PASS. Po świeżej jednorazowej terminalowej zgodzie **bez prefix** wykonano jeden start request2026-10-04 19:56:59.8838983UTC. Gra działa jako PID33080/creation134356174216733372, od19:57:01.6733372UTC; ścieżkę i manifest4 ponownie zweryfikowano. Nie rozpoczęto kampanii.

Wyniki3531PASS oraz wcześniejsze routing64PASS pozostają wynikami technicznymi. Użytkownik otrzymał wspólną próbę testera, liczników i kategorii bez Graj. Nie dodano automatycznego retry ani obsługi remapu; SI_INPUT_ACTIONS_ENABLED=0, proxy2s/60s narrow i brak OCR/news/stałego pomocnika zachowane.

## Pierwszy wynik NVDA z2D27

Użytkownik w próbie33080 potwierdził: „Liczniki są teraz odczytywane”. To potwierdzenie odczytu w tej sesji; nie osobna kontrola każdego podpisu lub wszystkich krajów. Dodatkowe liczniki Podsumowania są pozycjami odczytowymi. Obecna warstwa nie rozwija ich Enterem ani Prawą; rozwijanie podstawowych wpisów dodano do kategorii zakładki Zawartość.

## Wynik kategorii2D27 i następny pomiar

Użytkownik następnie zgłosił: „Rozwijanie i zwijanie kategorii działa, część pozycji, w różnych kategoriach, daje komunikat o niepowodzeniu odczytania.” Potwierdza to obsługę tych przejść w bieżącej próbie. Odczyt wszystkich podstawowych wpisów pozostaje niepotwierdzony, a przyczyna częściowych odmów jeszcze nieustalona. Oceny szybkości i testera nadal brak. Nie powtarzamy już udanych liczników ani rozwijania i zwijania.

Root ponownie sprawdził PID33080/creation134356174216733372 bez zmiany tożsamości i wykonał ograniczony [text-proof](../build/reports/content-text-failures-33080-20261004.txt). Pomiar page3/nodes215/source1714 potwierdził wszystkie6 nagłówków bound/state/stable, wszystkieexpanded0 oraz brak dzieci; native0/private0/scans0. Exit9 wynika z wymagania jednej rozwiniętej kategorii do diagnozy tekstu. Nie jest to odmowa produkcyjnego nagłówka i nie dowodzi przyczyny nieczytelnych wpisów.

Następny [pomiar kategorii greckiej](../build/reports/content-text-grec-33080-20261004.txt) w tej samej sesji zakończył się exit0: page3/nodes250/source1714,6/6headers current,2/2dzieci metadata1/stable1, native0/private0/scans0. Pierwsza nazwa „Wpływy bizantyjskie” i jej typ są czytelne. Jedyna odmowa dotyczy publicznego Name „Sukcesja bizantyjska” w otoczce HEIRSELECTION,byzantine_succession: parser reason3/offset0 i production_readable0. Type w GAME_CONCEPT,heir_selection poprawnie daje „Porządek sukcesji”. To nie utrata modelu Item ani jego członkostwa, lecz potwierdzona odmowa parsera zmierzonej otoczki nazwy. Wynik nie wyjaśnia jeszcze wszystkich zgłoszonych wpisów.

Przygotowywana poprawka źródła obejmuje wyłącznie zmierzoną rodzinę HEIRSELECTION oraz ścisłe fixtures. Jeszcze bez nowego builda, testów lub instalacji. Użytkownik został poproszony o rozwinięcie jednej kolejnej kategorii z większą liczbą nieczytelnych wpisów i pozostawienie jej otwartej. Następny krok to świeży ograniczony odczyt publicznych Name/Type w tej samej sesji przed jednym wspólnym buildem. Nie pobieramy body tooltipów, nie aktywujemy odnośników, nie rozpoczynamy kampanii ani nie ponawiamy automatycznie akcji. Dalszą przyczynę dopisać dopiero na podstawie kolejnego pomiaru.
