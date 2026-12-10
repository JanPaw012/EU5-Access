# Diagnostyka pierwszej odmowy listy witness — 19 października 2026

To rozszerzenie metadanych, bez naprawy odczytu tooltipu. Kod i fixtures są
zamrożone po niezależnym review. Ten etap dokumentacyjny nie uruchamia
kompilacji, testów ani pomiaru gry; wynik celowanego buildu zapisuje root.

## Co ustalił V45

[Pierwszy odczyt V45](../build/reports/tooltip-child-evidence-45604-134368441771887268-91C9-20261019-v45-20261019-011819-8337331.txt)
ma pełny guard sesji45604/creation134368441771887268, EXE i installed91C9
przed/po. Rodzic inline dał1segment/1link. Oba dzieci przeszły bind/register/
Show, po czym odmówiły w WAIT_WITNESS6: `witness_result7=TNF_LIST_CHANGED`,
`witness_stage5=TNF_SNAPSHOT_LISTS_BEFORE`. To pierwszy odczyt obu list
przez `tnf_lists_current(o,-1)`, przed sprawdzeniem ready i capture.

Konkretny warunek oraz rodzaj listy pozostają **nieznane**:91C9 nie ma nowych
trzech pól. Pierwszy wpis zachował oba zaobserwowane TID13564/HWND, drugi
zera; wejście callbacku nie dowodzi ukończenia jego guardów lub capture.
`frame_reason4` pochodzi z późniejszego disarm. Stage141 i factory13/20µs
nie wskazują odmowy fabryki. Zmiana nagłówka, entry/tail lub pending są
możliwymi gałęziami kodu, nie ustaloną przyczyną tego pomiaru.

## Znaczenie nowych pól

[Observer](../native/tooltip_natural_frame.inc) przekazuje do
[providera](../native/tooltip_natural_provider.inc) wyłącznie liczby:
`witness_list_kind`, `witness_list_reason`, `witness_list_mask`.
Kind0 oznacza brak zatrzaśniętej odmowy listy,1 listę pre pod
`*(context+430)`,2 listę post pod tym właścicielem+48h. Zera nie potwierdzają
gotowości klatki. Reason to `TnfListReason`; READ oznacza FALSE z istniejącego
odczytu, bez wnioskowania o wartości nieodczytanego pola.

| Reason | Dokładny warunek |
| --- | --- |
| 0 | NONE, brak odmowy |
| 1 / 2 | odczyt właściciela430 / niedozwolony wskaźnik właściciela; wynik TNF_IDENTITY |
| 3 / 4 / 5 | odczyt array / capacity / count nagłówka |
| 6 / 7 / 8 / 9 | count>65536 / capacity<count / capacity>65536 / count==0 |
| 10 / 11 | niedozwolony array / przepełnienie zakresu count×48h |
| 12 / 13 / 14 / 15 | odczyt cursor18 / end1C / pending30 / pending!=0 |
| 16 | callback cursor>=count |
| 17 / 18 / 19 | dawny entry przed array / złe wyrównanie48h / indeks poza count |
| 20 / 21 / 22 | odczyt własnego ID / niezgodny ID / odczyt własnego funktora |
| 23–26 | powtórna próbka własnego wpisu: odczyt ID, funktora, VT, invoke |
| 27–30 | próbka ostatniego wpisu: odczyt ID, funktora, VT, invoke |
| 31 / 32 / 33 / 34 | odczyt własnej VT / niezgodna VT / odczyt invoke / niezgodny invoke |
| 35 / 36 / 37 / 38 | odczyt function / niezgodna function / odczyt opaque / niezgodny opaque |
| 39 / 40 / 41 | callback cursor!=index / end!=count / własny pre nie jest ostatni |
| 42 / 43 | poza callbackiem cursor!=0 / end!=0 |
| 44 / 45 | ponowny odczyt array / array zmieniony |
| 46 / 47 | ponowny odczyt capacity / capacity zmieniona |
| 48 / 49 | ponowny odczyt count / count zmieniony |
| 50 / 51 | ponowny odczyt cursor / cursor zmieniony |
| 52 / 53 | ponowny odczyt end / end zmieniony |
| 54 / 55 | ponowny odczyt pending / pending!=0 |
| 56 | BASELINE: niezgodność z zachowanym kompletnym TnfList |

Reason16 i39–41 opisują wspólną gałąź callbackową helpera; bieżący consumer
nie wchodzi w nią. Callbacki używają wariantu z NULL i nie publikują tych
diagnostyk. Reason41 zachowuje wynik TNF_NOT_LAST; pozostałe odmowy listy
poza1/2 zachowują TNF_LIST_CHANGED.

Maska jest zerem poza BASELINE56. Wtedy jest sumą bitów niezgodności:
1=list,2=array,4=capacity,8=count,16=index,32=entry,64=functor,128=stamp.
Wszystkie osiem składników jest już dostępne po pełnej walidacji wpisu,
route i powtórnym nagłówku/cursor/end/pending. Maska nie powstaje z zer
po niewykonanych odczytach ani nie eksportuje adresów/funkcji/payloadów.

## Czas życia i niezmieniony kontrakt

`tnf_snapshot` zatrzaskuje pierwszy lokalny błąd listy do
`snapshot_list_failure` pod istniejącym lockiem obserwatora. Następne
snapshoty, callbacki, hidden-reader i disarm nie zastępują pierwszej przyczyny.
Provider kopiuje kind/reason/mask wraz z pierwszym fatalnym witness przed
abort/Hide/disarm/settle. Inicjalizacja zeruje stan; `tnp_rearm` zeruje oba
zestawy pól pod lockiem, dopiero po bezpiecznym zakończeniu żądania.

Każdy dawny read/compare ma osobny kod w tej samej kolejności short-circuit.
Nie dodano RPM, skanów, native calls, rejestracji ani akcji. Wyniki, guardy,
waitability, rebaseline i TTL pozostają bez zmian. TNF_LIST_CHANGED nadal
jest fatalny w WAIT_WITNESS. Ta diagnostyka nie akceptuje starej klatki.

[Logger](../native/tooltip_access.inc) dopisuje3×`%u`.
[Wspólny reader](../tools/Read-EU5TooltipEvidence.ps1) dopuszcza wszystkie
trzy pola albo ich brak, wyłącznie wewnątrz dawnego sześciopolowego witness;
zakresy to kind0..2, reason0..56, mask0..255. Stare logi i91C9 są zgodne.
Frozen NoClobberV45 i historyczne raporty pozostały nietknięte.

Statyczny konserwatywny maksymalny rozmiar wiersza wynosi1656B z CRLF przy
32B na stage i pełnych szerokościach liczb; bufor ma2048B. Niezależnie od
limitu64wierszy, przed każdym WriteFile pozostaje sprawdzenie
`used <= 65536-logged_bytes`; po udanym zapisie licznik zwiększa się o written.
Limit pliku64KiB nie wynika wyłącznie z liczby wierszy.

## Niezależne instrukcje walkera

[Nowy raport instrukcyjny](../build/reports/frame-walker-reset-instructions-20261019-20261019-013514-595519-317706a3.json)
pochodzi z lokalnego Capstone5.0.6 i exact EXE C0DB…3683EF zgodnego przed/po.
Ograniczony zakres3168680..316881A ma410B, w tym tail31687A9:71h.
Alias argumentu RCX→RBX pod316868A pozostaje ważny do zapisu.
Pod3168806 występuje unikalne zerowanie QWORD pod+18, obejmujące cursor18
i end1C. Sprawdzony bounded CFG dowodzi, że zapis poprzedza jedyny osiągalny
normalny RET; po nim nie ma call ani zapisu poza stosem. Nie badano ciał
callees ani wyjątkowego unwind. To nie jest pomiar runtime.

Wcześniejsza pełna Ghidra3168680:19A w TEMP
`tooltip-native-post-update-and-canvas-20261008.txt` jest odrębnym źródłem.
Nowy run nie uruchamiał Ghidry ani gry. Potwierdza normalne idle0/0;
nie wskazuje, która klauzula listy odmówiła w V45. Pending30 jest drenowane
na wejściu walkera, więc ten dowód nie zapewnia jego zera po późniejszych
callbackach. Nie uzasadnia zdjęcia żadnej bramki.

## Zakres przygotowanych fixtures

[Frame fixture](../tools/tooltip_natural_frame_selftest.c) obejmuje27 miejsc
read-failure dla każdej listy, osobne niezgodności nagłówka/entry/route/
cursor/end/pending/baseline i ponownego odczytu. Porównuje liczbę odczytów
API legacy i diagnostycznego przy tej samej odmowie. Sprawdza pierwszy
consumer latch mimo późniejszego callbacku, innej odmowy i disarm;
rozszerzenie przewiduje256 dodatkowych CHECK według statycznego zliczenia.

[Provider fixture](../tools/tooltip_natural_provider_selftest.c) wzmacnia
istniejącą rzeczywistą odmowę count1/capacity0: kind1/reason7/mask0 pozostaje
po cleanup i TNF_INACTIVE, bez dodatkowego bind/Show/Hide/read, a rearm zeruje
diagnostykę. [Schema fixture](../tools/Test-EU5TooltipWitnessListSchema-20261019.ps1)
ma64 przypadki kompatybilności stary/91C9/nowy, granic zakresów oraz odmów
partial, kolejności, duplikatów i pól prywatnych. Pobiera rzeczywisty regex
jako dane, bez wykonania top-level readera. Autor raportu nie uruchamiał
tych fixtures; review nie jest wynikiem testu ani potwierdzeniem NVDA.
