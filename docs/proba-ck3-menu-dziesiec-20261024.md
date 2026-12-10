# CK3 Access: rozszerzenie próby na dziesięć przycisków menu

24 października 2026. Kontynuacja [próby czterech przycisków](proba-ck3-menu-offline-20261024.md)
i [badania lokalizacji](menu-lokalizacja-podpisu-20261024.md).
[Własne narzędzie](../tools/Study-EU5TenMenuButtons-20261024.py),
[wynik i hashe](../build/reports/ck3-ten-menu-buttons-offline-20261024.json).
Bez startu gry, pamięci procesu, zmian DLL i nowych wyników NVDA.

## Wynik

Dziesięć zewnętrznych przycisków dopasowano w grupach sześciu górnych
i czterech dolnych. Każda grupa ma koszt0 i jeden optymalny wariant.
To wybrane rodzeństwa przycisków, nie pełne menu. Dziewięć prostych
poddrzew daje18/18 węzłów (przycisk i Textbox) i9/9 podpisów PL zgodnych
z archiwum. Kontynuuj pozostaje osobnym, niepełnym wariantem.

| ID | Przycisk / klucz | Wynik |
| --- | --- | --- |
| 0 | Kontynuuj / CONT_BTN lub CONT_AS_BTN | Zgodny zewnętrzny przycisk; poddrzewo i wybór podpisu nierozstrzygnięte. |
| 1 | Nowa gra / NG_BTN | Przycisk, dziecko i podpis zgodne. |
| 2 | Wczytaj grę / LG_BTN | Przycisk, dziecko i podpis zgodne. |
| 3 | Hostuj nową grę / HG_BTN | Przycisk, dziecko i podpis zgodne. |
| 4 | Wczytaj i hostuj grę / LHG_BTN | Przycisk, dziecko i podpis zgodne. |
| 5 | Dołącz do gry / JOIN_GAME_BTN | Przycisk, dziecko i podpis zgodne. |
| 6 | Osiągnięcia / ACHIEVEMENTS_LABEL | Przycisk, dziecko i podpis zgodne; przycisk anonimowy. |
| 7 | Ustawienia / SETTINGS | Przycisk, dziecko i podpis zgodne. |
| 8 | Twórcy / CREDITS | Przycisk, dziecko i podpis zgodne. |
| 9 | Wyjdź / QUIT | Przycisk, dziecko i podpis zgodne. |

Pochodzenie dziewięciu podpisów: klucz na przycisku → polski zasób →
dedykowane dziecko → zastosowany tekst archiwalny. Rozwinięty Textbox
nadal nie ma własnego text. Interpretację drogi silnika daje wcześniejsza
statyka; narzędzie nie emuluje lokalizatora/settera ani pola button+908.

## Pochodzenie i ograniczenia

Źródło: pełne archiwum20260927-142039-520-scene-tree.json, SHA256
42B04C7E1A7CB00ABAA16A6CA914C25554D88CB059548E3702A183CC7E671AB4.
Kolejność FIFO potwierdzono we wcześniejszej próbie. Nowy przebieg sprawdza
Complete/Rejected, przodków, ChildrenVerified i liczby dzieci obu rodziców
oraz badanych poddrzew. Dawne adresy wyłącznie łączą rekordy JSON.

Kotwice single_player_button i settings_button muszą należeć do tego samego
mainmenu_panel. Pierwsza nazwa nie jest unikalna w całym archiwum; wstępny
przebieg odmówił globalnej kotwicy. Zawężenie przodkiem daje jedną.
Nazwy odkrywają kontekst i kontrolują wynik; wyrównanie używa klasy/kolejności.
Tekst porównuje się dopiero po nim, więc nie jest niezależnym dowodem
poprawności wyrównania.

Górny rodzic ma też jeden ?$CPdxGuiUberWidget@VCPdxGuiWidget. Jawnie wyłączono
go z sekwencji przycisków, wymagając dokładnie tej jednej klasy; odpowiednia
deklaracja zawiera jeden expand. Nie jest to pełne niezależne przypisanie
jego definicji. Dolna grupa nie ma wyłączonych rodzeństw.

Użyto tego samego przejrzanego podzbioru guimap ceb082e z CK3 Access,
MIT copyright2026 aradix85. Wrapper sprawdza źródło i pełną licencję;
wykonuje wybrane definicje bez referencyjnych importów/discovery.
Wynik zawiera hashe ośmiu jawnych plików GUI, trzech zasobów PL i narzędzi.
EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF
sprawdzono przed i po odczycie w bieżącej instalacji Steam EU5.
Nie mierzono aktualnego języka, modów ani pierwszeństwa warstw.

## Kontynuuj i odmowy

Kontynuuj nie ma bezpośredniego text przycisku. Deklaracja zawiera osobny
HBox z CONT_BTN oraz SelectLocalization wybierający CONT_AS_BTN lub CONT_BTN
według modelu. Są także flaga, data i elementy ostatniej rozgrywki.
Archiwalne poddrzewo ma24 węzły z przyciskiem. Zapisano jedynie klasy;
nie pobierano wartości daty i nazwy zapisu.

Ograniczony ekspander odmawia na flowcontainer. Nie traktujemy tego jako
braku dziecka, nie wybieramy pierwszego Textbox i nie przypisujemy wszystkim
potomkom jednego podpisu. Oba proste klucze istnieją w zasobie PL
(Kontynuuj / Kontynuuj jako), ale wybór wariantu pozostaje nierozstrzygnięty.
Nie oceniano wyrażeń modelu ani widoczności. Zgodna klasa zewnętrznego
przycisku nie oznacza pełnego dopasowania poddrzewa.

## Sprawdzenia i zastosowanie

Końcowy celowany przebieg PASS:10 przycisków,9 prostych poddrzew,
9 podpisów i1 jawna odmowa warunkowego poddrzewa. Brak jednego z sześciu
górnych przycisków daje koszt1 i6 optymalnych wariantów; powtórzenie daje
koszt0,3 i6 wariantów. Nie wybieramy arbitralnie jednej pary. Zamiana
identycznych klas/kształtów nadal jest strukturalnie niewykrywalna.

Wstępne przebiegi zatrzymały się na nieunikalnej nazwie i dodatkowym
rodzeństwie. Po poprawce zawężenia i opisaniu wyłączenia próba przeszła;
powtórzono ją raz po dodaniu ścisłych kontroli wyłączenia i rodziców.
Nie ponawiano dawnych osobnych testów czterech przycisków.

Wynik wspiera audyt pokrycia i pochodzenia publicznych podpisów offline.
Nie dowodzi świeżej widoczności, aktywności, modalności, możliwości aktywacji
lub niezależności od języka. Nie zmienia kontraktów wykonawczych DLL.
Następny krok: ograniczona struktura Kontynuuj, zaczynając od
FlowContainer/HBox/VBox i jawnej granicy danych zapisu, nadal na archiwum.
Do samych porównań dokumentów i klas nowa Ghidra nie była potrzebna.

Faza zakończona. Gra nie jest potrzebna i można ją zamknąć zwykłym sposobem.
Nie powstała nowa funkcja ani klawisz do próby.
