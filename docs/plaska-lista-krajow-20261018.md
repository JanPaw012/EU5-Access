# Płaska lista krajów — 18 października 2026

Użytkownik wybrał płaską listę jako podstawowy widok, z natywnym sortowaniem
i nazwami pobieranymi partiami. Drzewo pozostaje do porównania. Pozostałe
wizualne kontrolki lobby i wyszukiwarka są odłożone. Bez kampanii i próby Graj.
Kod przygotowany do wspólnej DLL; aktualna instalacja i wynik NVDA w STATUS.

18 października użytkownik rozszerzył zakres przed wymianą843B o filtry
odpowiadające podgrupom dawnego drzewa. Rozszerzenie zintegrowane w5860
i zainstalowane po kontroli zamkniętej gry/EXE/manifest4 z kopią do D0C4.
843B nie zawiera filtrów i nie została zainstalowana. Próba NVDA nowej
całości pozostaje do wykonania; bieżący start/PID wyłącznie w STATUS.

## Źródło i nazwy

`AccessLobbyCountryList.GetCountries` udostępnia rzeczywisty model wszystkich
krajów. Płaski widok zachowuje kolejność jego wektora source+3F8, bez własnego
sortowania, geografii i przechodzenia po wizualnych wierszach. Dowody getterów
pochodzą z istniejących kontraktów3 października; nowe sondy potwierdzają
bieżące źródło i powiązania przycisków. Oddzielny ACK sortowania wymaga
potwierdzenia właściwego modelu i ukończenia natywnej operacji; dispatch
ani domniemana zmiana kolejności nie wystarczają.

`map_country_flat.inc` posiada source, locale i pusty cache nazw. Otwarcie
nie wywołuje formatterów. `MPC_READ_FLAT=3` w istniejącym mailbox pomija tylko
geografię i nazwy grup. Zachowuje pełne source/member/fullref, locale, HWND,
fokus/pauzę/generację, oryginalny serial oraz kontrolę przed i po formatterze.
Pozostałe tryby MPC nie zmieniają kontraktu.

Odczyt dotyczy bloku do16 pozycji zawierającego żądany indeks. Yield po25 ms
może wymagać dokończenia tego samego bloku w pierwotnym terminie2 s. Nie pobiera
następnego bloku w tle, nie odtwarza Entera i nie wybiera kraju. Publikuje
wyłącznie ukończone, ponownie zweryfikowane pozycje. Przed odczytem nazwy lub
wyborem sprawdza rzeczywistego membera pod danym indeksem, więc przestawienie
wektora w miejscu nie autoryzuje starej nazwy.

Domyślnie „Lista krajów” otwiera płaski widok. Spacja na tym konkretnym
przycisku przełącza lokalną prezentację lista/drzewo, Enter ją otwiera.
Osobny input mode13 przechwytuje Spację tylko na tym przycisku. W liście
Góra/Dół/Home/End zmieniają pozycję, Enter korzysta z dotychczasowego pełnego
kontraktu wyboru i ACK. Cztery obszary Tab i pozycje przycisków pozostają.
Escape wraca do przycisków bez zmiany kraju.

## Pomiar i scope

Świeży odczyt18 października: sesja38748/creation134367496735580201,
zgodne EXE C0DB888D… i manifest4/załadowany D0C4 przed/po.
Raport `build/reports/country-flat-open-timing-38748-134367496735580201-20261018-v2.txt`:
cztery udane pary dla1714 krajów, wszystkie nazwy puste. Sam baseline
snapshot+open zajmował51–60 ms; jawna analogia tego samego odczytu w RDS
z dwoma finalnymi kontrolami13–15 ms. Brak native calls, getterów nazw,
geografii, inputu, target writes oraz proof fokusu/ticketa/NVDA. Pierwszy
pomiarV1 przy otwartych Zasadach odmówił przed open; nie jest benchmarkiem.

Po tym pomiarze produkcyjny `mpcf_open` otrzymał własny wąski RDS final2.
Nie dodaje warunku jednej klatki do kontraktu źródła. Każda odmowa usuwa cały
częściowy wynik; wyłącznie capacity/reason2 uruchamia pełny plain od nowa po
zakończeniu scope. Istniejący zewnętrzny właściciel sam finalizuje provisional
wynik, bez nested scope lub fallbacku pod nim. To osobna zmiana kodu;
historyczny raport nadal opisuje poprzednią wersję i analogię, nie jej NVDA.

Fixtures: catalogue216, flat376, scope43, dotychczasowe drzewo392,
workspace1133, controller539, etykiety246, input2837 i navigation1002 PASS.
Po integracji sortowania: flat UI197, Sort binding229/aktor48/controller76,
workspace1133/controller539/content246/input2837/navigation1002 oraz108
sprawdzeń rozdzielenia rodzin akcji PASS. Core zbudowany z Werror. Nowsze
przebiegi ponowiono z powodu zmiany wspólnych hooków, nie dokumentacji.
Hash wspólnego artefaktu i instalację podaje STATUS.

## Podpowiedź wiersza a odczyt listy

Po potwierdzonym otwarciu Listy krajów i pierwszym odczycie nazw natywna
podpowiedź tekstu `bottom_content` bieżącego wiersza mogła blokować dalszą
nawigację komunikatem o niepotwierdzonych kontrolkach mapy. Osobna bramka
READ `mp_list_popup_ready` rozpoznaje wyłącznie zmierzony fizyczny łańcuch
TEXT → wiersz Country → grid → aktualna otwarta lista, typed Country DB ref
oraz zgodne cache/redirect podpowiedzi. Dwie próbki sprawdzają też kontekst,
modalność i ukrycie pozostałych dzieci special root. Odczyt nie skanuje całego
logicznego źródła krajów; jego pełne źródło i żądany member nadal sprawdza MPC.

Sonda V3 dla sesji39928/creation134367591758204574 potwierdziła dwukrotnie
final2: helper READ i powierzchnie odczytu Back/List przyjęte, dotychczasowe
strict Back/List odrzucone przy tej samej podpowiedzi. Nie jest to wynik NVDA
ani potwierdzenie instalacji nowej DLL. Ta poprawka nie autoryzuje wyboru
kraju, sortowania ani innych akcji: wszystkie aktory zachowują dotychczasowe
bramki strict i nie usuwają podpowiedzi samoczynnie. Szczegóły dowodu oraz
ograniczeń: [Podpowiedź blokująca listę krajów](lista-krajow-podpowiedz-blokujaca-20261018.md).

## Sortowanie

Sonda `build/reports/lobby-sort-38748-134367496735580201-20261018.txt`
potwierdziła pięć rzeczywistych przycisków: nazwa, trudność, typ kraju,
ludność, unikalna zawartość. Każdy ma supplied SortKey155 i owner równy
aktualnemu źródłu. Lewy event SortKey.Sort i prawy ToggleAll są oddzielnymi
action records; nowa obsługa ma wysyłać wyłącznie pełne lewe zdarzenie.
Nie interpretuje action+D0 jako BOOL enabled.

Celowana Ghidra potwierdza natywne active key+128, direction+138, dirty+150
oraz synchroniczne sortowanie przez owner VT+18. Po TRUE aktualizuje active
key i direction. Metadane definicji kluczy nie muszą mieć kolejności ani liczby
pięciu przycisków; wymagane jest rzeczywiste członkostwo konkretnego modelu,
klucz i owner. Stan włączenia i ograniczenia tego modułu są w STATUS.

V4 `lobby-sort-state-v4-38748-134367496735580201-20261018.txt` potwierdziło
final2 oraz sześć definicji. W kolejności natywnej są to unikalna zawartość,
trudność, nazwa, nieznany klucz storage1, ludność i typ kraju. Pięć przycisków
mapuje się na indeksy2,1,5,4,0. Nie odczytywano ciągu nieznanej definicji.
Vector+200 wskazuje dokładnie pole source+3F8 i tę samą tablicę krajów.
Ghidra IsSortedDescendingModel A19950 potwierdza kierunek1 jako malejący.

Lewa/Prawa na płaskiej liście otwiera lokalny panel Sortowanie, bez zdarzenia
gry. Góra/Dół/Home/End wybierają jeden z pięciu kluczy. Pojedynczy Enter wysyła
pełny lewy event; dla bieżącego klucza gra odwraca kierunek, dla innego używa
jego rzeczywistej wartości domyślnej. Escape wraca do listy.

`map_lobby_sort_binding/activation/controller.inc` sprawdzają supplied model
jako członka świeżego key_array/count także przy ACK i odświeżeniu. Wynik
wymaga właściwego klucza/kierunku, settled dirty0, niezmienionego zbioru pełnych
referencji i niezmienionego wybranego kraju. Sort może przenieść tablicę;
tożsamość właściciela i rejestru pozostaje przypięta. Zgodna kolejność przy
remisie nie jest błędem. Cache nazw i treści jest unieważniany od przyjęcia
żądania, także przy późniejszym anulowaniu lub błędzie. Po pełnym odczycie
nowego źródła przywracamy zaznaczoną pozycję przez pełny country ref. Termin,
fokus, pauza i generacja obowiązują przed i po odświeżeniu; bez automatycznego
ponawiania Entera. Native sort i czas przejścia użytkownika nadal do próby.

## Filtry geograficzne

Filtr jest projekcją pełnego źródła w warstwie dostępności. Zachowuje kolejność
wektora gry i jego natywne indeksy; nie ustawia filtra modelu gry ani kraju.
Zakresy to Wszystkie kraje, rzeczywiste kontynenty i podkontynenty oraz
Nieustalone, jeśli taki zbiór występuje. Podział jest ten sam co w drzewie:
geografia rzeczywistej stolicy według EU5, bez zgadywania po nazwach/tagach.

Lewa/Prawa otwiera dotychczasowy panel. Tab/Shift+Tab przełącza Sortowanie /
Filtr geograficzny, z osobną pozycją każdej listy. Góra/Dół/Home/End wybierają
klucz albo zakres. Enter na filtrze zmienia wyłącznie widok dostępności;
zachowuje pozycję tego samego kraju, jeśli pasuje, w przeciwnym razie przechodzi
na pierwszy wynik. Enter kraju pozostaje odrębną natywną akcją wyboru.
Escape wraca do listy; nie zamyka równocześnie okna gry.
Zmiana obszaru lobby przez Tab zachowuje gotowy filtr. Świadome zamknięcie
i ponowne otwarcie Listy krajów odczytuje źródło od nowa i usuwa poprzedni
filtr; pierwsza zapowiedź wyraźnie mówi „Usunięto poprzedni filtr geograficzny”.
Nie jest to automatyczny fallback po odmowie sortowania/odczytu.

`map_country_filter.inc` wykorzystuje istniejące kontrakty geografii i nazw
grup, bez nowego ABI lub metody natywnej. Default NULL/ALL nie czyta geografii,
także po wcześniejszym filtrowaniu i sortowaniu. Pierwsze jawne wejście
przygotowuje geografię partiami16 w niezależnych czystych scope final2,
następnie same nazwy reprezentantów przez `MPC_READ_GROUPS` na HWND i końcową
pełną walidację partiami. Cały zamiar ma jeden termin15s oraz generację,
fokus i pauzę; postęp nie odnawia terminu. Każdy scope kończy się przed
oczekiwaniem/formatterem. Capacity pozwala wyłącznie na pełny nowy odczyt
danego chunka po zamknięciu scope; odmowa mutacji nie ma takiego fallbacku.

Wynik nie staje się dostępny przed ukończeniem całego katalogu. Cache grup
i liczników opisuje zweryfikowany podział; nie zastępuje świeżej walidacji
konkretnego kraju/geografii i locale przy odczycie lub wyborze. Nazwa/pozycja
widoczna to ordinal projekcji, a `flat_position`, `flat_target`, cache nazw,
request i Select nadal używają indeksów pełnego źródła. Blok nazw do16 może
obejmować niewidoczne kraje; publikowana jest tylko żądana pasująca pozycja.

Po ACK sortowania aktywne kryterium jest zachowywane po typed geo identity,
a cache geografii przemapowany przez dokładny member i pełną referencję.
Dwa pełne przejścia świeżej geografii w małych zakresach i ponowne końcowe
sprawdzenie sortu poprzedzają przyjęcie nowej listy. Obowiązuje pierwotny
termin ACK8s, bez nowego lease15s. Brak dowodu daje odmowę, nigdy ciche ALL.
Jawny Enter na Wszystkie kraje usuwa filtr bez czytania geografii.

Pauza/fokus/wyjście przerywają przygotowanie; pending etykiet zachowuje swój
serial i własność aż do drain, niezależnie od native Sort. READY kryterium
może pozostać do ponownej świeżej walidacji. Zakończona akcja sortowania
nie wynika z wyniku odczytu nazw. Worker ma rytm10ms tylko podczas ograniczonego
przygotowania. Wyniki fixtures i nowy artefakt po integracji podaje STATUS;
czas przygotowania i obsługa NVDA wymagają próby nowej DLL.

Końcowy przebieg po filtrach: Core Werror, model/RDS210, filter UI76,
flat UI197, Sort controller308, Map controller545, workspace1133,
navigation1002 PASS. Tree UI392 z wcześniejszego przebiegu tego etapu;
Sort binding/actor nie zmieniały się. Nowy artefakt5860 zawiera też wcześniejsze
poprawki tooltipów i Zasad. [Hashe i instalacja](../build/reports/flat-filter-rules-artifact-58606174DF2C-20261018.md).
