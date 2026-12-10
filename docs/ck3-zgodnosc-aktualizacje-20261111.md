# CK3 Access: zgodność po aktualizacjach i zastosowanie w EU5

11 listopada 2026. **CK3 ma rzeczywiste mechanizmy ponownego znajdowania danych po patchu. Nie ma dowodu automatycznej zgodności całej funkcjonalności po dowolnej aktualizacji.** Najbardziej użyteczna dla portu EU5 jest automatyzacja ustalania i sprawdzania kandydatów profilu, oddzielona od dopuszczenia natywnych wywołań.

## Źródła i granice przeglądu

Podstawą jest commit `ceb082e5b4913d263ad33cfb089235533375b71e` z 23 października 2026: [manifest 34 źródeł](../build/reports/ck3-access-review-20261024/sources.json), [drzewo](../build/reports/ck3-access-review-20261024/tree.json), [porównanie](../build/reports/ck3-access-review-20261024/comparison.json). Ponownie sprawdzono SHA256 wszystkich 34 kopii: 34 zgodne, 0 różnic. Licencja MIT, copyright 2026 aradix85: [LICENSE](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/LICENSE). Przejęte istotne fragmenty wymagają zachowania informacji o autorze i licencji; w tym etapie nie przejęto kodu do DLL.

Lokalny `.reference/CK3-access` jest starszy: `3c8e6052c88f30d1712c845dd137304c5a48a6a7`. Brakujące w nowszym pakiecie memory/model/calibrate/numbering/database/anchor są według comparison.json zmienione. Tree.json zachowuje nazwy, lecz nie blob SHA; nie można potwierdzić zgodności starszych plików z nowszym commitem. Poniżej oznaczono osobno wnioski z tego starszego kodu.

Nie potwierdzono najnowszego HEAD z 11 listopada. Web zwrócił starszą stronę, API nie było dostępne, terminal bez eskalacji zgłosił błąd DNS. Oczekiwanie na jedną eskalowaną próbę pobrania anulowano; brak wyniku wykonania i pobranych plików. Nie uruchamiano ani nie importowano skryptów CK3, jego testów, DLL lub gry. Wyniki patchy w CHANGELOG pozostają wynikami autora.

## Co rzeczywiście adaptuje się do patcha

| Mechanizm | Rzeczywiste zachowanie kodu | Granica |
|---|---|---|
| Adresy vtable z RTTI | `vtablemap.py:35–64` pobiera klasy z bieżącego EXE, dodaje bieżącą bazę modułu i przekazuje listę do kanału. Brak RTTI lub klasy bazowej kończy się odmową. | Przeniesienie tabel nie wymaga ręcznego RVA. Nazwy klas, format RTTI i semantyka obiektu nadal są założeniami. |
| Pola widgetu | `derive.py:437–465` wyznacza parent, children, count, size, position, name i text ze skanu żywych obiektów oraz porównania z GUI/lokalizacją. | Jest to wyszukiwanie danych i relacji, nie automatyczne rozpoznanie ABI funkcji. |
| Zapis profilu i recheck | `derive.py:63–66, 608–618, 944–1000`: cache pod kluczem EXE, ponowny test na starcie, ponowne wyznaczenie po wykrytym błędzie. | Klucz to rozmiar i sekundowe mtime, nie hash obrazu; `recheck=False` jawnie omija część sprawdzeń. |
| Flaga i alpha | `derive.py:483–575`: otwarcie → zamknięcie Character Window, porównanie z Council Window pozostającym zamkniętym; wymagany dokładnie jeden kandydat flagi i alpha. | Potrzebny odpowiedni stan gry i niezmieniona semantyka wartości. W trybie gracza autor prosi o F1 dwa razy; nie jest to zawsze bezobsługowe. |
| Trasa global→tooltip-root | `derive.py:624–699` sprawdza zachowaną trasę przy użyciu; przy zmianie szuka pointera do znanego root i sąsiada o nazwie tooltip-root, potem holdera w zapisywalnych stronach EXE. | Odnajduje strukturę i trasę. Nie rozstrzyga, czy zachowany tekst tooltipu jest bieżący. Wybór holdera ma regułę rankingu, a nie dowód jedynej możliwej semantyki. |
| Brak domyślnych offsetów w kanale | `dll/channel.cpp:20–24, 337, 517–547`: kanał wymaga konfiguracji pól i vtable; zgłasza brakujące odczyty, limity i błędne polecenia. | Otrzymanie poprawnych liczb przez `set` nie dowodzi ich znaczenia. Walidacja semantyczna pozostaje po stronie wyznaczania profilu. |

Odnośniki do przypiętego kodu: [vtablemap.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/vtablemap.py#L35), [derive.py](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/derive.py#L437), [channel.cpp](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/dll/channel.cpp#L517).

To realne ograniczenie kosztu zmian adresów i przesunięć pól. CHANGELOG:30–34 opisuje sprawdzenie CK3 1.20.1.1/1.20.1.2 i ponowne wyznaczenie przesuniętych globali; linie 82–84 wcześniejszą kontrolę 1.20.0.3. Nie powtórzyliśmy tych pomiarów. [CHANGELOG](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/CHANGELOG.md#L30).

## Dlaczego pełna obietnica jest zbyt szeroka

README:16 deklaruje „every memory offset is derived”, a sekcja 6.2 mówi, że układ nie jest zakodowany na stałe. W kodzie są istotne wyjątki:

- **Stała skala:** `onscreen.py:148` zawiera `OWN_SCALE = 0x110`; `derive.py:891–911` wprost zaznacza, że nie jest wyznaczana. Kontrola może wykryć zmianę, ale nie znajduje jej nowego offsetu. Komentarz tego testu zaznacza też brak pomiaru na załadowanej grze 1.20.1.2. [Kod](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/tools/ck3/derive.py#L891).
- **Stały format napisu:** `channel.cpp:198–223` przyjmuje nagłówek 32 bajty, length+16, capacity+24 i inline przy capacity==15. Znalezienie nowego początku pola nie naprawi zmiany reprezentacji ciągu. EU5 używa naszego innego, 16-bajtowego dekodera PdxString. [Kod](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/dll/channel.cpp#L198).
- **Stałe znaczenie bitów i kształt pamięci:** `onscreen.py:79–97` definiuje 02/08/20, `derive.py:33` ogranicza próbkę do CHUNK=420, a wyszukiwanie zakłada określone szerokości/wyrównania. Zmiana znaczenia, rodziny obiektu lub wyjście pola poza zakres wymaga rozszerzenia algorytmu, a nie tylko nowego skanu.
- **Część rozstrzygnięć jest heurystyczna:** `derive.py:136–234` dopuszcza 99% zakończonych łańcuchów parent, 95% zgodnych count i w wariancie children 80% próbki. Count raportuje drugiego kandydata, ale nie wymaga przewagi nad nim. Size:267–283 zwraca pierwszy pasujący, name/text:398–428 najlepszy wynik bez jawnego odrzucenia remisu. To dobre generatory kandydatów, lecz nie dowód jednoznaczności dla aktywacji EU5.
- **Recheck ma konkretny, niepełny zakres:** `derive.py:830–863` bada relacje dzieci, proporcje root, nazwy, pozycję, skalę i visibility. Nie sprawdza ponownie pola text w tej funkcji. `quick_root:745–779` może zakończyć po pierwszym drzewie >=1500 węzłów; komentarz wymaga ponownego pomiaru, jeżeli silnik zyska drugi duży root. EU5 właśnie ma wiele znanych korzeni.
- **Semantyka wymagała ręcznej poprawki:** CHANGELOG:62 i `tests/test_state_byte.py:3–12` opisują naprawę błędnego warunku „state==0 oznacza widoczne”, który odrzucał Activity Planner z bitem20. Ponowne znalezienie offsetu samo tego nie rozwiązało. Testy utrwalają zmierzone przypadki, nie dowodzą zgodności przyszłego patcha.
- **Aktywacja czytnika pozostawała planem:** README:121–122 mówi, że Enter klikający wybrany widget nie został jeszcze zbudowany. Kanał narzędziowy postuje wejście. Nie ma tu odpowiednika udowodnionej odporności naszego pełnego native Button event, ABI, właściwego wątku i ACK. [README](https://github.com/aradix85/CK3-access/blob/ceb082e5b4913d263ad33cfb089235533375b71e/README.md#L121).

Uczciwa interpretacja deklaracji brzmi: **projekt potrafi automatycznie odnaleźć część przeniesionych danych, dopóki pozostaje prawdziwy rozpoznany model ich kształtu i znaczenia; pozostałe zmiany wykrywa albo wymagają pracy autora.** To nadal wartościowa właściwość, bez gwarancji dowolnego patcha.

## Skanowanie wzorców, modele i aktualizatory

W przypiętym kanale `channel.cpp:407–468` polecenie `find` szuka dokładnego ciągu bajtów. Derive używa go m.in. do pointera do root; następnie sprawdza relacje. Nie jest to biblioteka gotowych sygnatur kodu maszynowego, która automatycznie odtwarza wszystkie funkcje po aktualizacji.

Starszy commit 3c8e605 uzupełnia obraz, lecz nie może dowodzić stanu nowszego:

- `tools/ck3/memory.py:60–154` skanuje PE/.rdata i MSVC RTTI, wiążąc COL/hierarchię z nazwami i vtable. To algorytm dla określonego formatu, nie kod niezależny od ABI.
- `anchor.py:78–151` znajduje exact vtable, szuka jego pointerów i globali; starszy wariant ma stały zakres modułu 0x6000000, bierze ograniczoną liczbę obiektów, a cache sprawdza kształt bazy. Nie należy przenosić tych warunków do EU5 jako zweryfikowanego profilu. [Starszy anchor](https://github.com/aradix85/CK3-access/blob/3c8e6052c88f30d1712c845dd137304c5a48a6a7/tools/ck3/anchor.py#L105).
- `model.py:291–385, 419` wyprowadza pola z porównania z zapisanym stanem postaci, a `calibrate.py:1–18, 34–49` wymaga właściwego zapisu; część wartości zmienia się przy ładowaniu. To kalibracja z dodatkowym źródłem, nie uniwersalny model bez udziału badacza.
- `numbering.py:186–200, 223–231` sprawdza układ i wyznacza go ponownie; ten wybór jawnie odrzuca remis. Równocześnie `numbering.py:49–61` zawiera niewyznaczane pola nagłówka, block 1024 i string 32. Nie wszystkie generatory mają takie same warunki jednoznaczności. [Starszy numbering](https://github.com/aradix85/CK3-access/blob/3c8e6052c88f30d1712c845dd137304c5a48a6a7/tools/ck3/numbering.py#L186).

W zachowanym pełnym spisie plików i przeczytanych źródłach nie znaleziono oddzielnego systemu automatycznych aktualizacji pluginów zastępującego port. Aktualizowanym artefaktem jest m.in. lokalna derivation/fields.json; nie należy mylić tego z instalowaniem nowego modułu zgodności. Brak nowszych sześciu plików ogranicza ocenę dokładnej implementacji modeli, ale nie zmienia wskazanych wyjątków w przypiętym rdzeniu.

## Konkretny wybór dla EU5

**Warto przejąć strategię i automatyzować port. Nie warto usuwać bramki EXE ani pozwalać statystycznemu dopasowaniu samodzielnie dopuszczać akcji.** Przyjęty kierunek to generator kandydatów profilu menu/Twórców, zasilany istniejącym parserem PE, wynikami analizy i ograniczonymi sondami. Pierwszy wdrożony zakres obejmuje wyłącznie exact RTTI i jest opisany poniżej; pola i akcje wymagają dalszych dowodów. Nie wymaga zewnętrznego hosta w zwykłej obsłudze DLL.

1. **Automatyczne kandydatury statyczne:** role exact RTTI/primary vtable, RVA z zakresami PE/.pdata, porównanie hierarchii i slotów oraz świadkowie instrukcji pól. Dane przypięte SHA256; brak/duplikat/zmieniona sygnatura dają unresolved. To można wyliczać ponownie dla nowego EXE bez ręcznego szukania każdego adresu. Część już wykonują obecne narzędzia EU5.
2. **Niezależna walidacja odczytu:** wskazane role i publiczne relacje owner/parent/children, string przez nasz dekoder, pole flags przez jego bieżącą szerokość i semantykę. Dwie stabilne próbki oraz otwarte→zamknięte z kontrolą niezależnego okna tam, gdzie badamy znaczenie stanu. Wyszukiwanie ograniczone do zatwierdzonych obiektów; bez kopiowania pełnego skanu prywatnych danych CK3.
3. **Jawny raport różnic:** unchanged / moved-and-proven / ambiguous / missing / ABI-or-behavior-changed. Zapis kandydatów i dowodów oddzielnie od profilu dopuszczonego. Taki raport wskazuje, które testy i pomiary trzeba powtórzyć po patchu, zamiast ponawiać całe badanie wszystkich okien.
4. **Dopuszczenie akcji osobno:** nowe Mode, sloty press/release, picker, input backend, modalność i wątek muszą mieć dowód kontraktu. Dopiero wtedy fixture, mały runtime Open/Back i ACK. Nie wystarczy, że klasa nazywa się tak samo albo nowy adres jest wykonywalny.

DB67 pokazuje oba przypadki: RTTI i strukturalne odszukanie Textbox +0x3C0 nadają się do automatyzacji propozycji profilu; zinline'owany Mode, zmienione sloty 0x108/0x110 i zmieniona szerokość inicjalizowanych flag wymagają analizy zachowania. Metody CK3 mogą skrócić pierwszą część, ale nie wykonują za nas drugiej. Nie zmierzono jeszcze oszczędności czasu.

## Wdrożony element warsztatu EU5

Powstał [tools/derive_eu5_gui_types.py](../tools/derive_eu5_gui_types.py), współdzielący parser PE z `compat_pe_20261111.py`. Wymaga jawnego EXE i ścieżki raportu. Z dokładnych nazw RTTI wyprowadza 16 ról menu/Twórców: podstawowe widgety, kontenery, Button/Textbox, układy, ScrollArea, modele FrontEnd/Credits i model kliknięcia. Nie zawiera stałych RVA ani domyślnego profilu gry. Brak typu, niejednoznaczny deskryptor lub primary vtable oznacza odmowę bez publikacji częściowej listy adresów.

To własna implementacja wykorzystująca istniejący parser EU5; nie skopiowano heurystyk CK3. SHA256 i tożsamość pliku są sprawdzane przed analizą i po niej. Raport zachowuje `image_size`, nazwy i powiązania RTTI oraz SHA256 narzędzia i parsera. Wynik `candidate_only` rozdziela wyprowadzone adresy typów od nierozpoznanych `field_offsets` i `native_abi`; zawsze ma `dll_admission=false`, a zgodność runtime pozostaje niezmierzona.

Przykład użycia przy następnym patchu:

```powershell
& '%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe' -B tools/derive_eu5_gui_types.py --exe 'C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe' --report build/reports/gui-type-candidates-db67-20261111.json
```

Wynik 11 listopada 2026: [raport DB67](../build/reports/gui-type-candidates-db67-20261111.json), 16 ról, 0 odmów, stabilny SHA256 `DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33`, `image_size=274079744`. Porównanie z datowanymi `compat-pe-20261111.json` i `compat-action-20261111.json` potwierdziło zgodność 16/16 RVA oraz hasha i rozmiaru obrazu. To niezależne uruchomienie nowego punktu wejścia, nie nowy pomiar działania gry.

[Testy](../tools/test_derive_eu5_gui_types.py): 4/4 PASS — pełny zestaw pozostaje kandydatem bez dopuszczenia DLL, brak typu, powtórzona primary vtable i zmiana SHA256 mimo zgodnych statystyk pliku. Początkową fałszywą odmowę na Windows usunięto po rozpoznaniu różnicy semantyki `st_ctime_ns` między `stat` i `fstat`; kontrola nadal obejmuje identyfikator pliku, rozmiar, mtime oraz pełny SHA256 obu odczytów. Po poprawce wykonano powyższe testy i pomiar DB67.

Następny etap to dołączenie niezależnych dowodów pól, stanu i ABI do wygenerowanych kandydatów; sama tabela nie zmienia profilu ani bramki EXE w DLL. Nie zmierzono oszczędności czasu. Nie uruchamiano gry, nie zmieniano native, instalacji, STATUS ani indeksu API w ramach tego podzadania.