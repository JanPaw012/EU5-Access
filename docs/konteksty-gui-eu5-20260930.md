# Statyczna droga do korzenia GUI EU5 — 30 września 2026

## Zakres i identyfikacja wersji

Analiza dotyczy `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`, sprawdzonego ponownie 30 września 2026: długość 142 660 216 bajtów, FileVersion `1.0`, SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. RVA poniżej są względne wobec bazy tego modułu. Historyczny Steam buildid `24187685` pochodzi z wcześniejszych raportów; nie służy samodzielnie do identyfikacji badanych bajtów.

Etap statyczny był wyłącznie odczytowy i nie wymagał uruchomienia EU5. Późniejszą, również odczytową próbę w działającej grze opisano osobno poniżej. Nie zmieniono DLL ani plików gry i nie kopiowano ich do repozytorium. Nazwy funkcji opisują ich **wywnioskowaną rolę** z instrukcji, nie symbole debugowe gry.

## Konteksty GUI i korzeń

| Element w `eu5.exe` | Ustalenie z instrukcji x64 | Znaczenie i granica |
| --- | --- | --- |
| Funkcja `0x3130220` | Przy `0x3130D44` zapisuje wynik utworzenia obiektu pod `[context+0xD8]`. Przy `0x3130D7A–0x3130D95` przekazuje pole nazwy obiektu (`root+0x198`) i tekst `_root_` z RVA `0x6568ACC` do funkcji zapisującej napis `0x371EA90`. | Silna statyczna przesłanka, że `[context+0xD8]` jest korzeniem GUI. Nie znamy jeszcze czasu życia ani liczby takich kontekstów w konkretnym PID. |
| Fabryka `0x31D0CD0` | Sprawdza górną granicę indeksu `16` (`0x31D0CEF`), alokuje obiekt o rozmiarze `0x6D8`, wywołuje `0x3130220` (`0x31D0DCD`), następnie zapisuje wskaźnik w `[table+16*i]` i bajt `1` pod `[table+16*i+8]` (`0x31D0DF3–0x31D0DF6`). Podstawa tablicy: RVA `0x75DE0A8`. | Możliwe odczytowe wyliczenie najwyżej 16 slotów bez skanu całej pamięci. Slot może być pusty, chwilowo wymieniany albo należeć do innego kontekstu. |
| Dostęp `0x31A08C0` | Pobiera indeks związany z wątkiem przez `gs:[0x58]` i dane TLS, w razie potrzeby woła fabrykę, a potem czyta `[table+16*i]` (`0x31A0982–0x31A099A`). | Nie należy wywoływać tego gettera z wątku własnej DLL: jego indeks TLS i efekty uboczne nie zostały ustalone. Odczyt tablicy jest prostszą hipotezą diagnostyczną. |

Historyczny raport drzewa `build/reports/20260927-142039-520-scene-tree.json` zawiera rzeczywisty obiekt o nazwie `_root_`, typie `CPdxGuiWidget`, rodzicu `0` i vtable `module+0x6566B50`. To niezależne wsparcie dla walidacji **samego obiektu korzenia**, ale pochodzi z innej sesji niż bieżąca analiza statyczna. W każdym nowym PID trzeba odczytać wskaźnik dwukrotnie, sprawdzić vtable, nazwę, rodzica, dzieci i ich wzajemne połączenia oraz jednoznaczny podłączony `mainmenu_panel`.

ASCII `mainmenu_panel` w RVA `0x6329ED8` ma odwołanie z instrukcji `0xEFA295`, wewnątrz funkcji rozpoczynającej się około `0xEFA1D0`. Ta funkcja wpisuje tekst do pola `[object+0x40]`. Jest to dowód użycia nazwy przy tworzeniu opisu/panelu, **nie** wskaźnik do bieżącej instancji menu. Droga przez tablicę kontekstów do `_root_` wymaga potwierdzenia w procesie oraz przejścia po rzeczywistych tablicach dzieci `_root_ → _layer_ → mainmenu_panel`.

## Powiązany sygnał ładowania

Rejestracja nazw `IsGamePreloading` (RVA napisu `0x632AB70`, odwołanie `0x132578`) i `IsGamePreloadingComplete` (napis `0x632AB88`, odwołanie `0x1324B8`) prowadzi odpowiednio przez wrappery `0xF0B360` i `0xF0B340` do predykatów `0xEFFCA0` i `0xEFFC10`.

Oba predykaty odczytują globalny wskaźnik z RVA `0x8382498`, następnie deskryptor bieżącego widoku przez `[model+0xA8]`. Porównują nazwę z `MainMenu` (napis RVA `0x62A0250`; dla krótkiej postaci także bezpośrednia stała w instrukcjach). Dopiero dla `MainMenu` czytają `[model+0xB0]`, po czym bajt `+0x161`: `1` oznacza prawdę dla `IsGamePreloading`, a `2` dla `IsGamePreloadingComplete`. Konstruktor `FrontEndPreloadingWidget` około `0xEFA8A0` także odwołuje się do tego globalnego slotu przy `0xEFA8DD`.

To identyfikuje **logiczny stan używany przez bindingi EU5**, lecz nie dowodzi wprost pikselowej widoczności paska ani gotowości dostępnej listy. Własny kod powinien traktować zerowy/nieczytelny wskaźnik, obcy widok, inną wartość stanu lub zmianę podczas odczytu jako `UNKNOWN`. Przed użyciem zamiast obecnego klasyfikatora pięciu obiektów potrzebna jest korelacja stanów `1`, `2` i pozostałych z niezależnym obrazem oraz istniejącym odczytem GUI w tym samym uruchomieniu.

## Odczyt w działającej grze — PID 46780

Po statycznej analizie wykonano dwie krótkie, **tylko odczytowe** sondy w jednej sesji EU5 PID `46780`; pierwsza sprawdziła nagłówki korzeni, a druga dodała przejście po dzieciach od `2026-09-30 00:01:41.112` do `00:01:42.633 UTC`. Raporty drugiej: [sloty kontekstów](../build/reports/eu5-gui-contexts-46780-134351995166171608-225476062.tsv), [ścieżki dzieci korzeni](../build/reports/eu5-gui-paths-46780-134351995166171608-225476062.tsv) i [stan bindingów ładowania](../build/reports/eu5-static-root-46780-134351995166171608-225476062.tsv). Wszystkie zapisują ten sam PID, czas utworzenia procesu, SHA-256 EXE oraz bazę modułu `0x7FF77A460000`. Są cztery próbki oddalone o około 500 ms. Użytkownik niezależnie potwierdził, że w tej chwili na ekranie było zwykłe menu.

Z 16 slotów dwa były obsadzone i stabilne, bez duplikatu wskaźnika. Slot `0`: kontekst `0x295B4460000`, korzeń `0x295B4390900`; slot `1`: kontekst `0x29620DB1500`, korzeń `0x29621FFE400`. W obu wpis miał flagę `01`, korzeń miał nazwę `_root_`, vtable `module+0x6566B50`, rodzica `0` i 23 dzieci. Pozostałe 14 slotów było zerowych. **Flaga `01` oznacza tu obsadzony wpis tablicy, nie bieżącą aktywność lub widoczność danego kontekstu.**

Tylko w slocie `0` odczytano pełną wzajemną relację rodzic–dziecko `_root_ → _layer_ → mainmenu_panel`; panel miał adres `0x29609FD2800`. Korzeń slotu `1` również miał `_layer_`, lecz bez potomków w zapisanym przejściu. Oba korzenie miały własne `_tools_dialog_`. Podsumowanie sondy podaje `roots=2; panels=1; tools=2`, dlatego wybór pierwszego niepustego slotu bez sprawdzenia drzewa byłby błędem. Adresy sterty są ważne tylko w tym PID.

W tych samych czterech próbkach global `module+0x8382498` wskazywał stabilny model o nazwie `MainMenu`. Bajt stanu `+0x161` miał wartość `02`; odczytana według kodu gry wartość `IsGamePreloading` była `FALSE`, a `IsGamePreloadingComplete` — `TRUE`. Wraz z potwierdzeniem użytkownika wspiera to interpretację fazy gotowego menu. Nie sprawdzono jeszcze tym pomiarem wartości w czasie testera ani widocznego paska ładowania, więc nie zastępuje on dotychczasowej ostrożnej klasyfikacji paska.

Próba potwierdza, że statycznie wskazana tablica rzeczywiście prowadziła do właściwego drzewa menu **w jednym gotowym stanie** i może być kandydatem na wąską ścieżkę odkrycia. Nie mierzy przyspieszenia pojawienia się NVDA, nie dowodzi widoczności ani aktywności poszczególnych przycisków, nie rozstrzyga zasłonięcia okien i nie uzasadnia Entera.

Po pomiarze poprawiono wyłącznie diagnostyczne podsumowanie: panel jest liczony dopiero po ponownej walidacji korzenia, jego nazwy, vtable i tablicy dzieci. Kompilacja `-Werror` oraz jeden test syntetyczny tej poprawki przeszły; poprawionej binarki nie uruchamiano ponownie w EU5. Zachowane raporty pochodzą z wersji wcześniejszej, ale jej cztery wiersze dla obu korzeni są stabilne i mają wzajemne relacje rodziców. Obecna binarka sondy ma SHA-256 `DA95AD7FE5E99049AB80999B61BE53CEF5923D3BFDEB8A8C76A74EC636D5A8DB`.

## Metoda, niepewność i następny pomiar

Najpierw użyto przenośnej Ghidry 12.1.4 z JDK 21. Projekt analizy i logi umieszczono w `%TEMP%\eu5-ghidra-static`, poza repozytorium. Import PE się powiódł, lecz pełna autoanaliza zatrzymała się na limicie 300 s podczas `Disassemble Entry Points`. Skrypt Python nie działa w zwykłym headless bez PyGhidra; skrypt Java nie skompilował się w OSGi także po jednorazowym uruchomieniu poza sandboxem. **Nie otrzymano dekompilacji Ghidry** i nie należy jej przypisywać tym ustaleniom. Zamiast dalszego kosztownego pełnego przebiegu użyto lokalnego pakietu Capstone 5.0.6 dołączonego do Ghidry, rozpakowanego tylko w `%TEMP%`, oraz kontrolowanego mapowania sekcji PE. Niezależnie zdekodowano wskazane wyżej zakresy instrukcji i ich adresy RIP-relative. Przy `.text` RVA oraz przesunięciu plikowym trzeba uwzględnić różnicę sekcji `0x400`; wcześniejszy roboczy xref `0x12DE6B → mainmenu_panel` był błędny i został odrzucony. Poprawny xref to `0xEFA295`.

Następny eksperyment: przy kolejnym potrzebnym uruchomieniu skorelować tę samą ograniczoną ścieżkę ze stanem testera, widocznym paskiem ładowania i przejściem do menu oraz zmierzyć czas od pojawienia się menu do wyniku NVDA. Dopiero wtedy ocenić opcjonalną szybką ścieżkę z pełnym skanem jako zabezpieczeniem. Każdy start gry przez asystenta wymaga osobnej zgody terminalowej. Takie dane nadal nie uprawniają do aktywacji Enterem.
