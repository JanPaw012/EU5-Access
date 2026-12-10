# Zgodność Core i ponowne sprawdzenie ekranów menu na 5D52

2 grudnia 2026. **Core 2307 nie jest zgodny z bieżącym EXE 5D52.**
Świeże sumy czterech własnych plików w instalacji zgadzają się z manifestem.
Manifest i rzeczywisty Core są przypięte do DB67. Główny plik gry w Steam
build 26655995 ma SHA256
`5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE`.
Start dostępności warunkuje funkcja `s67_image_identity`, która wymaga
exact SHA256 i zgodnych nagłówków PE jeszcze przed startem mostka i klawiatury.
To rozstrzyga odmowę dla tej pary bez uruchamiania gry.
[Bramka Core](../native/db67_stage_worker.inc#L440),
[porównanie SHA256](../native/eu5access_inprocess.c#L755),
[wyniki z hashami plików](../build/reports/gui-5d52-frontend-review-20261202.json).

## Zakres zastosowania narzędzi

Powtórny skan katalogu odniósł obecne pliki do pierwszego katalogu 5D52.
Potwierdził dotychczasowe kotwice 12 powierzchni menu, a tester sprzętu
pozostał osobnym wpisem z pomiaru runtime DB67. Ogólny stan katalogu jest
częściowy z powodu trzech odmów parsera. Raport szczegółowy zapisuje źródło,
zależności oraz historyczne dowody otwarcia, odczytu, nawigacji, akcji
i powrotu dla każdej z 13 powierzchni. Lobby i Zasady gry pominięto,
ponieważ ten przebieg dotyczy ekranów menu.
[Świeży katalog](../build/reports/gui-catalog-5d52-frontend-recheck-20261202.json),
[porównanie aktualizacyjne](../build/reports/gui-update-5d52-frontend-recheck-20261202.json).

| Ekran | Najmocniejszy wynik w tej fazie |
| --- | --- |
| Menu główne | Dziesięć zgodnych zewnętrznych przycisków, dziewięć zgodnych prostych poddrzew i publicznych podpisów wobec tej samej próbki archiwalnej. Model Kontynuuj nadal nierozstrzygnięty. Zmieniły się dwa z ośmiu plików GUI profilu od DB67. |
| Twórcy | Zgodny zewnętrzny Wstecz, wewnętrzny przycisk i dziecko podpisu w porównaniu strukturalnym. Porównanie całego dokumentu i tekstu Wstecz pozostaje otwarte. Zmieniły się dwa z jedenastu plików profilu, a sam plik Twórców ma sumę zgodną z DB67. |
| Mody i DLC | Zgodna zewnętrzna deklaracja okna. Pozostały dwa niejednoznaczne przypisania przycisków wobec starej próbki i odmowa rozwinięcia `active_item`. Zmieniło się pięć z osiemnastu plików profilu, w tym plik panelu. |
| Osiągnięcia, Ustawienia, Wczytaj grę, Nowa gra i wybór scenariusza | Odnalezione konkretne deklaracje oraz zależności w 5D52. Katalog zapisuje, dla których zależności istnieje znana suma DB67. Nowe wiązania, stan i akcje czekają na pomiar. |
| Logowanie, tworzenie konta, profil społecznościowy i dokumenty prawne | Odnalezione konkretne deklaracje oraz zależności. Zakres statyki ograniczony do metadanych GUI. |
| Tester sprzętu | Osobny wpis bez deklaracji GUI. Odnaleziono dokładny nowy typ materiału okna. Szablon, typowany model OK i wynik zdarzenia pozostają osobnymi dowodami. |

[Menu](../build/reports/gui-contract-5d52-menu-20261202.json),
[Twórcy](../build/reports/gui-contract-5d52-credits-20261202.json),
[Mody i DLC](../build/reports/gui-contract-5d52-mods-20261202.json).
Punktem odniesienia trzech inspekcji była ta sama zachowana próbka sceny.
Zgodność statyczna dotyczy wyłącznie badanej części profilu.

## Kandydaci dla następnej fazy portu

Automat ponownie wyznaczył 16 wspólnych ról RTTI. Wszystkie główne RVA tablic
zmieniły się względem DB67. Z zachowanych kontraktów odtworzono też cztery
dodatkowe kandydaty dla materiału okna testera oraz kontrolera Modów,
zestawu i callbacku ActionTooltip. Zgodność nazwy i hierarchii tych typów
nie rozstrzyga offsetów ich pól, kontraktu wywołania ani bezpiecznej akcji.

Celowany odczyt instrukcji Capstone w bieżącym EXE potwierdził, że slot
`258` dwóch dokładnych typów Textboxów wskazuje ten sam bezpośredni getter.
Getter nadal zwraca adres `this+0x3C0`, tak jak świadek DB67. To kandydat
pola zastosowanego tekstu do ponownego potwierdzenia na żywym obiekcie.
Format ciągu, widoczność, powiązanie z konkretnym ekranem i jego akcje
wymagają niezależnego pomiaru. Nie dekompilowano ciał funkcji.
[Dowody statyczne w raporcie zbiorczym](../build/reports/gui-5d52-frontend-review-20261202.json).

Inspektor profili obsługuje teraz opcjonalne `--expect-exe-sha256` dla
jawnie wskazanego pliku. Zgodność pełnego hasha daje dostęp tylko do
porównania offline. Bez jawnego odcisku zachowuje dotychczasową listę znanych
profili. Przy błędnym lub skróconym odcisku odmawia. Przeszło siedem
przypadków kontroli profilu oraz trzy celowane przebiegi na instalacji.
[Inspektor](../tools/Inspect-EU5GuiContract.py),
[wynik testów](../build/reports/gui-contract-explicit-pin-tests-20261202.json).

Gra nie była uruchamiana. Nie ładowano kampanii ani nie wykonywano operacji
konta. Instalacja Core pozostaje w stanie z manifestu. Brak nowej funkcji DLL
do próby klawiaturą. Następna faza portu potrzebuje ograniczonej sondy
tożsamości i stanu na 5D52, najpierw dla testera i menu.
