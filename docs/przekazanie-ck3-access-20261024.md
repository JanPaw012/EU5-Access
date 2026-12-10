# Przekazanie: przydatne rozwiązania CK3 Access — 24 października 2026

## Cel nowego czatu

Sprawdzić doświadczalnie, które metody CK3 Access przyspieszą badanie
i rozwój EU5 Access. Pierwszy etap: parser deklaracji GUI i strukturalne
dopasowanie jednego znanego publicznego fragmentu okna do zachowanego
drzewa EU5, z porównaniem do naszych potwierdzonych wiązań.
Wynikiem ma być ocena oparta na małej próbie oraz rekomendacja dalszego kroku.

To przekazanie przygotowuje przyszłe badanie. Przy jego sporządzeniu
zmieniono wyłącznie dokumentację; nie wdrożono nowej funkcji lub klawisza.
Zakres pierwszej próby obejmuje analizę offline i ewentualne własne narzędzie
badawcze. Architektura dostępności pozostaje natywną DLL wewnątrz EU5;
Python może służyć do analizy i przygotowania danych.

## Czytanie na początek

1. [Zasady pracy](../AGENTS.md) i świeży [STATUS](../STATUS.md).
2. [Ocena CK3 Access z 24 października](ocena-ck3-access-20261024.md) —
   główne ustalenia i odnośniki do konkretnych implementacji.
3. [Narzędzia w indeksie API](api-index.md#instalacja-narzędzia-i-niewdrożone-kierunki),
   [mapa wspólnych kontraktów](kontrakty-wspolne.md)
   i [metoda ich badania](metoda-kontraktow.md).
4. Dla pierwszej próbki:
   [fundament GUI](api-index.md#fundament-gui-tekst-wejście-i-transport)
   oraz [kontrakt menu](aktywacja-menu-ghidra-20261001.md).

## Źródła i pochodzenie

Repozytorium: [aradix85/CK3-access](https://github.com/aradix85/CK3-access).
Ocena dotyczy commitu `ceb082e5b4913d263ad33cfb089235533375b71e`
z 23 października 2026, 14:58:02 UTC, sprawdzonego przez GitHub API
24 października. Jest to datowany punkt odniesienia, nie gwarancja
najnowszego HEAD w dniu rozpoczęcia przyszłego badania.

- [Manifest 34 zapisanych źródeł](../build/reports/ck3-access-review-20261024/sources.json)
  podaje oryginalne ścieżki, przypięte adresy, lokalne kopie i SHA256.
  Kopie mają spłaszczone nazwy z rozszerzeniem `.txt`.
- [Drzewo repozytorium](../build/reports/ck3-access-review-20261024/tree.json)
  oraz [porównanie wersji](../build/reports/ck3-access-review-20261024/comparison.json)
  zachowują kontekst przeglądu. Zacznij od tych danych; ponowne pobieranie
  całego repozytorium nie jest potrzebne do pierwszej próby.
- Lokalny `.reference/CK3-access` pozostał na starszym
  `3c8e6052c88f30d1712c845dd137304c5a48a6a7`, 153 commity wcześniej.
  Nie traktuj go jako źródła najnowszego przeglądu ani nie nadpisuj go
  przy okazji badania. Aktualny opis architektury jest w README;
  dawne ARCHITECTURE.md usunięto.
- Licencja zapisanego wydania jest MIT, copyright 2026 aradix85.
  Przed przejęciem kodu sprawdź kopię LICENSE, zachowaj wymagane informacje
  i przejrzyj zależności wybranego fragmentu. Całe requirements.txt nie jest
  listą zależności potrzebnych EU5. Skryptów referencyjnych nie uruchamiano
  ani nie importowano podczas oceny.

## Co warto sprawdzić i co już wiemy

| Rozwiązanie CK3 | Potencjalny zysk w EU5 | Kolejność i granica |
| --- | --- | --- |
| `guimap.py` + `pairing.py` | Rozwijanie typów/using/block i dopasowanie deklaracji do anonimowych widgetów, także powtarzanych wierszy. | Pierwsza próba. Semantyka EU5 wymaga sprawdzenia; wynik dopasowania jest kandydatem, nie dowodem aktywności. |
| `derive.py` | Raport kandydatów pól i tras po zmianie EXE, wzajemne relacje rodzic/dzieci, próba odwrotna stanu. | Kolejny możliwy etap. Część idei stosowaliśmy już w prototypie. Zachować własne SHA256, walidację ABI i warunki kontraktów. |
| `windowmap.py`, claims/check | Jawny katalog pokrycia i luk wspólnych rodzin GUI/modeli/rendererów. | Możliwy następny krok po małej próbie. Zebrane okno nie oznacza kompletnej dostępnej obsługi. |
| `screens.py`, reading/speech | Małe wyjątki kolejności prezentacji, wspólne wyjście mowy i brajla, rejestrator do sprawdzeń. | Do późniejszej oceny po wykazaniu potrzeby. Zachować nasze obszary, prywatność i kanał mowy w procesie. |

CK3 ma czytnik live; w ocenianym commicie Enter aktywacji pozostaje planem.
Deklarowane około 90% dopasowania tekstów to wynik autora dla CK3,
bez naszego powtórzenia. Nie przewiduje skuteczności w EU5.
Trasa do `_tooltip_root_` i statyczne wyjaśnienia z lokalizacji nie dają
gotowego czytnika dynamicznych zagnieżdżeń, synchronizacji ani powrotu
do rodzica. Szczegóły i pozostałe ograniczenia są w głównej ocenie.

## Pierwsza sprawdzalna próba

1. Wybierz publiczny blok głównych przycisków menu EU5 jako pierwszy cel.
   Kod rozpoznaje `MENU_COUNT = 10`; faktyczną obecność i zakres oceniaj
   według danych próbki. Wyłącz pola konta, profil, edytory i inne prywatne
   wartości z odczytu do raportu.
2. Sprawdź przydatność istniejącego
   [drzewa z 27 września](../build/reports/20260927-142039-520-scene-tree.json).
   Istnienie pliku i nazwy pól sprawdzono; kompletności, zgodności wersji
   i wystarczalności do tego eksperymentu jeszcze nie ustalono.
   Ustal pochodzenie, wersję/EXE, stan `Complete`, schemat, zachowanie
   kolejności/klas i możliwość wyodrębnienia wyłącznie publicznego poddrzewa.
   Historyczne adresy nie służą do odczytu bieżącej pamięci.
3. Ustal odpowiadające deklaracje GUI i sposób ich rozwinięcia w EU5.
   Przy badaniu instalacji najpierw ustal jej bieżącą lokalizację i wersję.
   Pliki gry czytaj lokalnie; zachowuj własne wnioski i kontrakty,
   bez kopiowania ich treści lub zdekompilowanych ciał do repozytorium.
4. Porównaj metodę strukturalnego dopasowania z naszym rozpoznaniem w
   [rdzeniu](../native/eu5access_inprocess.c),
   [aktywacji menu](../native/menu_activation.inc) i raporcie kontraktu.
   [menu_entries.inc](../native/menu_entries.inc) opisuje prezentację;
   sam nie dowodzi wiązania widgetu. Nazwy/podpisy zachowaj jako dodatkowy
   sprawdzian wyniku, a nie jedyne źródło dopasowania i jego potwierdzenia.
5. Jeśli dane wystarczą, przygotuj najmniejszy własny prototyp offline
   potrzebny do uzyskania tabeli dopasowań. Najpierw przejrzyj kod źródłowy
   i skutki importów; moduły CK3 mogą mieć zależności od procesu i kanału.
   Jawnie pokaż brakujące elementy, powtórzenia i niejednoznaczności.
   Jeżeli próbka jest nieodpowiednia, sprawdź inne istniejące dowody dla
   jednego publicznego okna lub opisz dokładnie brakujące dane pomiarowe.
   Nie zastępuj ich przypuszczeniami ani automatycznym startem gry.

Raport próby powinien podać pochodzenie danych, badane poddrzewo, zakres
parsera, tabelę kandydatów i niezależne porównanie z kontraktem EU5.
Oddziel dopasowania jednoznaczne, błędne, niejednoznaczne i brakujące;
podaj licznik oraz mianownik i koszt przygotowania. Przy napisanym narzędziu
dobierz małe sprawdzenie wykrywające pozorne dopasowanie przy brakującym
lub powtarzanym elemencie. Oddziel dane syntetyczne, archiwalny runtime
i ewentualny przyszły świeży pomiar. Udana próba offline dowodzi przydatności
metody tylko dla tej próbki.

Zakończ rekomendacją: wykorzystać, dostosować albo odłożyć, wraz z przyczyną
i jednym następnym krokiem. Zapisz szczegóły w raporcie, krótki wynik
w STATUS; potwierdzone nowe kontrakty lub zależności dodaj do indeksu/mapy.

## Granice pierwszego etapu i równoległe prace

Pierwszy etap nie potrzebuje działającej EU5, instalacji DLL, aktywacji
przycisków ani automatycznego otwierania okien. Każdy późniejszy start
przez asystenta wymaga nowej jednorazowej zgody terminalowej według AGENTS.
Zachowaj nasze kontrakty świeżości, prywatności i potwierdzenia skutku;
nie przejmuj automatycznego ponawiania komend po błędzie kanału, hooka
klawiatury ani offsetów i flag CK3. `SI_INPUT_ACTIONS_ENABLED=0` pozostaje.

Kontekst zapisany 24 października: według STATUS zainstalowana jest 542F,
a próba60 zakończyła się blokadą nawigacji przez popup CharacterTooltip
po wyborze Anglii, przed Alt+T. Nie była to próba nowego ScrollVBox.
Gra nie była już potrzebna do zakończonej fazy; zamknięcia nie potwierdzono.
To dane historyczne — przyszły czat zaczyna od świeżego STATUS.
Osobne [przekazanie tooltipów/lobby](przekazanie-nowy-czat.md) zachowuje
tamten zakres; badanie CK3 nie uruchamia jego sekwencji pomiarów.

**Pierwszy krok nowego czatu:** sprawdzenie, czy zapisane dane wystarczają
do uczciwego porównania parsera i dopasowania na publicznym menu EU5.

## Tekst startowy do wklejenia

Pracujemy w `%USERPROFILE%\Documents\Codex\EU5 Access`.
Przeczytaj `docs/przekazanie-ck3-access-20261024.md` oraz wskazane tam
punkty wejścia. Sprawdź możliwość wykorzystania parsera GUI i dopasowania
strukturalnego CK3 Access na jednym znanym publicznym oknie EU5.
Zacznij od oceny istniejących danych; jeśli wystarczą, wykonaj mały
eksperyment offline i przedstaw wynik oraz rekomendację. Zachowaj obecną
architekturę i prowadź pierwszy etap bez uruchamiania gry lub zmiany DLL.
