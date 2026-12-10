# Lista gry i drzewo dostępności — 3 października 2026

## Zgłoszenie i pomiar

Próba CoreF88 w PID5696/creation134355349855397631 zatrzymała własne
otwarcie drzewa komunikatem o niepotwierdzonym pełnym źródle krajów.
Użytkownik doprecyzował, że otwarcie rzeczywistej listy i drzewa mają być
jednym działaniem: drzewo prezentuje tę listę w warstwie dostępności.

Odczytowa CountryProbe potwierdziła source1714, VT6390B08, lecz **count0
rekordów GUI sort147**. ProductionProbe potwierdziła zamkniętą natywną
listę przy nadal prawidłowych kontrolkach LIST i Wstecz. To nie brak krajów
ani dowód pustej listy. Raporty: `map-country-source-failure-5696-20261003.txt`
i `map-controls-failure-5696-20261003.txt` w build/reports.
Odrzucony odczyt kontrolek nie wykonał się; po wyraźnym poleceniu użytkownika
ponowiono zgodę. Nie osłabiono wymogu supplied sort record.

## Pochodzenie odczytu stanu

Ghidra12.1.4, zgodny EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF,
istniejący projekt TEMP, bez kopiowania gry i pełnej autoanalizy:

- `map-vars-predicate-ghidra-20261003.txt`: rejestracja HasValue20D280,
  prepared18484C0, leaf1810D10 wskazany przez wrapper; EA76E0 porównuje
  znalezioną wartość z drugim PdxString. E301E0 z wcześniejszego raportu
  zwraca **actual GameLobby+500**, nie LobbyView+500.
- `map-vars-lookup-ghidra-20261003.txt`: FindKeyEBDEB0, HasValueLeaf1810D10
  oraz hash37DC290. Niezależne instrukcje w odpowiadających raportach
  `*-instructions-20261003.txt`; dodatkowo instrukcje37DC150 dowodzą tail LE.
- Vars+8 to generation, Vars+10 dictionary; względem GameLobby:
  generation508, array518, count520, mask524, maxProbe528. Bucket stride40,
  distance4, key8, value18. Hash seed0 dla trzech bajtów tab: CACD6FE7.
  Ghidra zaniżyła deklarację Set do dwóch argumentów; nie używamy tego
  deklarowanego ABI ani bezpośredniego settera.

`map_vars.inc` odczytuje tylko ograniczony łańcuch lookup klucza **tab**.
Pozostałe wartości nie są czytane. Wartość tab porównuje wyłącznie z
publiczną stałą country_list; nie zapisuje jej tekstu w logu.
Stabilność zapewniają dwa pełne mp_snapshot, z typed supplied GameLobby,
rekordem/VT, generation i metadanymi słownika. Sam mp_vars_sample nie
stanowi niezależnego dowodu stabilności.

Nowy produkcyjny RPM na nadal zainstalowanej F88:
`map-list-tree-closed-5696-20261003.txt`: known1/selected0, type375,
generation1/count1/mask7/maxProbe5, pełna zamknięta ścieżka GUI,
LIST/Back bound/surface/common_state/picker1, stable1. Nativecalls0,
private_payloads0, heap_scan0. To potwierdzenie bieżącego zamknięcia;
otwarcie i odwrotny pomiar nowej wersji pozostają do próby. Dawna otwarta
ścieżka PID4688 sama nie była uznana za known; teraz wymagane także typed
public tab i strict source.

## Zmiana funkcji

Enter na Liście krajów:

1. KnownClosed: dokładnie jedno pełne zdarzenie rzeczywistego przycisku
   na HWND, z dotychczasowymi bramkami i natywnym testem zasłonięcia.
   Actor ponownie wymaga knownClosed; nie przełącza nieznanej lub już
   otwartej listy. Żądanie stempluje także actual GameLobby i list pointer.
2. Oczekiwanie do8s na ten sam handler/LobbyView/GameLobby/owner/listę,
   public tab=true, pełny otwarty path i strict supplied sort/source.
   Sam dispatch, same flagi ani alpha nie są ACK. Odczekanie na dołączenie
   danych GUI nie ponawia Toggle i nie powtarza mowy.
3. Dopiero świeży dokument trafia do dotychczasowego pełnego odczytu
   krajów oraz formatowania nazw na HWND. KnownOpen otwiera drzewo
   bez ponownego Toggle. Unknown odmawia bez akcji gry.

Deadline sprawdzany przed pozytywnym ACK. Pauza/utrata fokusu kasuje zamiar
automatycznego wejścia, zachowując własność pending i odbiór wyniku.
Kolejny świadomy Enter może wejść do już otwartej listy. Nie retry.
Pending natywnego zdarzenia i pending odczytu krajów są rozłączne.

Drzewo nadal Kontynent → Podkontynent → Kraj według stolicy. Prawa
rozwija, Dół wchodzi, Lewa wraca/zwija, Home/End krańce. Escape wraca do
kontrolek mapy, pozostawiając natywny panel w jego stanie. Enter na kraju
pozostaje odczytowy; nie wybiera kraju i nie rozpoczyna kampanii.

## Testy i instalacja

Core **8ADAC5B6612AE7141FFCB7D8E6A06FF7350042635E106F8413FA3A1E3158141C**
i ProductionProbe z Werror. Celowane **2666 PASS**:
Vars69/content246/binding271/activation33/source232/catalogue21/
transport1418/controller376. Obejmują kolizje i pomijanie innych wartości,
sprzeczny Vars/GUI, races, jedyny Toggle i kolejność ACK, source opóźnione,
inne GameLobby/listę, timeout przed późnym ACK i pauzę/fokus.
Pierwsza próba fixture nie dostarczyła runtime typu375 do wcześniejszego
transytywnego include; druga miała zbyt krótką syntetyczną granicę kolizji.
Poprawiono tylko fixtures i wykonano przebieg po poprawkach. Bez EU5,
nativegetterów i NVDA. Nie powtarzano niezmienionych geo/names/tree/input.

**Przygotowany, jeszcze niezainstalowany.** W grze nadal CoreF88; przed
wymianą konieczne zamknięcie, niezależne zeroEU5, exactEXE/manifest4
i zweryfikowana kopia F88. Proxy2s/60s narrow, brak OCR/news/stałego
pomocnika i kwarantanna SI_INPUT_ACTIONS_ENABLED=0 pozostają.

Następny krok: instalacja po zamknięciu, świeża jednorazowa zgoda terminalowa
na start bez prefix, następnie próba Enter listy → drzewo z NVDA.
Żywe native formatowanie nazw i powrót zainstalowanej poprawki menu nadal
wymagają oceny użytkownika. Nie wybierać kraju ani rozpoczynać rozgrywki.
