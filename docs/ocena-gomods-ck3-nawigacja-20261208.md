# Wspólna nawigacja gomods1/ck3_access — 8 grudnia 2026

Kod potwierdza twierdzenie o wspólnym mechanizmie nawigacji. Zwykłe okna
korzystają z jednego kolektora, który sam buduje listę pozycji z działającego
drzewa GUI. Autor zakodował reguły dla rodzin układów oraz wyjątki dla
konkretnych powierzchni. Deklaracja README o obsłudze wszystkich okien
pozostaje deklaracją autora. Przegląd dotyczy kodu, bez instalacji,
kompilacji i prób w CK3, EU5 lub NVDA.
[Przypięte źródło](https://github.com/gomods1/ck3_access/tree/62a0c00c012fa037f2a1733db950ae468dc1d899),
[README](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/README.md).

Oceniono gałąź `master` na `62a0c00c012fa037f2a1733db950ae468dc1d899`
z 7 grudnia 2026, 18:46:21 UTC. Wersja pakietu to 0.1.0, a bramka
SHA256 obejmuje jeden build CK3 1.21.1.1. Rust działa w natywnej DLL
w procesie gry. To osobny projekt od [ocenianego wcześniej aradix85/CK3-access](ocena-ck3-access-20261024.md).
GitHub API nie wskazuje licencji, w drzewie brak pliku licencyjnego
projektu, a Cargo.toml nie deklaruje licencji. Wykorzystanie samej idei
we własnej implementacji jest właściwą drogą do czasu ustalenia warunków
przejęcia kodu. [Metadane repozytorium](https://api.github.com/repos/gomods1/ck3_access),
[lokalny spis źródeł i hash archiwum](../build/reports/gomods-ck3-review-20261208/62a0c00c012fa037f2a1733db950ae468dc1d899/source-index.json),
[bramka wersji](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/game/build.rs#L10-L34).

## Jak działa wspólny mechanizm

1. Kolektor wybiera ostatni nieukryty element warstwy z przyciskiem
   i pomija wskazane warstwy techniczne. Potomków czyta w kolejności
   drzewa, odrzucając ukryte dzieci i niespójne wskaźniki rodzica.
   [Wybór okna](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L596-L625),
   [przejście po drzewie](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/game/gui.rs#L233-L251).
2. Wspólne reguły składają z widgetów przyciski, tekst, pola edycji,
   selektory, suwaki i powtarzalne wiersze. Wiersz ma własną pozycję,
   a dodatkowe kontrolki idą za nim. Pochodzenie podpisu ma znaczenie:
   preferowany jest dedykowany widget tekstu, potem tekst poddrzewa
   i powiązania strukturalne. Nazwa techniczna lub skrót daje słabą
   etykietę. Kolektor rozdziela zakładki, listy, główne kontrolki i nagłówek.
   [Podpisy](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L676-L709),
   [składanie pozycji i sekcje](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L863-L1261).
3. Strzałki i Tab pracują na zbudowanej liście. Skan działa okresowo,
   zwykle co 100 ms, a przy długiej lub uciętej liście co 1 s. Pomocnicze
   odczyty są zapamiętywane na czas skanu. Odświeżanie próbuje zachować
   pozycję według widgetu, potem według tekstu lub miejsca w sekcji.
   [Odświeżanie](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L1264-L1380),
   [budżet i cache](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L1994-L2025).

## Granice przydatności

- **Zakres okna.** HUD i mapa mają własne reguły. Dla modala kod zgaduje
  zakres po nienazwanym przycisku o rozmiarze prawie całego okna. Wskaźnik,
  kolejność warstwy i flaga ukrycia dają wskazówki do porównania, ale
  nie wystarczają do potwierdzenia modalności, zasłonięcia i fokusu EU5.
  [HUD](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L18-L108),
  [modal i okna równoległe](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L762-L860).
- **Kompletność i prywatność.** Skan może opublikować uciętą listę.
  Identyczne podpisy mogą usunąć osobny tekst o innym znaczeniu.
  Przy odświeżeniu pozycja może trafić na inny obiekt o tym samym
  początku podpisu. Kod zbiera tekst edytorów i automatycznie zapisuje
  zrzuty GUI oraz listy pozycji. EU5 potrzebuje jawnego pochodzenia
  tekstu, wyłączenia danych prywatnych i odmowy przy braku kompletności
  wymaganej przez dany czytnik.
  [Publikacja po skanie](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L1272-L1376),
  [zrzut GUI](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/game/gui.rs#L258-L290).
- **Akcja.** Enter faktycznie wywołuje obsługę przycisków i osobne ścieżki
  dla typów kontrolek. Kod sprawdza klasę i oczekiwane handlery oraz
  obserwuje wybrane zmiany, np. pojawienie się listy. Zwykłe kliknięcie
  opiera się jednak także na stanie zapisanej pozycji i wyniku handlera.
  EU5 potrzebuje świeżych bramek i potwierdzenia konkretnego skutku.
  [Nawigacja i Enter](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L1698-L1770),
  [wywołanie zdarzenia](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/game/actions.rs#L35-L67).
- **Tooltipy.** Nowa wskazówka to odczyt najwyższego wpisu stosu
  z właścicielem widgetu. Zmiana pozycji wywołuje hover, potem kod
  czeka na treść i sprawdza powiązanie ze źródłem. Odczyt awaryjny
  bierze cały root tooltipów, a odczytane odnośniki nie mają odbiorcy
  w przeglądanej wersji. Brak ścieżki klawiaturowej wejścia w odnośnik
  i powrotu do rodzica. Sam pomysł z właścicielem warto brać pod uwagę
  jako wskazówkę badawczą, z odrębnym dowodem dla EU5.
  [Odczyt stosu](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/game/tooltip.rs#L20-L70),
  [hover i sprawdzanie właściciela](https://github.com/gomods1/ck3_access/blob/62a0c00c012fa037f2a1733db950ae468dc1d899/src/nav.rs#L1518-L1608).

## Następny krok dla EU5

EU5 ma już wspólne narzędzia offline do katalogowania GUI, rozwijania
deklaracji i wiązania ich z próbką. Nawigacja w grze korzysta z osobno
potwierdzonych powierzchni. Nowością do oceny jest wspólne składanie
publicznych pozycji z jednego potwierdzonego poddrzewa: rodzaj kontrolki,
podpis ze źródłem, grupa i kolejność. Pierwszą próbę warto wykonać
offline na jednej publicznej sekcji Ustawień, jeśli istniejąca próbka
pozwala oddzielić jej poddrzewo od prywatnych edytorów. Porównanie
z dedykowanym czytnikiem ma wykazać dodatkowe, brakujące i błędnie
połączone pozycje, z zachowaniem identycznych podpisów różnych obiektów.
Wynik zdecyduje, które reguły warto uogólnić w narzędziach badawczych.
[Katalog GUI](katalog-i-aktualizacje-gui.md),
[dotychczasowe dopasowanie offline](proba-ck3-menu-dziesiec-20261024.md),
[obsługa obszarów Ustawień](ustawienia-trzy-obszary-20261003.md).
