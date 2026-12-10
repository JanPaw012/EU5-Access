# CK3 Access — stan i przydatność, 24 października 2026

## Wynik i pochodzenie

CK3 Access jest obecnie wartościowym warsztatem badawczym z działającym
prototypem czytnika okien. Nie jest gotowym pakietem dla gracza ani gotowym
zamiennikiem architektury EU5 Access. Najbardziej przydatne do przeniesienia
są metody parsowania GUI i dopasowania do drzewa, kontrolowanego wyznaczania
pól pamięci oraz raportowania pokrycia i niepełności. Sam Python nie jest
źródłem tych korzyści; może służyć do ich implementacji w narzędziach.

GitHub API24 października wskazało HEAD
`ceb082e5b4913d263ad33cfb089235533375b71e` z23 października14:58:02UTC.
Drzewo truncated=false,153 commity przed naszym czystym lokalnym punktem
odniesienia `3c8e6052c88f30d1712c845dd137304c5a48a6a7`.
[Metadane drzewa](../build/reports/ck3-access-review-20261024/tree.json),
[porównanie API](../build/reports/ck3-access-review-20261024/comparison.json),
[manifest34 wybranych źródeł](../build/reports/ck3-access-review-20261024/sources.json).
Stare ARCHITECTURE.md usunięto; aktualny opis przeniesiono do README.
Publiczna strona zwrócona przez wyszukiwarkę miała starsze dane, dlatego
ocena opiera się na plikach pobranych po tym dokładnym commicie.

Przegląd obejmuje README/CHANGELOG/licencję/zależności, wybrane moduły
parsera, derivation, drzewa, widoczności, czytnika, kanału i wejścia oraz
kilka źródeł testów. Nie jest pełnym audytem wszystkich ścieżek.
Nie uruchamiano ani nie importowano skryptów CK3, kompilacji, testów,
instalatorów, gry lub nowych sond. Nie zmieniono lokalnego klonu referencyjnego,
własnego kodu/DLL, ustawień ani bieżącej fazy60 EU5.

[Licencja](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/LICENSE)
pozostaje MIT, copyright2026 aradix85; zachowano jej kopię ze źródłami.
Nie przejęto implementacji do produktu. requirements.txt łączy zależności
narzędzi, OCR pomiarowego i sprawdzeń; nie należy automatycznie instalować
całej tej listy lub uznawać jej za wymagania czytnika EU5. Przed integracją
wybranego fragmentu potrzebne są jego atrybucja i przegląd używanych zależności.

## Co zmieniło się w stanie projektu

[README](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/README.md)
i [CHANGELOG](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/CHANGELOG.md)
nadal określają projekt jako research, bez wydania i instalowalnego moda.
Aktualnie deklarowane środowisko to CK3 1.20.1.2 bez modów oraz NVDA2026.2;
starszej deklaracji1.19 z modami nie należy przedstawiać jako obecnego testu.
Poniższa lista opisuje stan HEAD, nie153 osobne nowe funkcje. Podstawowy
czytnik, parser i część metod badawczych były już w lokalnej3c8e605;
starszy opis strony zwracany przez wyszukiwarkę nie pokazywał tego zakresu.

- Istnieje czytnik live z Góra/Dół, F12 włącz/wyłącz i Delete wyjaśnienia,
  komunikatami wydarzeń/toastów oraz mową i brajlem. Nieaktualny jest opis
  projektu jako samego odczytu bez warstwy prezentacji.
- README sekcja6.4 i commit HEAD opisują Enter klikający bieżący widget jako
  przyszłe działanie. reader.py nie ma ścieżki aktywacji Enterem. Narzędziowe
  kliknięcia istnieją, ale nie dowodzą gotowej aktywacji w czytniku gracza.
- Autor deklaruje mapę282 okien i zebranie249 przez narzędzia. Obie liczby
  występują też w claims.json; nie oznaczają249 kompletnych dostępnych okien.
- claims.json ma5825 tekstów dopasowanych do GUI na6475 tekstowych widgetów,
  około90%. Dla nazw51725/53760, około96,2%. To dane autora, bez naszego
  ponownego pomiaru. Komentarz pairing.py z98,4% opisuje dawną małą próbkę,
  nie aktualny wynik całego zbioru.
- Kod rozdzielono na channel.cpp/input.cpp/channel.h; dodano testy kanału,
  niepełnego drzewa, połączenia, odczytu bez okna i szukania root tooltipu.
  Źródła testów i konfiguracja mypy/ruff/clang-tidy są widoczne; nie
  uruchamialiśmy ich ani nie potwierdzamy aktualnego PASS całego zestawu.
- Wprowadzono dalszą obsługę CK3 1.20 i zmiennych globalnych, wyprowadzanie
  root tooltipu oraz poprawki parsera GUI. To deklarowana i zakodowana
  adaptacja określonych wersji, nie dowód odporności na dowolny przyszły patch.

## Rozwiązania warte wykorzystania

| Mechanizm | Co potwierdza przegląd kodu | Przydatność dla EU5 |
| --- | --- | --- |
| [guimap.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/guimap.py) | Jeden parser/tokenizer, rozwijanie typów/using/block, dziedziczenia i warstw; rozpoznanie nadpisania atrybutów. | Wysoka jako narzędzie badawcze: szybsze ustalenie, co zasila kontrolkę i jakie callbacki deklaruje. Semantykę kolejności i nadpisań trzeba sprawdzić na plikach oraz konsumentach EU5. |
| [pairing.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/pairing.py) | Dopasowanie dzieci według klasy/kolejności z krokami pair/repeat/disk/live; jedna deklaracja może odpowiadać wielu wierszom. Nazwy służą dodatkowej ocenie. | Wysoka przy nienazwanych widgetach. Wynik to kandydat do wiązania; nie gwarancja jednoznaczności, świeżości lub zgoda na aktywację. Około90% pokrycia nie wystarcza do bezwarunkowego użycia całej mapy. |
| [derive.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/derive.py) | Wyznaczanie pól rodzic/dzieci/licznik/nazwa/tekst/geometria, sprawdzenie wzajemnych relacji i próby stanu zamknięte→otwarte→zamknięte z oknem kontrolnym. | Wysoka do proponowania i sprawdzania układów po aktualizacji. Nasz prototyp już korzystał z tej idei. Nowy rozwój powinien generować raport kandydatów dla zgodnego EXE, nie samoczynnie zmieniać dopuszczenie DLL. |
| [windowmap.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/windowmap.py) oraz claims/check | Porównywanie katalogu okien z tym, co buduje gra; jawne liczby i reguły liczenia. | Wysoka do audytu luk rodzin GUI/modeli/rendererów. Nie wymaga uruchamiania całej automatycznej ścieżki otwierania okien. |
| [screens.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/screens.py), reading.py | Ogólny odczyt uzupełniony małymi plikami wyjątków kolejności/skrótów, weryfikacja odniesień do rozwiniętego GUI. | Średnia/długoterminowa dla publicznej prezentacji; oddziela kolejność mowy od odczytu. Nie zastępuje naszych obszarów, prywatności, pełnych modeli i ACK. Część opisanych pól plików screen jest jeszcze niepodłączona. |
| reader.py: counts/toast | Wąskie liczniki dzieci warstw i stan konkretnego toasta jako sygnały, bez ciągłego pełnego chodzenia po drzewie. | Przydatny wzorzec pomijania pracy bez postępu, częściowo już stosowany u nas. Niezmieniony count nie dowodzi niezmienionego tekstu, modelu, modalności lub źródła. |
| widgettree.py i kanał | Jawne missing/utrata fragmentów; oddzielenie pustego wyniku od błędu. | Przydatne dla czytelnych odmów i raportów pokrycia. Ich odczyt dopuszcza ostrzeżoną niepełną prezentację; nasz pełny dokument nadal wymaga własnego kontraktu kompletności. |
| [speech.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/nvda/speech.py) | Jedno output dla mowy i brajla, osobne failure oraz replace/queue, Recorder do testów bez NVDA. | Przydatne do spójności kanałów i sprawdzeń. Nie wymaga przenoszenia naszego Controller Client poza proces ani zmiany architektury. |

Ważna korekta między starym a nowym opisem: README mówi teraz o wykonaniu
wszystkich onclick danego bloku w kolejności. Nie zakładamy dawnego twierdzenia
„działa tylko ostatni”. EU5 ma już rozpoznane pełne pary callbacków, np.
Prev/Next + Apply w Zasadach. Parser z innej wersji silnika jest wskazówką,
nie dowodem semantyki EU5.

## Tooltipy — co jest, a czego nie wykazano

derive.tooltip_root znajduje osobny `_tooltip_root_` przez global→holder→parę
rootów, zapisuje trasę i przy użyciu sprawdza root głównego drzewa oraz nazwę
sąsiada. Test test_tooltip_root.py obejmuje poprawną/starą trasę i ponowne
wyznaczenie. To użyteczna metoda badania korzeni bez pełnego skanu.

Sama nazwa `_tooltip_root_` nie dowodzi aktualnego tekstu. README wprost
zaznacza, że root zachowuje poprzednią treść. Punkt hover gry podąża za
rzeczywistym wskaźnikiem przy grze na pierwszym planie; samo postowanie
wiadomości myszy go nie ustawia. Nie jest to odpowiednik naszego Alt+T
na wybranej pozycji bez uzależnienia od myszy.

[Reader.explain](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/reader.py)
używa wyjaśnienia zapisanego w aktualnej liście. reading.explanation szuka
u widgetu/przodków klucza tooltip/tooltip_text, bierze pełne zdanie lokalizacji
i odrzuca luki dynamicznych wyrażeń. Nie wykonuje ich ani nie buduje
pełnego dokumentu przez fabrykę tooltipu. Nie wykazano kompletnego,
rekurencyjnego czytnika rzeczywistych dzieci z powrotem do rodzica.

Wniosek dla bieżącego EU5: jest inspiracja do odkrywania trasy i szukania
źródła na właściwym przodku. Nie ma gotowej naprawy naszego ScrollVBox,
znaczenia zastosowanych właściwości, PRE/POST, modelu dziecka, dzierżawy
publikacji lub Escape. Kontrakty są w
[raporcie EU5](tooltipy-escape-zasady-20261020.md) i najwyższym STATUS;
próba60 pozostaje odrębna. Nie ponawiano żadnej próby na potrzeby tej oceny.

## Granice, których nie przejmujemy

- Reader.move czyta zapisaną listę, a refresh odbudowuje ją od początku.
  Nie ma naszego pełnego świeżego dowodu źródła na każdym takim ruchu.
  Model odświeżania nie jest gotowym zamiennikiem własności i walidacji EU5.
- W input.cpp przejęcie dotyczy keydown/syskeydown i tabeli VK. Nie
  przenosimy tego jako rozwiązania modyfikatorów, down/up, pauzy i NVDA.
  give_back w Pythonie nie jest dowodem bezpiecznego zachowania po każdym
  możliwym zaniku procesu czytnika. Nie wykonano testu tej sytuacji.
- channel.ask odmawia ponowienia po RuntimeError/timeout, ale po OSError
  otwiera połączenie i próbuje komendy ponownie. Kod nie rozdziela tu
  odczytów i akcji; nie daje to dowodu dokładnie jednego wykonania po utracie
  odpowiedzi. Test opóźnionej odpowiedzi nie obejmuje wszystkich awarii
  po wykonaniu. Nasze tokeny, drain, świeży ACK i brak replay pozostają.
- build_key w derive to rozmiar i mtime EXE, nie SHA256. Dla EU5 zachowujemy
  dopuszczenie po zgodnym obrazie i osobną sesję/adresy/model/generację.
- Bity stanu, offsety, format ciągu, clipping i kolejność warstw CK3 nie
  są dowodem dla EU5 mimo wspólnych nazw klas. Test badawczy zamknięcia
  jednego okna nie potwierdza modalności i aktywacji każdego innego.
- Narzędzia states/hand/openers mogą otwierać okna, używać klawiszy,
  konsoli, tworzyć zapisy lub rozpoczynać stan gry. Są materiałem do czytania,
  nie zgodą na ich wykonanie lub automatyczne sekwencje w EU5.
  OCR tamtego warsztatu nie przywraca OCR w naszej DLL.
- Prywatne pola i konta nie trafiają do ogólnego harvestu/logowania. Nowy
  ogólny czytnik nie może automatycznie publikować treści nieznanych edytorów.

## Zalecany zakres dalszego wykorzystania

Najmniejszy sensowny kolejny etap, dopiero po osobnym zleceniu: odczytowy
parser rozwiniętego GUI i raport dopasowania jednego znanego publicznego okna
do istniejącej próbki EU5. Porównać rozpoznane wiązania z naszym potwierdzonym
kontraktem; jawnie wypisać brak/niejednoznaczność, bez aktywacji i bez potrzeby
nowego uruchomienia gry, jeśli istniejąca próbka wystarczy. To sprawdzi
przydatność metody przed budową uniwersalnego resolvera lub zmianą języka.

Drugi kierunek to raport luk wspólnych rodzin/typów i kandydatów układu po
zmianie EXE. Nie rozszerzamy od razu zwykłej obsługi ani nie zmieniamy
architektury na zewnętrzny host Python. Odpowiada to K-EXE/K-GUI/K-MODEL/
K-TEXT/K-INPUT/K-HWND/K-ACTION/K-TOOLTIP/K-SPEECH z
[mapy kontraktów](kontrakty-wspolne.md).

Ocena nie wprowadza nowej funkcji lub klawisza do próby. Wyniki autora
i przeczytane fixtures pozostają odrębne od naszego runtime i oceny NVDA.
Sprawdzono zgodność hashów34 pobranych plików oraz598 lokalnych odnośników
w raporcie, API, katalogu i STATUS; bez brakujących celów lub kotwic.
