# Sortowanie przy podpowiedzi wiersza — 18 października 2026

Na EFE6 użytkownik wybrał Home → Nazwa kraju → Enter i usłyszał odmowę
potwierdzenia żądania sortowania. Wcześniejszy odczyt klucza przeszedł.
Nie potwierdzono wykonania sortowania; nie ponawiano Entera.

## Odczytowy pomiar V2

[Raport RPM V2](../build/reports/lobby-sort-request-proof-42536-134368159116270358-EFE6-20261018-v2.txt)
dotyczy sesji42536/creation134368159116270358. Przed i po sprawdzono dokładny
EXE C0DB, manifest czterech plików, załadowany CoreEFE6 oraz jego bazę/rozmiar.
Źródło1714 krajów i locale przeszły final2; nie czytano nazw ani treści edytorów.

Trzy rundy klucza0 wywołały rzeczywisty `mls_snapshot_sample`:

- READ: 3/3 gotowe, każda próbka z RDS final2.
- Strict: 0/3. Runda0 odmówiła na jawnym BUSY, view_stage4; rundy1/2
  doszły do view_stage14 bez BUSY, lecz nie spełniły ścisłej powierzchni.
- Osobne obserwacje powierzchni: 3/3 spójne z final2, strict0/READ1.
  Rozpoznane źródło i binding klucza były bieżące.

Łącznie219ms,63589 odczytów i807749B. To czas sondy, nie latencja UI/NVDA.
Nie było pary dwóch gotowych snapshotów, więc nie wykonano ich porównania
`memcmp`. Pomiar nie dowodzi zmiany danych ani różnicy generation.

Sonda jest odczytem metadanych, nie historią wcześniejszego pełnego żądania.
Nie wywołała request/post, native pickera ani zdarzenia przycisku. Nie odtworzyła
ówczesnego fokusu, modyfikatorów, ticketu lub terminu żądania. Wynik ujawnia
blokadę pasującą do odmowy, bez przypisywania jej każdej historycznej próbie.

## Wąski wariant dla sortowania

Nowy `mp_sort_pick_surface_ready_extra` w [map_activation.inc](../native/map_activation.inc)
jest używany tylko przez `mls_surface`. Zachowuje wspólne bramki tożsamości,
bindingu, kontekstu, modali, fokusu, capture i korzeni. Dopuszcza dokładnie
[rozpoznany naturalny popup wiersza](lista-krajow-podpowiedz-blokujaca-20261018.md)
wyłącznie do dalszej pełnej walidacji zdarzenia na właściwym wątku HWND.

NativePick musi zwrócić0 dla special i dokładny przycisk dla właściwego root.
Pozostają blocked/mode, świeżość, ponowienie pełnego stanu i zdarzenia12/13.
Popup zasłaniający przycisk nadal odmawia. Nie zamykamy go, nie uznajemy go
za przezroczysty i nie zastępujemy pełnego zdarzenia callbackiem modelu.
Country Select i ogólne strict `mp_surface_ready[_extra]` pozostają bez zmian.

Request, aktor, ACK i refresh MLS korzystają ze spójnego wariantu. Brak replay
Entera lub automatycznego ponowienia akcji. ACK nadal wymaga świeżej zmiany
modelu klucza/kierunku, dirty0, zgodnego źródła i wybranego kraju; sam dispatch,
void lub zaakceptowany odczyt powierzchni nie są sukcesem sortowania.

## Pochodzenie i granice sprawdzeń

Wykorzystano istniejącą Ghidrę30DE7A0:1A6 (`tool-dialog-ghidra-picking` w TEMP),
własne [instrukcje pickera](../build/reports/map-terrain-tooltip-picker-bounds-20261003.txt)
oraz kontrakt3291E20 i pełnego zdarzenia w [aktywacji menu](aktywacja-menu-ghidra-20261001.md).
Nie wykonywano nowej dekompilacji ani nie wprowadzono nowego ABI.

Przebieg roota: Core Werror, surface635, aktor90, read-scope64 i navigation1002
PASS; niezależny review bez blockerów. Fixtures nie wykonują rzeczywistego
NativePick ani zdarzenia EU5. Nie dodano sztucznych trampolin; te wyniki nie
potwierdzają natywnego dispatch/ACK ani odsłuchu NVDA w grze.

Wspólny kandydatA42EF5A44A49 zawiera również poprawkę mowy72E8 i nie jest
jeszcze zainstalowany. Pełne hashe, instalację i start opisuje STATUS/artefakt.
Po instalacji potrzebna jest pojedyncza próba Nazwa kraju → Enter, następnie
Escape i sprawdzenie kolejności/podzbioru. Przy odmowie bez ponawiania Entera;
bez wyboru kraju i rozpoczynania kampanii.
