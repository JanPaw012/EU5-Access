# Lokalizacja podpisu menu — 24 października 2026

## Wynik

**Dla czterech badanych podpisów luka została wyjaśniona statycznie.**
Parser właściwości GUI korzysta z kompilatora lokalizowanych ciągów.
Klucz przechodzi przez aktywny lokalizator gry, wynik zostaje skompilowany,
a wykonanie skompilowanego ciągu dostarcza wartość właściwości `text`.
Dopiero tę wartość otrzymuje wcześniej rozpoznany setter przycisku
i jego dedykowane dziecko tekstowe.

To nie automatyczne dziedziczenie klucza przez dowolne dzieci ani samo
odczytanie pliku YAML przez silnik w chwili wywołania settera.
Polskie zasoby czterech kluczy są zgodne z publicznymi podpisami archiwum:
**4/4**, bez nowych pomiarów pamięci lub NVDA.

| Klucz deklaracji | Polski podpis zgodny z archiwum | Zasób lokalny |
| --- | --- | --- |
| ACHIEVEMENTS_LABEL | Osiągnięcia | game/main_menu/localization/polish/_achievements_l_polish.yml |
| SETTINGS | Ustawienia | jomini/main_menu/localization/settings/settings_l_polish.yml |
| CREDITS | Twórcy | game/main_menu/localization/polish/interfaces_l_polish.yml |
| QUIT | Wyjdź | game/main_menu/localization/polish/interfaces_l_polish.yml |

## Źródła

Najpierw przeczytano [poprzednią próbę i drogę settera](proba-ck3-menu-offline-20261024.md#przekazanie-podpisu-przycisku-do-dziecka),
[kontrakt aktualizacji właściwości](../build/reports/tooltip_engine_refresh-contract-20261008.md),
istniejący kod oraz [aktywną lokalizację](lazy-nazwy-lokalizacja-20261004.md).
Świeżo sprawdzono manifest Steam app3450310/build24187685,
`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`,
FileVersion1.0 i SHA256
`C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`.

Celowana Ghidra12.1.4 działała na istniejącym zgodnym programie EU5Static
w realnym TEMP, bez pełnej autoanalizy, importowania nowej kopii EXE
lub zachowania zmian transakcji. Ciała funkcji pozostały w TEMP.
[Manifest dowodów](../build/reports/menu-text-localization-evidence-20261024.json)
zachowuje hashe dziewięciu raportów Ghidry/29 celowanych dekompilacji
(wraz z odrzuconymi tropami) oraz13 artefaktów instrukcji Capstone.
Nie są to29 nowe funkcje dostępności ani testy runtime.

Własne [narzędzie xref](../tools/Study-EU5TextLocalizerXrefs-20261024.py)
wykorzystuje przejrzaną część przygotowania PE z istniejącego
[narzędzia statycznego](../tools/Study-EU5ButtonTextStatic-20261024.py),
bez wykonania jego CLI. Zapisuje metadane kandydatów, nie ciała gry.
Surowy trafiony bajt E8 lub stała8F nie jest dowodem granicy instrukcji;
wnioski oparto dopiero na potwierdzonym przepływie Ghidry i instrukcjach.

## Ustalony przepływ

| Etap | Dowód i znaczenie |
| --- | --- |
| Rejestracja | 321B460 rejestruje text8F i raw_text917 przez E2D150. Wspólny callback parsowania to328A6A0. Nazwy tokenów potwierdzają tablice66D4F10/18 i66DA160/168. |
| Parsowanie ciągu | 328A6A0 odczytuje wartość tekstową. Zwykła droga używa rejestru32A1D00 i3168A20; nowa zawartość jest analizowana przez3289220, a utworzony obiekt3289500 jest dołączany do własnej reprezentacji wyrażenia. Nie wolno pominąć tej gałęzi i uznać samego ciągu źródłowego za wynik. |
| Kompilacja | 3289220 zachowuje źródło, przygotowuje wejście przez357F740 i wywołuje352D9E0. Wynik zawiera segmenty skompilowanego tekstu i zależności modeli; funkcja może odmówić kompilacji. |
| Właściwa lokalizacja | 352D9E0 zaczyna od357C660. To istniejąca droga przez3583960 do bieżącego managera i jego aktywnej tabeli języka. Następnie352D9E0 kompiluje lokalizowaną treść, w tym ewentualne wyrażenia. |
| Kontrola klucza | 3289D10 sprawdza obecność klucza przez3580C00 przy aktywnej tabeli, z wyjątkiem raw_text917/raw_tooltip918; rozpoznaje również pełne wyrażenie w nawiasach. Jest to kontrola diagnostyczna, nie sam formatter i nie dowód, że brakujący klucz ma poprawny podpis. |
| Obiekt wyniku | 3289500 tworzy obiekt przez3289680, VT657D1F8. 3289B70 kopiuje skompilowane segmenty i zależności. Zachowane źródło znajduje się w obiekcie przy48. |
| Wykonanie | Virtual8 tego obiektu to3289870. Wykonuje segmenty przez352EA10, a910F40 umieszcza wynik w typed Any. Wywołujący otrzymuje również informację o niepowodzeniu. |
| Właściwość GUI | Istniejąca droga31409E0 ocenia powiązane wyrażenie przez351DC30, porównuje typed Any i stosuje wartość przez widget.VT70. To łączy wynik z wcześniej potwierdzonym text8F →32929C0 →dziecko908/VT248 →323AFE0 →VT280/3233680 →3C8. |
| Zmiana języka | Konstruktor3289680 rejestruje observer357E8C0 z callbackiem328A050. Callback ponownie kompiluje zachowane źródło przez3289220 i aktualizuje segmenty przez3289B70. Nie jest to dowód nowej próby zmiany języka w grze. |

Nie trzeba wywoływać żadnej z tych funkcji do bieżącego odczytu
dostępności: jej odbiorcą pozostaje zastosowany publiczny tekst3C8.
Nie zmieniono K-READ, utrzymywania kontekstu, ABI aktorów lub warunków
widoczności. Wskazane ABI wynikają ze statyki; nie stanowią nowego
dopuszczenia do wywołań gry.

### text oraz raw_text

Oba pola mają wspólny parser i wspólną drogę kompilacji ciągu.
Potwierdzony wyjątek917/918 w3289D10 pomija kontrolę obecności klucza,
**nie wyłącza wywołania kompilatora lokalizacji**. Z tego kodu nie wynika
reguła „raw_text zawsze zwraca dosłowny tekst”. Nie budujemy takiego
uproszczenia w narzędziu offline. Ocena pełnych wyrażeń, ikon, formatów,
odwołań do modeli i zachowania nieistniejących kluczy pozostaje poza
próbą czterech prostych, istniejących kluczy.

Wcześniejsze szukanie wyłącznie bezpośrednich wywołań357C660 w obszarze
GUI nie dawało właściwego wyniku: pośredni kompilator352D9E0 znajduje się
poza tym wąskim obszarem. Badane32ED770,30FFCB0,322F170,316ED40
i3138610 dotyczyły pobocznych komunikatów lub formatowania skrótów;
ich robocze etykiety „Candidate” nie są dowodem drogi podpisu menu.
Renderer32BEB80 i helper32BF3E0 również nie stanowią wykazanej tu zamiany
klucza menu na tekst; rozstrzygająca jest droga kompilatora3289220.

## Małe sprawdzenie offline

[Narzędzie czterech kluczy](../tools/Study-EU5MenuLocalizedKeys-20261024.py)
odczytało trzy wskazane pliki jako UTF-8-sig. Wymaga l_polish, jednego
dokładnego klucza oraz prostego cytowanego literału bez wyrażeń,
stylów lub escapingu. Nie jest ogólnym parserem YAML ani emulatorem
lokalizacji EU5. Porównało nowe dane zasobów z zachowanym
[wynikiem archiwum](../build/reports/ck3-menu-expansion-offline-20261024.json):
4/4 zgodne,0 brakujących,0 niejednoznacznych i0 różnych podpisów.
[Wynik i hashe](../build/reports/menu-localized-keys-offline-20261024.json).

Wyszukiwanie czterech nazw w polskich plikach game/jomini dało po jednym
wpisie; clausewitz nie dodał tych kluczy. Nie badano aktywnych modów ani
innych sposobów nadpisania zasobów. To zgodność jawnych plików z archiwum,
nie odczyt bieżącej tabeli języka działającej gry.

Jedno celowane uruchomienie narzędzia PASS:1 dodatni fixture i4 odmowy
(brak klucza, duplikat, inny język, dynamiczne wyrażenie). Te odmowy
sprawdzają własny wąski reader, nie zachowanie gry dla błędnej lokalizacji.
Nie ponawiano wcześniejszej próby8/8 poddrzew ani udanych prób NVDA.

Niezależnie sprawdzono hashe EXE przed i po odczycie, granice pdata/unwind,
rejestrację callbacku, wywołanie357C660, slot wykonania skompilowanego ciągu
i pochodzenie observera. Końcowy zestaw12 zakresów funkcji ma pełny
liniowy decode Capstone; dodatkowy fragment rejestracji jest tylko
fragmentem funkcji, nie pełnym dowodem całej321B460. Ghidra potwierdza
pełne przepływy funkcji potrzebnych wnioskom. Artefakty instrukcji i ciał
gry znajdują się wyłącznie w TEMP; w repozytorium pozostają własne
narzędzia, metadane i wnioski.

## Zakres kontraktu i następny krok

Identyfikacja: zgodny EXE C0DB, rodzina zarejestrowanych ciągów GUI,
cztery proste publiczne klucze menu. Zależności: K-EXE, K-TEXT oraz
K-LOCALE; powiązanie podpisu z widocznym przyciskiem nadal wymaga K-GUI.
Aktywna tabela i powiadomienia przeładowania pozostają określone przez
wcześniejszy kontrakt lokalizacji. Nie zastępuje jej wybrany język
w ustawieniach ani plik o nazwie polish.

Kompilator tworzy własne segmenty i obiekty z refcount; argument źródłowy
nie staje się własnością czytnika. Zależności modeli i zmiana języka
wykluczają użycie dawnego wyniku jako świeżego tekstu. Nie wywoływano
kompilatora, observera, setterów ani evaluatorów gry; nie potwierdzono
nowego kontraktu ich wątku/lifetime. Nie czytano prywatnych edytorów
i nie rozszerzono ich logowania. Symboliczna nazwa fabryki buttonText
z poprzedniego etapu pozostaje osobnym ograniczeniem; nie jest luką
w wykazanym tutaj przetwarzaniu klucza lokalizacji.

**Badanie tej luki zakończone.** Bez startu EU5, nowego runtime/NVDA,
kompilacji lub zmiany DLL; brak nowej funkcji i klawisza do próby.
Gra nie jest potrzebna, można zamknąć ją zwykłym sposobem, jeśli nadal
działa. Nie sprawdzano obecnego procesu.

Jeden następny krok badania CK3: porównanie offline pozostałych sześciu
publicznych przycisków menu. Nowe narzędzie powinno zachować rozróżnienie
klucza, zlokalizowanego wyniku oraz pochodzenia tekstu dziecka, bez
uznawania statycznej lokalizacji za dowód widoczności lub aktywacji.
