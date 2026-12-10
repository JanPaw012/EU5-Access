# Zestawy zasad — przygotowany odczyt i nawigacja, 19 października 2026

To zmiana po bazie0969, zbudowana we wspólnej
[DLL6C7C](../build/reports/preset-diplomacy-access-artifact-6C7C72DBEB34-20261019.md).
Core Werror, reader468/controller392/source1038 PASS; całość6708 PASS.
6C7C zainstalowana w start47. Użytkownik 20 października potwierdził odczyt
okna; katalog jest pusty, więc odczyt nazw pozostaje niesprawdzony.
Powrót Escape odmówił naprzemiennie z powodu zasłonięcia kontrolki lub
niepotwierdzonego bieżącego okna. Świeży własny log z20 października
(19 października22:23 UTC) potwierdza nową sesję16276/6C7C i15 odmów
root Pick != exact Close, przed Mode. Nie dowodzi przyczyny geometrycznej
ani konkretnego zasłaniającego widgetu. Druga odmowa pochodzi z wcześniejszego
odczytu. [ReturnV1 i BFA0](zasady-zestawy-powrot-20261020.md) potwierdziły
odrębny update BUSY; poprawka dokończenia odczytu i diagnostyka jednego Pick
są zbudowane, niezainstalowane. Natywny powrót nadal niepotwierdzony.
Użytkownik 20 października potwierdził powrót awaryjny przy wstrzymanej
nawigacji; nie jest to dowód działania aktora Close. Wyjście z samych Zasad
nadal ocenia jako niestabilne. Bez nowego pomiaru lub testów.
Historyczna91C9/start45 nie zawiera tej nawigacji.
Istniejące dowody modelu i okna opisuje
[kontrakt Zestawów](zasady-presety-kontrakty-20261018.md).

## Zakres i klawisze

Panel ma trzy przewidywalne obszary:

1. Informacje: rzeczywisty publiczny nagłówek okna i liczba zapisanych zestawów.
2. Katalog: jedna lokalnie przeglądana nazwa, jej numer oraz znacznik wybrania
   wynikający z aktualnego indeksu modelu. Pusty katalog ma własną informację.
3. Powrót: zamknięcie tylko okna Zestawów, przez istniejący `MRW_CLOSE`.

Tab i Shift+Tab przechodzą między obszarami. Każdy zachowuje osobną pozycję;
strzałki góra/dół oraz Home/End zmieniają wyłącznie lokalną pozycję. Skrócenie
katalogu ogranicza zapamiętaną pozycję do jego świeżego zakresu. Nie zmienia
to wybranego zestawu, ustawień ani natywnego dropdownu.

Enter na Informacjach lub Katalogu odczytuje pozycję i objaśnia ograniczenie.
Enter zamyka okno wyłącznie na Powrocie. Escape z dowolnego obszaru używa
jednego istniejącego `MRW_CLOSE`; nie zamyka jednocześnie Zasad gry.
Pierwszy udany odczyt automatycznie objaśnia obsługę oraz brak wyboru,
zastosowania, edycji, zapisu i usuwania. Kolejne ruchy nie powtarzają tego
objaśnienia; jawny Enter na pozycji odczytowej może je przypomnieć.

Nie podłączono `editor.inc`, draftu kontrolera, setterów, wyboru zestawu,
zapisu, nadpisania ani usuwania. Sama obecność podpisu lub pozycji katalogu
nie jest uprawnieniem do tych operacji.

## Jedna granica odczytu

Nowe [navigation.inc](../native/map_rules_preset_navigation.inc) realizuje
wyłącznie lokalne pozycje i formatowanie. Połączony produkcyjny czytnik
[read.inc](../native/map_rules_preset_read.inc) wykorzystuje rzeczywisty
`mrw_source_sample`, `mrw_source_equal`, `mrw_modal_current` i typed path.
Nie zastępuje ich zwykłym źródłem mapy ani luźniejszym fallbackiem.

Jedna RDS obejmuje pełne źródło przed odczytem, dwie próbki wyświetlanej
treści, pełne źródło po odczycie oraz obie surowe końcowe walidacje `final1`
i `final2` przez `mrr_finish`. Publiczny nagłówek pochodzi tylko z exact
`MRW_TITLE`/TEXT, z istniejącego czytnika `mrc_text`; prywatny edytor jest
innym węzłem i jego tekst nie jest czytany.

Katalog ma istniejący limit128. Powtarzany nagłówek controller+80 musi być
dokładnie zgodny ze świeżym `MrwSource.presets`. Wyłącznie w obszarze Katalogu
i przy niepustym katalogu czytany jest jeden wskaźnik pod dokładnym indeksem;
musi odpowiadać temu samemu memberowi zachowanemu przez pełny proof źródła.
Nazwa używa istniejącego `mrc_preset_name`: bounded CUTF8String przy member+8,
bez wywołania metody GetName. Nie są odczytywane nazwy wszystkich zestawów.
Modelowy katalog nie jest utożsamiany z natywną zaznaczoną pozycją dropdownu.

Zwykły klawisz w kontrolerze wywołuje jeden taki wrapper, bez dodatkowego
`mrw_read`. Po dodatnim OPEN ACK jest jeden osobny wrapper dla natychmiastowego
odczytu nagłówka. Gdy odmówi, kontroler zachowuje potwierdzenie otwartego okna,
objaśnia brak odczytu i nie ponawia OPEN. Escape oraz Enter na Powrocie
sprawdzają ten sam pełny source pair/final2, pomijając tylko treść podpisu
i nazwy. Uszkodzony podpis nie może sam zablokować wyjścia. Nie zmienia to
żadnego dowodu źródła, bindera, powierzchni ani pełnego zdarzenia aktora Close.

## Prywatność i czas życia

Nazwy trafiają tylko do prywatnych buforów mowy. Nie ma nowych logów z nazwą,
odczytu draftu lub prywatnego pola edycji. Wyniki czytnika na odmowie są puste;
tymczasowe treści i pełne próbki są zerowane również przy opuszczaniu przez
SEH. Kontroler zeruje wyświetlaną treść po mowie, odmowie źródła, utracie
fokusu/pauzie, rozpoczęciu Close oraz podczas czyszczenia kontekstu. Lokalne
bufory formatowania są zerowane w `__finally`.

Pozycja i nowe źródło są publikowane razem dopiero po udanym czytniku
i istniejącym sprawdzeniu intencji300ms. Oryginalna generacja pauzy z tego
odczytu lub OPEN ACK jest sprawdzana bezpośrednio przed `ca_say` i po RPC;
wejście do funkcji mowy nie nadaje nowej generacji. Nie zmieniono terminów
akcji/ACK, nie dodano retry ani automatycznego Close po błędzie. Utrata źródła
odmawia; świeży kolejny Escape nadal musi przejść istniejące pełne guards.

## Sprawdzenia

- [Fixture czytnika](../native/map_rules_preset_read_selftest.c) współdzieli
  rzeczywistą topology źródła i osobnych warstw, RPM/RDS oraz produkcyjne
  parsery publicznego TEXT i nazwy. Sprawdza jeden dokładny member, indeks
  wybrania, pusty i skrócony katalog, obce/zmienione źródło, błędne UTF-8,
  modal/path/flags, focus/pause, zerowe wyniki i odmowy final1/final2.
  Escape/Return nie czyta podpisu ani nazwy i nadal wymaga pełnego źródła.
- [Fixture kontrolera](../native/map_rules_preset_controller_selftest.c)
  używa rzeczywistego navigation/controller z syntetycznym źródłem i granicą
  natywnego żądania. Obejmuje trzy obszary, zachowane pozycje, Home/End,
  katalog0, brak żądań po Enter poza Powrotem, pojedynczy scoped read na
  klawisz, pending/ACK/late/cancel/focus/pause i czyszczenie prywatnych buforów.
- Dotychczasowa source fixture ma wyłącznie testowy guard wokół starego
  `main`, aby nowy reader test współdzielił ją bez kopiowania guards.
  Stare CHECK oraz `map_rules_preset_source.inc` pozostają niezmienione.

Celowany przebieg roota przeszedł we wspólnej6C7C. W nowej fixture dołączono
rzeczywisty moduł parsera i poprawiono wyzwalanie race katalog16B/slot8B;
wymagania odmowy i final1/final2 pozostały. Szczegóły wcześniejszych prób
są w raporcie artefaktu. Nie ma jeszcze próby runtime/NVDA lub zapisu.
