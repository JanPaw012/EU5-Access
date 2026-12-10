# Alt+T bez odpowiedzi na Podsumowaniu — 18 października2026

## Zamknięta Lista i odrzucony powrót — próba6ABA

Użytkownik po wyborze Anglii nie mógł opuścić lokalnej Listy: klawisze
dawały odmowę bieżącej listy krajów. [Log sesji38](../build/reports/social-profile-activation-33392-20261018-195709.txt)
potwierdził Select13 o19:50:31.077Z, Close request19:50:33.134Z i pełne
zdarzenie entry105/token7 dispatched7/native_rejection0 o19:50:33.241Z.
ACK nie wystąpił; od19:50:43.805Z kolejne jawne próby odmawiały stage1.
To nie utrata Tab ani dowód odmowy native disabled/pickera.

[PDB-free V38](../build/reports/lobby-list-close-state-33392-134368261512022434-6ABA-20261018-v38.txt)
przypiął PID33392/creation134368261512022434, EXE C0DB, Active manifest4,
wszystkie cztery pliki i załadowany Core6ABA przed/po. Trzy spójne rundy
z final2: pełne pathKnownClosed1/Varsfalse, strictBack/List1, READ1,
typed row0, sourceheader/current1 i list_box.flags4028. Osobne pełne
source_load/final2 dały1714 krajów, jeden dokładny selected member i
member_current1. Źródło15–16ms/rundę; całość344ms/51732 RPM/671103B.
Bez nazw, getterów, wejścia, zapisów lub układu własnej DLL.
Sonda nie porównuje z zachowanym jobem/cache i nie rekonstruuje chwili ACK.

Statyka6ABA: actor ACK wymagał całego headera sprzed OPEN→CLOSED,
łącznie z list_box.flags; kontroler dodawał zgodność ze starym źródłem
Listy. Fixture obejmujący rzeczywisty path/Vars/source odtwarza
4020→4028: stary header/member słusznie odmawia, ale fizyczny powrót też
był błędnie blokowany. Następna próba toggle odmawia stage1, bo CLOSED
nie spełnia admission OPEN. Nie podmieniamy samego headera w starych danych.

Poprawka ECFF rozdziela kontrakty:

- Admission i HWND zachowują exact OPEN/header/binding oraz pełny native event.
- ACK wymaga tego samego owner/session/model/list/container, CLOSED/Varsfalse,
  pierwotnego wyboru kraju i dwóch świeżych zgodnych próbek, strictBack/List,
  fokusu, generacji i oryginalnego8s. Nie wymaga dawnego OPEN headera.
- Przed przekazaniem obszaru przygotowywane jest całe nowe źródło przez
  istniejący mpcf_open. Końcowy proof CLOSED/wyboru/gen/deadline poprzedza
  commit; stary flat/filter/names/tree/panel/overview zostają unieważnione.
  Nieudany odczyt zostawia pusty docelowy obszar; Tab udostępnia przyciski.
- Nowy świadomy Tab/ShiftTab/Escape przy już potwierdzonym CLOSED korzysta
  z podwójnego świeżego wyboru i strict, bez starego joba i nowego toggle.
  Nie potwierdza wstecznie poprzedniej akcji ani nie odtwarza klawisza.
- Konkretna odmowa Close nie jest natychmiast przerywana ogólną odmową
  stabilnej lokalnej Listy. Ostrzeżenia początkowego ładowania są osobną luką.

[Core Werror/siedem suites/4715 checks](../build/reports/list-closed-ack-artifact-ECFF4659A123-20261018.md)
PASS; independent review bez blockerów. Fixtures i pomiar V38 same nie
dowodzą poprawionego handoffu/NVDA na ECFF. Po instalacji ECFF i nowym
jednorazowym starcie39 użytkownik potwierdził przejście do zakładek po
wyborze Anglii i pojedynczym Tab. Tej udanej próby nie powtarzamy.
Następnie użytkownik potwierdził otwarcie panelu po Alt+T na Religii
podstawowej. Dziecko Tab→Enter na nazwie religii zakończyło się timeoutem;
nie ponawiano Entera, zlecono pozostawienie rodzica. Nie oznacza to jeszcze
zmierzonego etapu blokady providera lub publikacji. Bieżąca instalacja
i jeden następny krok wyłącznie w najwyższym STATUS.

## Wcześniejsza diagnoza oferty na AEFF

Na AEFF użytkownik potwierdził wybór kraju z Listy. Na Podsumowaniu
Królestwa Anglii lewy Alt+T nie dał żadnego komunikatu. Pod nagłówkiem
kraju był nieopisany „+1”, następna pozycja (być może władca) odmawiała
odczytu. Nie ponawiano zleconej próby tooltipu; nie uruchamiano kampanii.

Odczyt18:12:14Z sprawdził sesję37, dokładny EXE, manifest4, cztery własne
pliki i załadowany Core AEFF przed i po. [Własny log aktywacji](../build/reports/social-profile-activation-40996-20261018-181214.txt)
zawiera dwa `map_select_proof`: prepared1/started1/clear1/dispatched1/confirmed1,
result13 i125ms. Potwierdza przejście przez Clear oraz późniejszy strict proof
i świeży model selekcji; ocena NVDA potwierdza wynik użytkowy. Udanej selekcji
nie powtarzać. Nie ma pliku przygotowania ani żądania tooltipu tej sesji.

Statyka własnego kodu rozróżnia brak oferty, UNKNOWN/CONFLICT bindingu,
niegotową bramkę klawisza i skasowanie pending. Wszystkie występują przed
`tt_input_take` i nie muszą pozostawić preparation logu. Sam lewy Alt nie
kasuje bramki. Zdrowy Clear nie uruchamia settera błędu tooltipów.

Oferta Map wymaga m.in. workspace.announced, gotowej pozycji, rzeczywistego
czytelnego elementu, zgodnego panelu i strict powierzchni. Tylko licznik
overview_category wymaga katalogu/nazwy/licznika; zwykły TEXT religii ma
osobny wariant. Nie wolno utożsamiać historycznego item13 z dzisiejszą pozycją.
Bindings wymagają także pustego natywnego odbiorcy klawiatury i stabilnych
próbek. Brak logu nie dowodzi historycznie zgubionego T.

PDB-free [GUI4](../build/reports/tooltip-gui-gate-v4-40996-134368200738531885-AEFF-20261018.txt)
sprawdził dokładną sesję37/EXE/manifest4/cztery pliki/załadowany AEFF przed
i po. Trzy zgodne rundy/final2: list_known1/list_visible1, typed_row1,
strictBack0/strictList0, READBack1/READList1. Native focus118 i receiving4F8
są zerowe; binding FREE/stage COMPLETE,358 akcji/463 sloty, konfliktów0.
328ms/36270 RPM/244170B, bez wywołań gry, wejścia lub własnego modelu DLL.
To bieżący dowód blokady globalnego strict przed ofertą. Nie odtwarza
historycznie fizycznego T ani podświetlonego wcześniej elementu religii.

Wstępna własna sonda/PDB v1 odmówiła przed pomiarem symboli. Lokalny test
potwierdził zgodny SymPdb oraz tt_access/bramkę; opcjonalny zoptymalizowany
symbol pending nie istnieje. Sonda nie jest potrzebna do powyższej diagnozy.
Po zmianach typów Core nie kompilować jej bieżących offsetof przeciw staremu
AEFF. Bieżące sondy GUI/header nie czytają układu własnej DLL.

Select pozostaje na Liście; natywny wiersz SetLobbyCountry nie zamyka jej.
Tab zmieniał tylko własny obszar, pozostawiając fizyczną Listę i źródło
naturalnego tooltipu. Samo Clear może pozwolić jego odtworzenie w kolejnej
klatce. Nie rozszerzamy TTA do READ i nie uznajemy obcego popupu za własny.

Przygotowywane rozwiązanie: jawny Tab/ShiftTab/Escape z Listy przechodzi
przez oddzielny pin pełnego zdarzenia jej przełącznika i świeży ACK ukrycia,
Vars oraz niezmienionego wybranego kraju/źródła. Dopiero potem następuje
lokalny handoff. Nie ma drugiego Select, bezpośredniego Vars ani retry.
Zachowanie headera źródła po ukryciu zmierzono później w V38 powyżej. Sam gotowy
kod/fixture nie dowodzi zamknięcia w grze lub działania Alt+T.

Użytkownik potwierdził odczyt Zasad i ich opisu na AEFF. Próba wariantu
Prawa→Enter→Enter nie zmieniła wartości: Enter czytał stary opis. Statyka
wykazała, że idle BUSY kasował kierunek i potwierdzenie pomiędzy klawiszami.
Przygotowana poprawka zachowuje sam wybór/pin przy BUSY bez klawisza, bez
odnowienia15s. Fizyczny Enter podczas BUSY jest anulowany z komunikatem;
nie trafia do opisu lub odłożonej akcji. Rzeczywista przyczyna tej próby
nie jest zmierzona osobnym logiem; natywna zmiana nadal niepotwierdzona.

Wynik pomiaru nagłówka Anglii, kompilacji i jeden następny krok prowadzi STATUS.

## Nagłówek i odmowy w bieżącej sesji

[HeaderV1](../build/reports/country-header-metadata-40996-134368200738531885-AEFF-20261018.txt)
ma trzy spójne rundy/final2:164 węzły/12 pozycji nagłówka, opublikowano
metadane pierwszych6. Item1: dokładna ścieżka
`0/0/1/1/0/0/4/1/0/2/0/0/1/0/1/0/0`, poprawne `+N` bez etykiety.
Item2: stara dokładna ścieżka władcy/regenta, publiczny raw odczytany
stabilnie142 UTF16/143 UTF8; parser0, marker79hex, path_current1.
To odmowa formatu, nie utrata ścieżki lub niedostępna pamięć.
Nadal list_visible1/Vars selected1, typed_row1 i strict0/READ1; użytkownik
po zamknięciu Zasad otworzył Listę i ponownie wskazał Anglię. Ten pomiar
nie jest próbą odwrotną ukrytego headera.438ms/71379 RPM/815544B,
bez PDB/odczytu Core, getterów, wejścia lub zapisu do gry; EXE/manifest4/
pliki/moduł zgodne przed i po. Nazw i wartości nie zapisywano.

Źródła zasobów dokładnego EXE: `textformatting.gui`472/482/492 definiuje
`regnal_name`, `lastname`, `suffix_name` jako style font/color/size;
`character_names_l_polish.yml`10/12–14 używa rodziny części nazwy.
`multiplayer_lobby.gui`2057/2062/2066/2070 wiąże gałąź vassalizing,
pięć flag i nadmiar size−5; `diplomacy_lateralview.gui`2232–2245 oraz
`cards.gui`4493–4502 ustalają końcówkę ścieżki.
Nowa etykieta to „Dodatkowe państwa zależne”, nie liczba wszystkich relacji.
Oba czyste parsery publicznego panelu i dokumentu TT dodają wyłącznie trzy
rozpoznane style; nie zmieniają targetu/headera odnośnika ani reguł resolvera.
Nie są czytnikami edytorów lub prywatnych pól. Nieznane/niedomknięte
znaczniki nadal odmawiają.

[HeaderV2](../build/reports/country-header-metadata-40996-134368200738531885-AEFF-20261018-v2.txt)
potwierdził na wciąż załadowanym AEFF, bez wymiany DLL: trzy spójne rundy
header/surface z final2. Item2 raw142/143 pozostał identyczny; nowy czysty
parser daje28 znaków, readable1/parse1/path_current1/item_current1.
Maska839hex zawiera skończony bit lastname800 oraz rozpoznane style/reset/
CHARACTER, bez unknown40. Item1 ma label_kind14 (nowa znana własna etykieta),
readable1 i zachowany literal+N.547ms/71379 RPM/815544B, bez wartości tekstu
w raporcie. Sesja/EXE/manifest4/pliki/moduł zgodne przed i po. To potwierdza
nowy parser na rzeczywistym źródle, nie odsłuch lub odczyt tooltipu władcy.

Użytkownik zgłosił kilkanaście prób Escape z Zasad i przypadkowy odrzucony
Losowy kraj. [Własny log19:22:28Z](../build/reports/social-profile-activation-40996-20261018-192228.txt):
tokeny40–49/entry117 odmowaACT_DISABLED9 przed native/repeat/dispatch;
token50 pełny event i DISPATCHED7,79ms. Jedna odmowa request stage2/view4.
Nie jest to dowód źle naciśniętego Escape ani samego TTL. Dwa pozostałe
powody to wynik native Block32921B0 albo brak obu ModeCE0110. Dotychczasowy
log ich nie rozdziela. Nowy numeric `native_rejection` zapisuje istniejący
wynik po powrocie aktora, bez nowych wywołań:1 blocked,2 ModeNone,
3 picker innego kontekstu,4 special,5 root mismatch,0 przeszedł,UINTMAX
brak obserwacji. Warunki disabled/occlusion pozostają bez zmian.

[Log19:26:48Z](../build/reports/social-profile-activation-40996-20261018-192648.txt)
po odmowie sortowania: latest Name entry124/token61 maACT_OCCLUDED3,
state15/tree31ms, bez native/repeat/dispatch. To inna bramka niż Rules9;
nie ma dowodu, czy zasłaniał special czy root pick. Nie omijać jej przez
bezpośrednie Sort ani uznanie naturalnego tooltipu za przezroczysty.
Oba odczyty własnych logów przypięły sesję/EXE/manifest4/pliki/moduł AEFF
przed i po. Prób native nie ponawiano przez asystenta.

Istniejące instrukcje i Ghidra32921B0/CE0110 wykluczają hipotezę zerowego
primary.point: Block czyta z eventu jedynie button+14; Mode nie otrzymuje
eventu. Nie zmieniono fundamentu kliknięcia na podstawie tej hipotezy.
