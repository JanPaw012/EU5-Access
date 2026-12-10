# WH40KRTAccess a tooltipy EU5 Access — 21 października 2026

## Wynik i zakres

Rozwiązania WH40KRTAccess pomagają ocenić architekturę odczytu, koszt
przygotowania strony i zachowanie zagnieżdżeń. Nie dostarczają gotowego
ABI ani poprawki modeli/synchronizacji EU5. Najważniejszy wzorzec — użycie
fabryki widoków gry do uzyskania pełnej treści — już ma odpowiednik w naszym
silniku tooltipów. Potrzebne jest domknięcie konkretnych kontraktów EU5,
zwłaszcza odczytu modelu i publikacji, nie budowanie kolejnego stosu stron.

Odczytano kod i dwa audyty z repozytorium
[alex19EP/WH40KRTAccess](https://github.com/alex19EP/WH40KRTAccess), commit
`50a95a2405cd6d00c271e60b39b1c3fd9c337acd`. Lista drzewa miała truncated=false.
Zachowano 11 wybranych plików z hashami i adresami w
[manifeście źródeł](../build/reports/rtaccess-tooltip-review-20261021/sources.json).
Kopie służą wyłącznie przeglądowi; nie kompilowano ani nie uruchamiano kodu
referencyjnego. Nie pobierano bibliotek lub plików gry.

[Licencja MIT](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/LICENSE)
zachowana z kopiami: copyright 2026 Alexander Epaneshnikov. Nie przeniesiono
kodu do DLL. Ewentualne przejęcie fragmentów wymaga zachowania informacji
licencyjnej oraz oceny zależności; dostęp do klas Owlcat/Unity nie wynika
z licencji samego moda.

Porównanie EU5 oparto na istniejącym [raporcie sesji56](tooltipy-escape-zasady-20261020.md#sesja56--f27d-dziecko-religii),
STATUS i przeglądzie własnych modułów. Nie odczytywano nowego procesu/logu,
nie uruchamiano testów, Ghidry, gry ani instalatora. Bieżąca faza56 i jej
następna próba pozostają u właściciela; ta ocena ich nie zastępuje.

## Co rzeczywiście robi kod referencyjny

| Plik | Mechanizm i istotna granica |
| --- | --- |
| [TooltipViewScraper.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Accessibility/TooltipViewScraper.cs) | Prepare oraz header/body/footer; każdy brick VM przechodzi przez TooltipEngine.GetBrickView. Odczyt aktywnych TMP_Text, oddanie widoku w finally przez DestroyBrickView. Treść surowa i oczyszczona powstają razem w ReadPage. Wymaga głównego wątku Unity i rejestru prefabów. |
| [TooltipReader.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Accessibility/TooltipReader.cs) | GetPage preferuje scraper; zapasowy BrickWalkText ma ręczne przypadki i refleksję. Prosty tytuł ma tańszą osobną ścieżkę. To rozdzielenie pełnego odczytu na żądanie od podpisów nawigacji. |
| [TooltipRef.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Accessibility/TooltipRef.cs) | Etykieta i fabryka szablonu zamiast wcześniej wyrenderowanego tekstu dziecka. Fabryka jest wywoływana przy wejściu. Część fabryk przechwytuje już posiadany template; samo odroczenie nie jest dowodem świeżości natywnego obiektu EU5. |
| [NestedTooltips.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Accessibility/NestedTooltips.cs) | Z body bricks zbiera odnośniki Tooltip z VM, także gdy w samym tekście nie ma linku. RefFor sprawdza publiczne pole lub właściwość przez refleksję .NET. Gather ogranicza listę do64 i deduplikuje po podpisie. |
| [TooltipPage.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Accessibility/TooltipPage.cs) | Tekst podzielony na wiersze z odnośnikami; dodatkowe Orphans zachowują linki nieprzypisane do wiersza. Rozdziela formatowanie strony od odczytu gry. |
| [TooltipChooser.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/UI/TooltipChooser.cs) | Jedna ścieżka wejścia na stronę: tekst z linkami, sama lista odnośników albo brak tooltipu. Każde dziecko wraca przez OpenTemplate i może mieć następne dzieci. Po GetPage dodatkowo woła NestedTooltips.Gather — pełne wejście nie jest jednym przebiegiem wszystkich danych. |
| [TooltipScreen.cs](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/src/RTAccess/Screens/TooltipScreen.cs) | Każda strona jest osobnym child screen z zachowanym dokumentem. Back usuwa tylko dziecko; rodzic zachowuje pozycję. Pusta strona nie przejmuje klawiatury. Jeden link z wiersza otwiera bezpośrednio, kilka daje wybór. |

Przejrzano również ScreenManager.cs: wybór najgłębszego aktywnego ekranu
i ponowna synchronizacja fokusu po OnUpdate. Nie wykonano pełnego audytu
wszystkich wywołań, klas gry, parsera GlossaryLinks ani testów repozytorium.

## Najważniejszy wniosek z ich audytu

[Tooltip-reader-audit](https://github.com/alex19EP/WH40KRTAccess/blob/50a95a2405cd6d00c271e60b39b1c3fd9c337acd/docs/tooltip-reader-audit.md)
opisuje pomijanie widocznego tekstu przez dawny czytnik58 z88 typów brick VM.
Według autorów główna przyczyna to szukanie kilku znanych nazw pól zamiast
odtworzenia całej logiki wiązania. Scraper korzystający z fabryki gry był
odpowiedzią na ten problem. Audyt deklaruje próbę runtime przedmiotu
i umiejętności; nie sprawdzaliśmy samodzielnie tej gry. Nie traktujemy
deklaracji pokrycia przyszłych typów jako dowodu dowolnego przypadku.

To wspiera nasz kierunek używania oryginalnego prefaba i naturalnego update.
EU5 nadal wymaga potwierdzenia ABI, wątku, właściciela, kompletnego stanu
i znaczenia odczytów. Unity GetComponentsInChildren(includeInactive:false)
nie jest odpowiednikiem dowodu bieżącej widoczności, przodków i modalności EU5.

## Porównanie z istniejącą implementacją EU5

| Mechanizm RTAccess | Stan EU5 i przydatność |
| --- | --- |
| Własny widok gry wytwarza tekst | Już używamy fabryk/wiązania i naturalnych klatek w tooltip_engine/natural_provider/natural_read. Przykład uzasadnia dalsze badanie wspólnej rodziny modeli, nie dokładanie ręcznego body osobno dla każdej religii lub relacji. |
| Strona jako dokument z surowym tekstem i linkami | TteDocument i TtDocument już rozdzielają wynik silnika od prezentacji. Warto sprawdzić granicę tworzenia/publikacji strony pod kątem wielokrotnych pełnych proofów, zachowując source/final2/termin. |
| Dziecko pobierane dopiero po wyborze | Już mamy TtLinkRequest z biletem serial/depth/link/parent, świeże źródło i odroczony CHILD. Nie pobieramy całego drzewa potomków z góry. |
| Historia stron i powrót | TtStack/tt_stack_push/pop przechowuje źródło, obszar i obie pozycje do16 poziomów. Brak tej struktury nie jest przyczyną aktualnej odmowy Religii lub timeoutu publikacji Dyplomacji. Runtime głębszych warstw nadal niepotwierdzone. |
| Odnośnik na konkretnym wierszu | Możliwa przyszła poprawa ergonomii. Obecnie uzgodnione są dwie listy i Enter na liście odnośników; zmiana wymaga ustalenia obsługi. Nie naprawi obecnych blokad silnika/publikacji. |
| Odnośnik pochodzący z modelu wiersza, poza markup | Przydatny temat późniejszego audytu kompletności. W EU5 wymaga rzeczywistego, rozpoznanego źródła tego odnośnika. Refleksji po nazwie Tooltip nie można przenieść na surowe obiekty C++. |

Własne moduły do dalszego przeglądu:
[model/stos](../native/tooltip_document.h),
[operacje stosu](../native/tooltip_document.c),
[adapter i publikacja](../native/tooltip_access.inc),
[czytnik naturalnego stanu](../native/tooltip_natural_read.inc),
[własna operacja UI na HWND](../native/tooltip_hwnd_ui.inc).
Zależności: K-TOOLTIP/K-MODEL/K-HWND/K-READ/K-BUSY/K-SPEECH z
[mapy kontraktów](kontrakty-wspolne.md). Przegląd nie zmienia ich dopuszczeń.

## Co może pomóc przy aktualnych problemach

1. **Publikacja Dyplomacji — najbardziej bezpośredni punkt porównania.**
   W zapisanej próbie kategorii3201 silnik dał TTE_OK,30 węzłów,2 segmenty
   i133 znaki; UI zakończyło się TIMEOUT w operacji500ms.100 pełnych proofów,
   w tym68 poza zakresami, opisuje całą operację, nie sam callback publikacji.
   Nie przypisujemy mu całego tego kosztu. Wzorzec RTAccess sugeruje przegląd
   jednej spójnej granicy: świeża walidacja wyniku, przygotowanie dokumentu
   i commit bez ponownego budowania treści osobno dla tekstu/linków.
   Trzeba zmierzyć konkretne powtórzenia w tej granicy; samo repo nie dowodzi
   przyspieszenia EU5. Bez wydłużania500ms, starej treści lub publikacji przed final2.
2. **Dziecko Religii — wspólny kontrakt modelu.** Zapisany CHILD2315
   przeszedł synchronizację do state31 oraz wcześniejszą referencję religii,
   lecz odmówił model399/tag2 w VBox, descriptor75EE0E8/getterEB3120/step38.
   Oryginalna fabryka nie znosi potrzeby potwierdzenia tej reprezentacji.
   Po zamknięciu bieżącej fazy prób właściwy cel to celowana Ghidra pełnego
   extractor/descriptor/rejestracji i pasywnego stempla wspólnej rodziny.
   Nie pożyczamy układu CPdxPtr ani nie dopuszczamy wszystkich tag2/RTTI.
3. **Audyt kompletności według konsumentów silnika.** Porównać rozpoznane
   rodziny kontenerów, modeli, zastosowanych właściwości i rendererów z tym,
   co naprawdę konsumuje wspólny widok tooltipu. Najpierw istniejące raporty,
   potem konkretne brakujące kontrakty. To rozwinięcie już rozpoczętych badań
   wspólnych klas, nie pełna dekompilacja lub próba każdej kategorii/kraju.

Te punkty są oceną i kolejnością dalszej analizy, nie zleceniem nowej
implementacji lub ponowienia prób Religii/Kategorii na niezmienionej DLL.
Nie zastępują oczekującej próby odrębnej relacji w fazie56.

## Czego nie przenosić wprost

- Scraper łapie część wyjątków i zachowuje już zebrane fragmenty; czytnik
  zapasowy może dostarczyć mniej treści. U nas błąd/niepełność nie mogą
  wyglądać jak pełny dokument lub potwierdzony brak podpowiedzi.
- Gather zatrzymuje listę po64 i identyfikuje część celów przez podpis
  `nested:` + label. Ten sam podpis w EU5 może oznaczać różne modele;
  zachowujemy pełny nagłówek/źródło i kolejność rzeczywistych wystąpień.
- Filtr „co najmniej litera lub cyfra” usuwa placeholdery tamtego prefaba.
  Nie jest ogólnym kontraktem treści EU5 i nie uzasadnia usuwania znaków,
  wartości lub tekstu prywatnych edytorów.
- Zarządzane referencje i refleksja .NET nie zastępują walidacji natywnej
  pamięci, ABI ani naturalnej klatki. Prywatna kopia strony RTAccess nie
  pozwala nam czytać starej strony po zmianie źródła/fokusu/modelu.
- Nie przejmujemy Space/F1, nawigacji Enterem po zwykłym wierszu ani
  wspólnej listy treść/referencje bez zmiany naszych uzgodnień Alt+T/dwóch list.

Nie wprowadzono nowej funkcji do próby. Brak kompilacji, testów i nowych
pomiarów runtime/NVDA. Wynik jest przeglądem źródeł oraz hipotezą korzyści
dla EU5, z osobnymi znanymi przyczynami bieżących odmów.

Sprawdzono hashe wszystkich11 zachowanych plików oraz574 lokalne odnośniki
w raporcie, API, katalogu i STATUS; bez brakujących celów lub kotwic.
