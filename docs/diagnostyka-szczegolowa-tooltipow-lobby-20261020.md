# Szczegółowa diagnostyka tooltipów i lobby

20 października 2026. Pierwszy etap zaakceptowanego planu, na bazie 17D9.
Zmienia pomiary, nie warunki dopuszczenia odczytu lub akcji. Naprawy
zależne od pomiaru nadal czekają na rozstrzygające dane z gry.

## Zakres

- `tooltip_trace.h`: agregaty przypisane do żądania, fazy i miejsca odczytu.
  Pełny proof liczony jest dopiero przed odtworzeniem źródła MAP;
  wcześniejsze odmowy i memo mają odrębne liczniki. Zakresy mają
  identyfikatory; maksimum proofów, liczba i rozmiar zależności oraz
  czas final2 są osobne. PRE i POST mają własne wiersze.
- Pierwsza i ostatnia szczegółowa odmowa są oddzielone od pierwszego
  i ostatniego wyniku granicy zakresu. Zapis zawiera epokę, klatkę,
  indeks węzła/VT, właściwość i kategorię, etap czytnika oraz
  powód/indeks/przebieg final2. Wrapper nie zastępuje szczegółowej
  przyczyny z tego samego zakresu.
- Koszt semantyki, proofu i final2 jest inkluzywny. Nie sumować
  go jako rozłącznych czasów. Czasy faz providera obejmują
  oczekiwanie i sprzątanie wraz z pracą wykonywaną w tych fazach.
- Callbacki aktualizują tylko ograniczone struktury liczbowe, bez
  plików i formatowania. Eksport po wycofaniu żądania, bez aktywnych
  callbacków, przy zgodności serialu providera i żądania.
- Zasady/Zestawy: lokalny identyfikator zamiaru przed requestem,
  odmowa kontrolera/przygotowania, serial requestu, aktor i świeży ACK.
  Odczyt Zasad rozdziela serial, fokus, snapshot, widok, tożsamość
  zadania, binding, powierzchnię i końcową kontrolę zależności.
- Zestawy: po istniejącym NativePick odmawiającym zamknięcia zapis
  metadanych trafionego widgetu i maksymalnie ośmiu przodków.
  Bez dodatkowego Pick, kliknięcia lub zdarzenia klawiaturowego.
- Mapa: przy niedopasowaniu nazwy identyfikacja okna, źródła i przodków.
  Skrót publicznego identyfikatora GUI według istniejącego tagged CString
  `+198`; bez treści `TEXT+3C8`, edytorów ani nazw zestawów.
  Metadane mają dwa końcowe sprawdzenia. Brak stabilności oznacza
  niedostępność, nigdy zgodę na aktywację.
- Diagnostyka Mode nadal uruchamia się tylko po rzeczywistej odmowie.
  Nie wymuszamy dialogu wielokrotnym Escape.

## Format

`%LOCALAPPDATA%\EU5Access\tooltip-detail-PID.txt`: `v=2`, maksymalnie
16 żądań w procesie. BEGIN podaje serial i częstotliwość QPC.
`scope` to agregaty faza/miejsce. `failure last=0/1` oznacza
pierwszą/ostatnią przyczynę wewnętrzną, `last=2/3` pierwszą/ostatnią
odmowę granicy zakresu. `provider` obejmuje wszystkie 17 faz.
END podaje liczbę wierszy. Brak END oznacza niepełne dane.
`dropped` liczy zapisy odrzucone przez zajęty zamek diagnostyczny.

`TooltipDetailSchema.ps1` odrzuca nieznane pola, błędne liczby,
duplikaty, pomieszane seriale i niezgodne zakończenia. Nie scala
kosztów zagnieżdżonych. Czytnik sesji sprawdza hash schematu
z metadanych artefaktu przed odczytem i po nim.

Fazy śladu: 0 aktor, 1 PRE, 2 POST, 3 worker, 4 poza zakresem.
Miejsca: 0 ogólne, 1 źródło, 2 normal-current, 3 snapshot, 4 klatka,
5 semantyka, 6 treść ukryta, 7 runtime, 8 arm, 9 sync. Nie każde
miejsce musi wystąpić. `reader_step` 1–11 rozdziela kontrolę klasy
i dispatchy, 20–25 odczyt i dopuszczenie właściwości.
Brak szczegółowej klauzuli w konkretnej gałęzi pozostaje luką
do jednego celowanego pomiaru; nie uprawnia do zgadywania kontraktu.

## Uzupełnienie danych 17D9

[Raport15:16:44 UTC](../build/reports/tooltip-read-cost-evidence-49028-134369820776835771-20261020-151644-3720419-f8309da8856e4eba93b0e3713cf516a4.txt)
zawiera `map_popup_diagnostic clause=22 node=3`, known123,
root/special flags4120 i jeden jawny kandydat. To niedopasowanie
odczytanego identyfikatora okna, nie nieudany odczyt48/49/50.
Tożsamość okna pozostaje nieznana. Nie wnioskujemy o ładowaniu
ani modalności; jednorazowe ostrzeżenie potwierdził użytkownik.

## Artefakt E18C i weryfikacja techniczna

- Core `E18C72DE3CE6F4DF245F6B07E5776808E0D87F088017CED89FC326BBE77F84D5`,
  image9818112. [Metadane](../build/reports/lobby-stabilization-artifact-E18C72DE3CE6-20261020.json),
  SHA `07D71C242A140FEFFA64CED470D2DAA2CA1D0ACB7B0773B19EECAAC4E574F9AC`.
- Core Werror; 18 zestawów C10851 i parsery500 = **11351 PASS**.
  Nowe próby obejmują rzeczywisty wrapper callbacków: obcy serial,
  nieaktywny obserwator, błąd wątku i przywrócenie TLS; rzeczywisty
  `read_once_boundary`: odmowa w drugim przebiegu final2; formatter,
  brak dziedziczenia śladu i zmiana metadanych w każdej końcowej próbce.
- [Audyt](../build/reports/lobby-detail-audit-E18C72DE3CE6-20261020.json):
  440 hashów, 38 checkpointów PASS. Sprawdzenia bez zmienionych
  zależności zachowano po kontroli hashów; bez ich ponownego uruchamiania.
- Pierwsza kompilacja w piaskownicy nie mogła zapisać plików Zig.
  Po zgodzie kompilacja poza nią; jeden błąd fixture kontrolera Zasad
  poprawiony i wymagane jednostki ponownie zbudowane. Nieudane próby
  nie opublikowały DLL ani nie dotknęły instalacji.
- Instalacja20 października18:14 lokalnie: closed/EXE1.0/C0DB/manifest4/
  pliki4/backup PASS. Kopia17D9 i manifestu:
  `build/inprocess-backups/20261020-181446-556-tooltip-detail-86980dcc/`.
  Start jest osobnym etapem z nową jednorazową zgodą.

[Start51](../build/reports/tooltip-detail-start-20261020-51.json) po osobnej
jednorazowej zgodzie17:30:38 UTC potwierdził loadedCoreE18C/EXE/manifest4/
pliki4, PID13884/creation134369910404139888. Start51 zużyty.
Wyniki prób GUI/NVDA opisano poniżej. Wspólna faza pomiarów jest zakończona;
gra nie jest już potrzebna do pracy statycznej.
Powyższe testy potwierdzają diagnostykę i brak wykrytej regresji
w fixtures, nie naprawę gry.

## Pierwsza próbka runtime — Grafika

20 października: użytkownik potwierdził odczyt treści tooltipu po Alt+T
na zwykłej opcji Grafiki. Nie wymagamy powtarzania udanej próby.
[Odczyt17:35:28 UTC](../build/reports/tooltip-read-cost-evidence-14832-134369911951335912-20261020-173528-4462652-65750c66ce1d4100815a595e0db4177f.txt)
potwierdził E18C, zgodny EXE, manifest i cztery pliki przed/po.
Rzeczywista tożsamość mierzonej sesji to PID14832/creation134369911951335912;
nie utożsamiać jej z PID13884 uchwyconym przez launcher start51.
Przyczyny zmiany procesu nie ustalano.

Log zawiera trzy poprawnie zakończone ROOT200/228/244 tego samego źródła:
elapsed719/469/422ms, nodes32, segments2, length109, links0, speech1.
To metadane, bez treści tooltipu. Użytkownik potwierdził odsłuch; sam
speech1 nie zastępuje oceny NVDA. Wszystkie trzy raporty v2 są kompletne,
z poprawnym serialem i END, dropped0.

W POST widoczne są także przejściowe odmowy pary i brak PRE podczas
kończenia obserwacji. Nie uniemożliwiły tych odczytów i nie stanowią
potwierdzonej przyczyny błędów lobby. Czasy semantyki POST to odpowiednio
33,300/25,262/26,392ms, inkluzywne. Liczniki pełnych proofów MAP są tutaj
zerowe, ponieważ źródło pochodzi z Ustawień; nie oznacza to braku walidacji
Ustawień. Istniejący profil wskazuje source_calls53/51/49 i source_us
21706/17999/15464. Nie przenosimy tych wyników na źródło MAP.

W chwili zapisania pierwszej próbki nie zmieniano kodu, instalacji lub
konfiguracji ani nie uruchamiano testów. Dalsze wyniki tej fazy są poniżej.

## Zakończona faza pomiarów E18C

Ta faza jest zakończona. Użytkownik został poinformowany, że EU5 nie jest
już potrzebna i można zamknąć ją zwykłym sposobem. Nie potwierdzono
zamknięcia procesu. Nie wysyłano klawiszy ani nie ponawiano akcji przez
asystenta. Wszystkie poniższe odczyty potwierdziły bieżący PID14832/
creation134369911951335912, E18C, EXE, manifest i cztery pliki przed/po.

### Religia i koszt

[Raport17:42:23 UTC](../build/reports/tooltip-read-cost-evidence-14832-134369911951335912-20261020-174223-9175923-1bd8f1a39da94bfa9ab5dfa03a014acb.txt).
NVDA: timeout dziecka Religii. ROOT3113 tekstu elementu ukończony891ms,
jedna sekcja i jeden odnośnik. CHILD3116: timeout UI2422ms, retired2516ms,
source_calls149/source_us764635, actor_us1679974, final_us211478,
full_proofs81/memo355. Żądanie pozostało w WAIT_WITNESS, sync31 rearmed,
PRE0/POST20. Szczegółowy ślad jest kompletny i dropped0.

63 zakresy, 62 pełne proofy wewnątrz nich oraz 19 poza zakresem;
maksimum jednego pełnego proofu w każdym zakresie. Zagnieżdżony normal
wewnątrz snapshotu przejmuje proof rodzica (licznik według miejsca
nie musi równać się liczbie zakresów tego miejsca). Wzrost liczby
proofów wynika z wielu zakresów i wejść poza nimi, nie z wielokrotnego
proofu wewnątrz pojedynczego zakresu. Osiem prób snapshotu, sześć
pominiętych wybudzeń. Nowy POST kończący się odmową nadal uruchamia
pełny snapshot mimo ready0 — potwierdzony kandydat zbędnej pracy.

POST: początkowa zmiana listy, następnie reader CLASS/step9/node0,
VT656D6E8 — niedopuszczona metoda apply. Końcowa odmowa zakresu to
SCOPE_SAMPLE, nie final2. Odczyt PE zgodnego EXE wskazał dla tego VT
slot70=30E1E90, slot78=312F780 (pdata1C4), slotC8=AE3000.
312F780 nie występuje na liście `tnr_classify.apply_rva`. To konkretna
niezgodność czytnika; przed poszerzeniem klasy wymaga kontraktu Ghidry
i sprawdzenia instrukcji. Odczyt PE nie jest Ghidrą ani pomiarem wywołania.

Czasy faz providera: START299,458ms, WAIT_INITIAL26,239, BIND228,823,
REGISTER212,114, ARM126,194, SHOW60,406, WAIT_WITNESS635,207,
SYNC_PAIR396,713. Pozostałe fazy obejmują Hide, drain i settle.
Czasy proofu/semantyki/final2 są w nich zawarte, nie należy ich dodawać
do czasu faz. Dokument nie doszedł do odczytu treści (READ0).

### Dyplomacja i pozostałe luki

[Raport17:43:38 UTC](../build/reports/tooltip-read-cost-evidence-14832-134369911951335912-20261020-174338-1468304-48ee95911a0f491b808767b8eb16b02f.txt).
NVDA: również timeout. Dwa zachowane ROOT4734/4736, różne źródła:
126/147 pełnych proofów,220/195 memo,347554/258547µs final2,
21/33 snapshoty i15/22 pominięte wybudzenia, max1 proof/zakres.
Poza zakresem35/29 proofów. PRE0, POST odpowiednio5/20.

ROOT4734: końcowa granica nieudanej próbki zachowuje node10,
VT657F3A8, property415=19F, category0, reader_step23 — gałąź
nierozpoznanej właściwości. Szczegółowa ostatnia przyczyna została
później zastąpiona przez ENV podczas kończenia żądania. Tego brakującego
rekordu nie odtwarzamy z domysłu; niezależne pole granicy wskazuje
konkretny etap i własność do badania natywnego konsumenta.
ROOT4736: pierwsza wewnętrzna odmowa to MODEL6/node0/VT6315CE8,
nie CLASS. reader_step11 jest ostatnim zakończonym krokiem klasyfikacji,
nie szczegółową klauzulą modelu. Brakuje rozdzielenia gałęzi
tnr_models_stamp/bindings/section i konkretnych pól modelu. Nie dopuszczać
nieznanych tagów modelu bez celowanego pomiaru i kontraktu.

### Zestawy i powrót Zasad

[Zestawy17:44:41 UTC](../build/reports/tooltip-read-cost-evidence-14832-134369911951335912-20261020-174441-6873045-eca432647eb64844b2fb87fcb4b34315.txt).
OPEN1: intent1/request1/token27, aktor7 i świeży ACK shown1.
CLOSE2: intent2/request2/token28, aktor3/RootPick, wiek31ms; dispatch
nie nastąpił. Trafiony widget VT631BF20, osiem stabilnych przodków
przez VT630F7E0/630FE00/6315CE8 do korzeni VT6566B50. Nie należy on
do zamykanego przycisku Zestawów; name_known0. Tożsamość publicznego
identyfikatora nadal niedostępna. Nie dowodzi to jeszcze błędnej
transformacji punktu ani uprawnienia do pominięcia Pick.
Użytkownik potwierdził powrót awaryjny Ctrl+Shift+F12 → Escape →
Ctrl+Shift+F12 i Tab. Nie jest to sukces odrzuconego CLOSE2.

[Zasady17:46:23 UTC](../build/reports/tooltip-read-cost-evidence-14832-134369911951335912-20261020-174623-9299890-c2dfa7af3f324cebb1a38359226aeebb.txt).
Pojedynczy Escape: intent3/kind1/event1/request0/state0/busy1,
owner1/read_owner1/read_job1, generation2/key_generation2, wiek47ms,
focus_known1/focus1, environment_known0. Wnętrze odczytu ukończone
(read_stage0); final2 reason6/index967/pass2. Istniejąca klasyfikacja
mrr_finish przypisuje BUSY tylko zmianie zarejestrowanego frame/update,
zatem bieżąca odmowa nastąpiła na znanym BUSY klatki, przed requestem.
Nie było nowej odmowy Mode ani potrzeby wymuszania popupu potwierdzenia.
To dowód dla zaplanowanego przygotowania Escape READY/BUSY/REFUSED
w300ms od pierwotnego klawisza, bez ponawiania natywnej akcji.

### Lobby i fokus

Użytkownik nie usłyszał w tym wejściu ostrzeżenia o niepotwierdzonych
kontrolkach. Wystąpiło tylko krótkie oczekiwanie na przyciski mapy,
po którym były dostępne. Nie powtarzano wejścia do lobby i nie
przenosimy tej obserwacji na inne epizody lub historyczną klauzulę22.
Zamknięcie tooltipu Grafiki po przejściu do innego okna jest zgodne
z uzgodnionym unieważnianiem stosu po utracie fokusu.

Wspólna sesja dostarczyła powyższych przyczyn. Następna implementacja
czytnika i zbiorczy audyt klas są w [raporcie wspólnych klas](tooltipy-wspolne-klasy-20261020.md).
Pozostałe luki mają otrzymać celowane pomiary. Nie ponawiamy udanej
Grafiki ani nie wracamy do ogólnej wersji diagnostycznej całego lobby.
Brakujący ABI/binder wymaga celowanej Ghidry przed zmianą aktywacji.

Nie zwiększono timeoutu, nie zmieniono final2 ani synchronizacji.
Nie dodano alternatywnego Escape, kampanii lub edycji zestawów.
Do przygotowania i testów technicznych uruchomiona gra nie jest potrzebna.
