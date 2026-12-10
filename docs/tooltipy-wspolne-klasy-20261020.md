# Wspólne klasy czytnika tooltipów

20 października 2026. Uzupełnienie zaakceptowanej naprawy na podstawie
[pomiarów E18C](diagnostyka-szczegolowa-tooltipow-lobby-20261020.md).
Badamy mechanizmy klas, właściwości i modeli, bez wyjątków dla religii,
krajów lub podpisów tooltipów. Statyka i fixtures nie potwierdzają odczytu NVDA.

## Kontener jest wspólny

Religia CHILD3116 zatrzymała POST na klasie `CPdxGuiContainer`,
VT656D6E8/apply312F780. Ta sama klasa była wcześniej zmierzona jako źródło
relacji i organizacji w Dyplomacji. Są to różne role: klasa źródła nie
dowodzi jeszcze klasy ani formatu całej zawartości jego prefaba.
[Kontrakt źródła ROOT](tooltipy-zrodla-kontenery-20261019.md) pozostaje
odrębny od pasywnego czytnika naturalnej klatki.

Celowana Ghidra12.1.4, zgodny EXE C0DB, istniejący TEMP:
`tooltip-container-apply-e18c-20261020-312f780-a9428c31.txt`, SHA
`73A96616B615051D87BAC16BC3D95A66EED3B5F9524D3BCEED0551948AB78612`.
Apply312F780 obsługuje dodatkowe właściwości2F/3CA; zwykłe właściwości
deleguje do wspólnego widgetu30E1EB0. Niezależny PE/pdata/Capstone
potwierdził dokładny początek i długość1C4,118 ciągłych instrukcji,
obie stałe i przekazanie do30E1EB0.
[Metadane i hashe dowodów](../build/reports/tooltip-container-apply-static-20261020.json).
Ciała i instrukcje pozostają w TEMP; nie są kopiowane do projektu.

`tnr_classify` rozpoznaje dokładną parę VT656D6E8/apply312F780, przy
dotychczasowych dispatch70/flushC8. Nie wywołuje tej metody. Dodatkowe
2F/3CA nadal odmawiają; rozpoznanie klasy nie pozwala ominąć właściwości,
modeli, własności, prywatności, widoczności ani final2. Zmiana pomiędzy
dwiema dozwolonymi klasami nadal unieważnia zachowany dokument.

## Zbiorczy audyt zamiast osobnych tooltipów

[Narzędzie](../tools/Read-EU5TooltipClassFamilies-20261020.py) ponownie
sprawdza78 klas dawnego spisu przez pełną hierarchię RTTI zgodnego EXE.
Niezależne, ograniczone wyszukiwanie wspólnego dispatchu w `.rdata`
sprawdza dodatkowe tablice. Eksportuje wyłącznie publiczne nazwy RTTI,
metadane slotów i hashe. Nie odczytuje procesu ani treści GUI.

[Audyt18:15:06 UTC](../build/reports/tooltip-class-families-20261020-181506-748317-10e842ad.json)
rozróżnia78 klas i67 zestawów dispatch/apply/flush:

| Wynik samej kontroli metod | Liczba klas | Znaczenie |
| --- | ---: | --- |
| Rozpoznana droga metod | 21 | Pozostałe warunki odczytu nadal wymagane. |
| Brak kontraktu apply | 55 | Kandydaci do badania dopiero po powiązaniu z rzeczywistym tooltipem. |
| Inna tożsamość klasy tekstowej | 2 | Nie korzystają automatycznie z układu pamięci naszego exact TEXT. |

To nie znaczy, że55 rodzajów tooltipów nie działa. Spis obejmuje też
edytory, wykresy i narzędzia, które nie są potwierdzoną treścią tooltipów.
Nie jest pełnym dowodem wszystkich klas gry: tablice z innym dispatch
spoza pierwotnego spisu mogą nie być ujęte.

Wspólny apply ikony32832B0 występuje w trzech klasach; bazowy widget,
układy HBox/VBox i część przewijania również współdzielą metody.
Jedna poprawka potwierdzonej rodziny może objąć jej użycia. Nie dodajemy
55 metod do listy dopuszczenia na podstawie samego RTTI. Audyt zawiera
sześć negatywnych kontroli: m.in. wspólna metoda bez exact kontenera,
podmiana klasy tekstowej, dispatch lub flush nadal odmawiają.

## Właściwość ikony Dyplomacji

E18C ROOT4734 zachował odmowę property19F/category0/node10/VT657F3A8.
Klasa `CPdxGuiIcon` była już rozpoznana; dodawanie kontenerów nie naprawi
tej odmowy. Ghidra32832B0:61 wskazuje wspólny widget, następnie odbiorcę
`widget+D0`, jego VT10. Publiczny kod nie jest wywoływany przez czytnik.
Istniejące instrukcje3283D10:7CC wiążą19F z3237320 i porównaniem
wyniku z polem odbiorcy+30. Nie dowodzą typu bieżącego renderera.

Nowa celowana Ghidra w TEMP:
`tooltip-icon-property-common-20261020-3237320-d106e2f7.txt`, SHA
`92D8C14817A5B48457839A70F9FD7C5969C1E67E969DD6607048D701CEE1A6C1`.
Zakres pdata3237320:85 jest fragmentem funkcji z dalszym przepływem;
nie przedstawiać samego85B jako pełnego kontraktu jej wariantów Any.
Pełne instrukcje wspólnego renderera są wcześniejszym dowodem
PE/Capstone, nie Ghidrą.

Przygotowany wąski pomiar występuje tylko po rzeczywistej odmowie
Icon/19F/widget. `TTD_PROPERTY_ROUTE`21 zachowuje numer węzła i property;
`vt` oznacza VT odbiorcy D0, `result` RVA jego VT10. `detail=15`
potwierdza dwa zgodne odczyty widgetu, D0, VT i metody; inne maski
oznaczają niekompletne dane i zerowe vt/result. Nie odczytujemy tekstury,
tekstu, edytora lub modelu i nie wywołujemy gry. Początkowy powód
PROPERTY pozostaje osobnym rekordem. Wynik funkcjonalny nadal UNSUPPORTED.

Osobne `TTD_MODEL_DETAIL`20 rozdziela nieczytelny nagłówek, typ, tag,
final, niedopuszczony wariant, pointer i zmianę nagłówka. Zawiera tylko
indeks, publiczny identyfikator typu i tag/final. Nie dopuszcza nieznanych
modeli ani ich payloadów. To zamyka lukę diagnostyczną drugiego źródła
Dyplomacji ROOT4736; nie jest jeszcze jego naprawą.

## Koszt i następny pomiar

Nowy zakończony POST bez gotowej pary nie uruchamia pełnego snapshotu
tylko po to, aby ponownie ustalić ready0. Timer sprawdza wąskie pola
list/klatki oraz niezależne anulowanie, fokus i pierwotny termin.
BUSY i niegotowa para czekają; potwierdzony trwały błąd czytnika kończy
próbę z odrębną klasyfikacją. Zmiana listy nadal wymaga dotychczasowej
kwalifikacji i najwyżej jednej synchronizacji. Bind/Show i terminy
nie są powtarzane. Nieudane dziecko zachowuje rodzica i jego pozycje.

Następna próba ma rozstrzygnąć dwie konkretne luki Dyplomacji:
typ odbiorcy19F i dokładny tag/model. Dla Religii sprawdzi poprawioną
klasę oraz ewentualny następny warunek, zamiast kolejnego ogólnego timeoutu.
Sukces wymaga pełnej treści i odnośników w obecnym terminie, nie samego
spadku liczników lub szybszej odmowy. Do pracy statycznej gra nie jest potrzebna.

## Artefakt i sprawdzenia

Core `7883695DE6BD0D267C5A2685A2A1C93F5548A7C18BFE44C11F5A27D561331960`,
[metadane](../build/reports/lobby-stabilization-artifact-7883695DE6BD-20261020.json),
SHA `DE696C3168AA0AC5C0B0F781B8B7D32F130A5B8C535A46D0F6A53DE7AA0DAD96`.
Core Werror;18 zestawów C11020 i parsery503 = **11523 PASS**.
[Audyt źródeł, wyników i archiwum](../build/reports/tooltip-common-class-audit-7883695DE6BD-20261020.json):
440 hashów i38 checkpointów PASS. Zachowane niezmienione wyniki mają
zgodne wejścia i hashe; bez ich ponownego uruchamiania.

Reader85 obejmuje dokładny kontener na korzeniu i wewnątrz poddrzewa,
zmianę dozwolonego VT, odmowę3CA, typed BUSY/IDENTITY oraz model20
i stabilny/zmieniony receiver21 bez odczytu tekstu. Natural frame662,
provider384, trace119, parser szczegółowy38 i istniejące schematy465 PASS.
Sto nowych niegotowych POST nie wykonuje dodatkowego sourceproof ani
snapshotu. Nowa gotowa para wymaga świeżego odczytu; terminalny błąd,
anulowanie i timeout nie wymagają kosztownego snapshotu.

Pierwszy przebieg nowego pomiaru renderera wykrył błąd własnego fixture:
podmieniony supply korzenia nie zachował powiązania cache/source. Poprawiono
dane testowe, bez rozluźniania produkcyjnego guardu; wymagane jednostki
sprawdzono ponownie. Nieudany przebieg nie opublikował artefaktu.

7883 nie jest zainstalowana. Nie wykonano nowych wywołań gry, wejścia
klawiaturowego lub prób NVDA. Alt+T, Tab/Enter i Escape pozostają zgodne
z uzgodnieniami; obecny etap nie daje nowej funkcji do próby na E18C.
Przed wspólną wymianą trwa jeszcze przygotowanie powrotów według planu.
