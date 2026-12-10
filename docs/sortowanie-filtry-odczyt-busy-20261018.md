# Sortowanie i filtr: chwilowo zajęty odczyt — 18 października 2026

Po instalacji7F9E użytkownik potwierdził nazwy i pozycje Listy krajów.
Osobna próba panelu: klucze sortowania generalnie są czytane, ale często
występują odmowy potwierdzenia przycisku/źródła. Filtr nie udostępnił grup;
jedyną pozycją pozostało Wszystkie kraje, z odmowami przygotowania.
Instrukcja próby nie obejmowała natywnego sortowania ani wyboru kraju.

## Dowód pierwszej blokady

Własny log sesji39060/creation134367664495427022 z03:21:22Z potwierdza
otwarcie Listy i pierwszy namesbatch token5/id107. Nie ma późniejszego
żądania GROUPS. Nie jest to pomiar czasu lub odsłuchu nazw grup.

[Odczytowa sonda MLS](../build/reports/lobby-sort-read-diagnostics-39060-134367664495427022-7F9E-20261018.txt)
ponownie sprawdziła dokładny EXE C0DB888D…332683EF, manifest czterech plików,
Core7F9E i tożsamość procesu przed i po. Ograniczony RPM: bez native calls,
inputu, zapisów pamięci, nazw, formatterów i danych prywatnych. Foreground,
pauza i ticket kontrolera nie były częścią tego pomiaru.

Źródło1714 krajów i locale przeszły final2. Pięć rzeczywistych kluczy razy
trzy rundy porównało actual `mls_snapshot_sample(...,TRUE)` plain/RDS.
RDS:13/15 kompletnych odczytów;2/15 odmówiły w `mgr_view_snapshot`, na etapie4,
z `mgr_view_busy=TRUE` i aktualizacją context+168/bit8. Plain:14/15 kompletnych;
jedna odmowa BUSY została niezależnie powtórzona samym odczytem split i ten
przeszedł. Pozostałe pełne próby potwierdziły closed Rules, source, wybrany
Country, dirty0, binding i READ surface. Nie odnotowano w tej serii finalnej
mutacji frame/update (reason6), choć ich kontrakt jest już rozpoznany w Zasadach.

Udane plain zajmowały78–94ms; scoped0–16ms według GetTickCount. Zero oznacza
rozdzielczość zegara, nie zerowy koszt. Łącznie2063ms,1809748 odczytów,
33497798B, w granicach10s/2mln/32MiB. To pomiar czytnika, nie latencji NVDA.

## Utrata rozróżnienia w kodzie

[Odrębny pełny katalog geografii V2](../build/reports/country-filter-geocatalog-39060-134367664495427022-7F9E-20261018-v2.txt)
przeszedł w tej samej dokładnie sprawdzonej sesji:1714 krajów odczytane
i ponownie zweryfikowane partiami16. Powstały 22 grupy: ALL, 5 kontynentów
i 16 subkontynentów; brak grupy Nieustalone. 306 kroków obejmowało 88 BUSY
checkpointów MLS: 83 finalne odmowy reason6 przypisane przez rzeczywisty
`mls_read_scope_finish` wyłącznie do context+168/1 lub context+4C4/2 oraz 5
jawnych odmów `mgr_view_busy` przy update/bit8 (etap4, reason5). Tylko BUSY
czekał 10ms, bez przesuwania kursora i odnawiania pierwotnego terminu;
kolejny pełny odczyt przechodził.

Końcowy zapis: complete1/failed0, 108 partii geografii, 1714 ponownie
zweryfikowanych krajów, deadline_expired0. Łącznie 10297ms/3743932 odczyty/
51623075B w limicie15s/4mln/96MiB. Źródło i locale, każdy przyjęty checkpoint
MLS, chunk oraz końcowy header/locale przeszły final2; przed i po potwierdzono
tę samą sesję, EXE, manifest4 i załadowany Core7F9E.

To czysty odpowiednik modelu z własnymi buforami. Nie wywoływał
mpfilter_begin/prepare/environment, pełnego UI, GROUPS HWND, formatterów,
getterów, native calls ani odczytu nazw. Nie potwierdza fokusu, pełnego czasu
przygotowania z etykietami ani obsługi i odsłuchu NVDA. W tym ograniczonym
przebiegu nie znaleziono stałej odmowy geografii przed etapem nazw grup.

`mls_read_snapshot` zwracał BOOL i kończył scope zwykłym rds_finish.
Nie przekazywał `mgr_view_busy`; nie rozróżniał też finalnej zmiany wyłącznie
dwóch znanych pól frame/update od zmiany modelu. `mls_ui_filter_doc` wymaga
pełnego tego czytnika przed każdym krokiem katalogu. Jedno FALSE wywoływało
mpfilter_suspend i kończyło operację przed jej pierwotnym terminem15s.
To potwierdzony mechanizm pasujący do objawu; pomiar nie dowodzi, że jest
jedyną przyczyną każdej odmowy użytkownika.

Podział na READ i strict z [poprzedniej poprawki](lista-krajow-podpowiedz-blokujaca-20261018.md)
pozostaje. Nie zwiększamy terminu, nie pomijamy bindingu ani nie dopuszczamy
obcych popupów. Dotychczasowe kontrakty Ghidry/RPM idle frame oraz aktualizacji
Zasad są punktem odniesienia; nie dodano nowego ABI lub wywołania gry.

## Gotowa poprawka EFE6

`map_lobby_sort_read_scope.inc` klasyfikuje tylko czysty odczyt:
UNCONFIRMED, BUSY, READY. Cały nieukończony wynik jest odrzucany.
BUSY oznacza świeżą jawną odmowę mgr_view z aktualizacją albo dokładną
finalną zmianę context+168/1 lub context+4C4/2. Model, źródło, canvas,
binding, locale, capacity i reentrancy nie są automatycznie BUSY.
Status i provenance są zerowane przed próbą; utrata fokusu/generacji
ma pierwszeństwo i daje UNCONFIRMED. Strict snapshot/aktor/ACK nie korzysta
z nowej klasyfikacji ani oczekiwania.

Pierwszy celowany przebieg: real-RDS/read wrapper64 oraz aktor54 PASS.
Testy obejmują aktualizację na wejściu, oba finalne przebiegi frame/update,
zmianę modelu, capacity, reentrancy, stary busy przed wczesną odmową oraz
utratę fokusu/generacji; nie publikują częściowego snapshotu i nie postują
akcji. Kontroler, Core Werror i celowane fixtures są już gotowe; pełna próba
UI/nazw grup/NVDA pozostaje do wykonania po instalacji.

Kontroler zachowuje tylko czysty zamiar odczytu: otwarcie panelu,
Góra/Dół/Home/End po kluczach lub zakresach oraz Tab. Oryginalny tick ma
300ms, bez odnowienia przy BUSY; pin obejmuje generation, owner, header,
źródło, obszar, native position i pełną referencję kraju. Nowy klawisz
zastępuje zamiar, a native Enter nie jest przechowywany. Publikacja wymaga
pełnego świeżego odczytu oraz ponownego sprawdzenia terminu i środowiska
po nim. Początkowy pin dokumentu nie udaje gotowego bindingu Sort.

Katalog filtra zachowuje phase/cursor i jeden termin15s od pierwotnego
Tab. BUSY checkpoint nie kasuje postępu. Gotowy wynik etykiet po DONE
zostaje lokalnie zatrzymany wraz z serialem, a f.pending nadal chroni
wspólny batch. Nie wysyła się ponownie formattera. Świeży proof dopuszcza
jedno przyjęcie; Escape/Tab/clear/fokus/pauza/termin powodują pojedynczy
drain. Operacja jeszcze niedokończona zachowuje dawny drain przyszłego
callbacku. Worker używa10ms dla oczekującego czystego odczytu, bez osobnego
procesu. Natywne sortowanie i jego ACK nie korzystają z oczekiwania READ.

Końcowe sprawdzenia: Core Werror i kontroler560/560 PASS. Wcześniejszy
przebieg Map555/navigation1002 PASS; po ostatniej poprawce mowy przy
utracie fokusu powtórzono tylko Core i zmieniony kontroler. Fixture obejmuje
expiry przed/po kosztownym read, utratę owner/source/member/fokusu/generacji,
DONE→BUSY→fresh/clear/Escape/Tab/TTL, pojedynczy drain, brak Enter replay
i oba etapy otwarcia. Niezależny review zakończony bez blockerów.
[Hashe i pochodzenie artefaktu](../build/reports/lobby-read-busy-artifact-EFE6278836CE-20261018.md).
Instalację i aktualny następny krok podaje STATUS.

Po instalacji próba: na Liście krajów Lewa/Prawa, kilka pozycji Góra/Dół,
Tab do Filtra geograficznego i poczekać na zakończenie przygotowania.
Oczekiwane: nazwa zakresu, liczba krajów i pozycja wśród grup. Enter na
zakresie stosuje lokalny filtr, Escape wraca do listy. Nie wybierać kraju,
klucza sortowania ani Graj. Odmowa kończy próbę bez powtarzania akcji.

## Ocena NVDA i poprawka mowy72E8

Użytkownik18 października na EFE6 potwierdził brak odmów przy kluczach,
odczyt grup geograficznych, zastosowanie filtra, poprawny podzbiór krajów
oraz powrót do Listy. To pozytywny wynik lokalnej projekcji i mowy w tej
sesji, nie próba natywnego sortowania, wyboru kraju ani wszystkich języków.
Zgłosił powtarzanie przygotowania przerywające własną mowę oraz kilkukrotne
odmowy bieżących kontrolek mapy podczas ładowania, przed stabilizacją.

Przyczyna pierwszego powtórzenia: poprawny odbiór każdej partii GROUPS
zeruje `ui.announced`, aby umożliwić odczyt gotowego katalogu. Gdy katalog
jeszcze nie był gotowy, ten sam bit ponawiał komunikat przygotowania.
72E8 ma osobne `filter_preparing_announced`, resetowane po nowym poprawnym
begin. Jedna próba zapowiedzi na operację nie blokuje późniejszego READY
lub odmowy i nie odnawia deadline15s. Bez replay formattera lub Entera.

W Map każdy udany READ surface natychmiast zerował `notice`. Przeplot
odmowa→gotowość→odmowa wywoływał kolejne pełne ostrzeżenia. Nowy
`MpReadNotice` dotyczy wyłącznie harmonogramu mowy: wejście i potwierdzenie
są wyłączane od pierwszej odmowy tak jak wcześniej. Komunikat wymaga500ms
ciągłej odmowy, a już wypowiedziany ponownie uzbraja się dopiero po500ms
ciągłej gotowości tego samego ownera. Zmiana widoczności Listy zachowuje
wyłącznie epizod mowy przez dotychczasowe unieważnienie nawigacji.
Fokus/pauza/nowy owner kasują epizod. Timery nie potwierdzają stanu gry,
nie klasyfikują nieznanej odmowy jako BUSY i nie opóźniają gotowej nawigacji.
To zmiana własnego kontrolera, bez nowego ABI i potrzeby dekompilacji.

Core Werror, Sort604/604, Map588/588 i navigation1002/1002 PASS w jednym
celowanym przebiegu. Fixture filtra: trzy partie nazw z BUSY→fresh,
checkpointy weryfikacji, READY, ponowne wejście bez przygotowania, nowe
jawne ALL→begin oraz nadal odczytywany błąd. Fixture Map:499/500ms,
odrzucony Enter, wyłączone wejście od pierwszej odmowy, brak publikacji
starego dokumentu, przeplot, stabilne odzyskanie, widoczność, graph/control,
fokus/pauza i zawinięcie zegara. Niezależny review bez blockerów.
[Artefakt72E8](../build/reports/lobby-speech-artifact-72E8A319E71E-20261018.md).
Sprawdzenie nowej mowy w grze/NVDA pozostaje do próby po instalacji.

Użytkownik zgłosił również niepewne niewielkie spowolnienie strzałek po
filtrze. Statyka zwykłego ruchu z gotową nazwą: aktywny filtr dodaje proof
przedstawiciela grupy i geografii wskazanego kraju; `flat_current` pojawia
się pięć razy w sekwencji current/name/speak. Ordinal przeszukuje własną
tablicę indeksów, bez RPM. Brak pełnego skanu1714 lub przebudowy geografii
przy strzałce. Rzadki podzbiór może częściej wymagać kolejnego natywnego
bloku16 nazw. To możliwe dodatkowe koszty, nie pomiar czasu; bez optymalizacji
lub zmiany proof w tym etapie.
