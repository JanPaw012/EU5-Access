# Odmowa drzewa po wyborze kraju — 4 października 2026

Raport dotyczy próby rdzenia **75CC** w PID **33040**, creation
**134355453247294291**. Użytkownik zgłosił: pierwsza próba otwarcia drzewa
zakończyła się błędem, druga otworzyła drzewo, a po wyborze kraju ponownie
pojawiła się odmowa. To ocena obsługi z NVDA w tej sesji, nie wynik fixture.
Nie rozpoczęto kampanii w ramach tej diagnostyki.

## Dowody i pochodzenie

- [Aktywacje PID33040](../build/reports/social-profile-activation-33040-20261004-000521.txt).
- [Świeży produkcyjny stan mapy](../build/reports/map-tree-failure-production-33040-20261004.txt).
- [Własny mailbox 75CC i porównanie ze świeżym stanem](../build/reports/country-mailbox75-tree-failure-33040-20261004.txt).
- [Położenie własnego mailbox w rdzeniu 75CC](../build/reports/own-75CC-mailbox-location-20261004.txt).

Obie sondy odczytowe potwierdziły zgodny EXE; produkcyjny kontrakt dotyczy
SHA256 **C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF**.
Pomiar mailbox był dodatkowo ograniczony do własnej DLL o SHA256
**75CC10C1957F53824F38F4C51A5DF8B19459D13E1C7E7B7200B6076A3F774396**.
Próbki były stabilne. Sondy raportują `native_calls=0`, brak payloadów tekstu
i prywatnych danych oraz brak skanowania sterty. Dotyczy to sond, nie
wcześniejszego przygotowywania nazw przez formatter na wątku HWND.

Własny mailbox ma RVA **0xC3148**, rozmiar **41056** bajtów; funkcja własnego
odczytu ma RVA **0x36A60**. Ustalenie pochodzi z listingu instrukcji własnego
rdzenia i odwołań RIP, **nie z Ghidry**. Raport wskazuje trzy bezpośrednie
odwołania do początku mailbox w instrukcjach `36B27`, `36B48`, `36B6B` oraz
odwołanie `36B72` do jego części pod `C63B0`. Adres nie jest kontraktem dla
innego hasha DLL. Wcześniejsze kontrakty natywnych metod EU5 ustalone
Ghidrą i sprawdzone instrukcjami pozostają odrębnym źródłem i nie zostały
zmienione przez ten pomiar własnej DLL.

## Co zostało zmierzone

Log aktywacji zapisuje rzeczywiste otwarcie listy: token **4**, id **105**,
wynik **7** na wątku HWND **9988**, a około **73 ms** później
`map_list_visibility_confirmed`. Kolejne zapisy id **107**, m.in. tokeny
**5**, **160**, **543**, mają wynik **12**, czyli `ACT_MAP_READ`. Token **544**,
id **108**, ma wynik **13**, czyli `ACT_MAP_SELECTED`, również na HWND9988.
Logi używają czasu UTC. Wynik odczytu batcha i wynik wyboru nie dowodzą, że
następny workerowy odczyt drzewa był aktualny ani że jego zapowiedź została
usłyszana.

Późniejsza sonda produkcyjna potwierdziła gotowy, stabilny dokument mapy,
trzy kontrolki oraz rzeczywiście otwartą listę. Pełne źródło miało **1714**
krajów. Publiczny wybór rozwiązywał się przez typowany provider do kraju
z pełną referencją **0xCB**, zgodną z rekordem w CountryDB. To metadata
tożsamości; sonda nie oceniała grywalności i nie wywoływała native wyboru.

Własny ostatni batch był kompletny i gotowy: serial **539**, `first=1713`,
`count=1`, `completed=1`, `ready=1`. Zachowany i świeży nagłówek źródła
były **bitowo identyczne**: różnic bajtowych było **0**. Osobne grupy
rzeczywistego źródła i `list_box` również były zgodne. `list_box` zachował
flags **0x4020**, obie alpha **0x3F800000** i count **3**. Raport końcowego
batcha zachował liczbowy `stage=26`, `name_kind=2`.

Jedyna różnica między dokumentem w mailbox i świeżym `MapDocument`
znajdowała się pod offsetem **12860**: `Vars.generation` zmieniło się
z **2** na **3**. Łącznie różnił się **jeden bajt** dokumentu; inne jego
bajty były zgodne. Publiczna wartość `Vars` dla `tab/country_list` oraz
tożsamość słownika były zgodne w tym porównaniu. Nie jest to historyczne
porównanie referencji wybranego kraju z momentem pierwszej odmowy.

Ostatni element batcha, source index **1713**, miał stabilną tożsamość,
`member_current=1`, zachowaną i świeżą geografię oraz `geo_equal=1`.
Obecność cache nazw kraju, kontynentu i podkontynentu potwierdzono bez
odczytu ich treści. Ten wynik dotyczy ostatniego elementu; nie zastępuje
ponownego sprawdzenia wszystkich 1714 elementów przy kończeniu drzewa.

Sonda odczytała również aktualne tablice virtual geografii. Slot **0x88**
wskazywał RVA **4B61E70** dla kontynentu i **4B62AA0** dla podkontynentu,
a slot **0x60** wskazywał **6B3090**. Nie wywołano tych metod. Pomiar jest
zgodny z wcześniejszym kontraktem nazw bez tooltipu; nie stanowi nowej
dekompilacji ani zgody na odczyt ukrytych tooltipów.

## Przyczyna pewna i hipoteza

Pewny jest problem prezentacji w 75CC: pojedynczy wynik `FALSE` przy
kończeniu cache lub sprawdzaniu bieżącej pozycji mógł ustawić trwałe
`failed`. Bez nowego jawnego otwarcia drzewo nie próbowało ponownie
zweryfikować już kompletnych danych. W tej gałęzi Tab i Shift+Tab nie
przekazywały zmiany obszaru, więc odmowa drzewa blokowała także dostęp
do pozostałych obszarów mapy.

Zarejestrowana zmiana wyłącznie `Vars.generation` **2 → 3** jest przesłanką
hipotezy o przejściowej odmowie ścisłego odczytu podczas aktualizacji
publicznego stanu lobby. **Nie mamy próbki z momentu pierwszego `FALSE`
ani wskazania jego pierwszej niespełnionej bramki.** Obecnie zgodny
nagłówek źródła i ostatnia geografia nie dowodzą ich zgodności w tamtym
momencie. Nie przypisujemy więc obu zgłoszonych odmów wyłącznie zmianie
generation ani nie uznajemy, że wolno pomijać pozostałe guardy.

## Przygotowana poprawka

Po odmowie kompletnego cache lub bieżącej pozycji UI rozpoczyna wyłącznie
odczytową walidację ograniczoną do **2 sekund**. Powrót do gotowego drzewa
wymaga **dwóch kolejnych poprawnych próbek** ze zgodnym pełnym bieżącym
dokumentem, także z taką samą generation. W ramach oczekiwania dokument
może zmienić wyłącznie `Vars.generation`; każda zmiana tożsamości słownika,
publicznej wartości `Vars`, sesji, modeli lub któregokolwiek elementu przyłączonej
ścieżki GUI przerywa odzyskiwanie.

Wszystkie bramki źródła, członka, pełnej referencji i geografii pozostają
ścisłe. Przy kompletnym cache zakończenie może ponowić pełną pętlę
weryfikacji członków i geografii oraz sprawdzenie nagłówka przed i po niej.
Korzysta z już odczytanych nazw, bez ponownego formattera i bez nowego
batcha native odczytu. Następna próba sprawdza bieżącą pozycję. Pozycja
i rozwinięcie tego samego drzewa pozostają zachowane.

Walidacja nie powtarza Toggle, wyboru kraju ani Start i nie odtwarza
oczekującego Entera. Wynik własnego wyboru kraju nadal wymaga osobnego
zgodnego serial, `dispatched`, `confirmed` i świeżego typowanego
potwierdzenia kraju. Samo odzyskanie odczytu nie ogłasza sukcesu wyboru.
Pauza, utrata fokusu i timeout przerywają odzyskiwanie; własny pending
mailbox pozostaje transportowo zajęty aż do konsumpcji wyniku.

Tab i Shift+Tab są dostępne także podczas walidacji i po odmowie. To
przekazanie do innego obszaru warstwy dostępności; nowy obszar sam
sprawdza swój bieżący stan. Escape zachowuje powrót do kontrolek mapy.
Niepotwierdzone drzewo nie wykonuje nawigacyjnego wyboru kraju ani akcji
gry. Skróty NVDA, systemowe oraz pauza zachowują drogę wyjścia.

## Stan weryfikacji

[Celowany fixture UI](../build/reports/map_country_ui_selftest.20261004.txt)
zakończył się wynikiem **226 sprawdzeń PASS**. Obejmuje ograniczenie czasu,
dwie zgodne próbki, zmianę wyłącznie generation, odmowę zmienionej
tożsamości/publicznej wartości `Vars`, odzyskanie kompletnego cache bez ponownego
READ/Select oraz wyjście Tab/Shift+Tab i Escape. Nie uruchamia EU5, native
metod, hooków wejścia ani NVDA.

Source240 i controller376 również PASS. Po dodatkowym poleceniu użytkownika
przywrócono rzeczywiste liczby krajów grup/podgrup oraz domknięto handoff
Tab w tym samym kroku także przy oczekującym wyniku wyboru. Zmienione
tree170/workspace251 PASS. Końcowe właściwe zakresy: **1263 PASS**;
niezmienionych poprawnych zestawów nie powtarzano. Core i ProductionProbe
z Werror. Pośredni BD0B nigdy nie trafił do instalacji.

Końcowy Core **E816E82AEC48529BEC1739260EC7DEED46F7495EB8665EBFB6969330A8405A6D**
zachowano jako `build/EU5AccessCore.E816-tree-revalidation-counts.dll`.
Po deklaracji zamknięcia niezależnie EU5ProcessCount0, updaterCheckOnly
exactEXE/manifest4 PASS. Updater ponownie sprawdził zeroEU5 i zachował
75CC wraz z manifestem w `build/inprocess-backups/20261004-022027-325/`.
Zainstalowano tylko E816; wycofanie75CC i pinlauncherE816/CheckOnly
wszystkich4 plików oraz EXE potwierdzone. PozostałeDLL/SI0 bez zmian.

Po świeżej jednorazowej zgodzie terminalowej bez prefix uruchomiono
PID20748/creation134355469179473221, 00:21:57.9473221UTC (02:21 Warszawa).
Proces i CoreE816 ponownie sprawdzone. Próba NVDA poprawionej instalacji
jest **w toku, bez otrzymanego jeszcze wyniku**.
Moment pierwotnego FALSE nadal nie jest odtworzony; scoped fix usuwa
potwierdzony mechanizm trwałego zatrucia prezentacji i blokady Tab.
