# Podsumowanie: nazwy i liczniki kategorii, 4 października 2026

Użytkownik zlecił odczyt brakujących kategorii Podsumowania. Nowy czytnik wiąże każdą kategorię z rzeczywistym źródłem wybranego kraju i widocznym licznikiem. Nazwę pobiera ze zwykłego getteru lokalizowanej nazwy po rozpoznaniu konceptu. Nie otwiera tooltipu, nie pobiera jego treści i nie dodaje aktywacji kategorii Podsumowania.

Czytnik, aktor i integracja czterech obszarów przeszły celowane testy techniczne. Core7E3E zainstalowano i rozpoczęto próbę; użytkownik zgłosił odmowę publikacji liczników. Poniższy kontrakt opisuje pierwszą implementację, a [diagnoza odmów i poprawka cache](odmowy-licznikow-i-kategorii-20261004.md) opisuje dalszy pomiar. Aktualny hash, instalacja, testy i wynik NVDA są w najwyższym STATUS. Pomiary metadanych i fixture nie zastępują odsłuchu rzeczywistych nazw.

## Instalacja i pochodzenie dowodów

Świeży odczyt metadanych i SHA256 potwierdził EXE:

`C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V\binaries\eu5.exe`

Rozmiar: 142660216 bajtów. SHA256: `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Poniższe RVA i układy dotyczą wyłącznie tego pliku.

Definicje GUI pochodzą z bieżącego `game/in_game/gui/multiplayer_lobby.gui`. Wiersz kategorii `unique_content_type_category_item` ma ikonę oraz jawny licznik `[GetDataModelSize(UniqueContentTypeCategory.GetItems)|L]`. Powiązanie nazwy konceptu występuje w zasobach tej samej kategorii, lecz nie jest zwykłym widocznym podpisem wiersza. To wyjaśnia wcześniejsze pominięcie nieopisanych liczników. Odczyt zwykłego getteru nazwy jest osobnym, jawnym zakresem polecenia użytkownika, a nie odczytem ukrytego body tooltipu.

Własne raporty `overview-unique-*-20261004.txt`, `overview-concept-*-20261004.txt` oraz `overview-unique-item-rtti-20261004.txt` zawierają ograniczoną analizę PE, Capstone, `.pdata` i RTTI. Te wyniki nie są wynikami Ghidry ani pomiarem żywego procesu.

Ghidra 12.1.4 w istniejącym projekcie TEMP zdekompilowała sześć celowanych funkcji; raport `build/reports/overview-unique-native-ghidra-20261004.txt` ma zgodny hash i `complete=true` dla wszystkich celów. Batch obejmował `1573D10`, `1597C40`, `4903EF0`, `A6C160`, `15B7820` i `3140190`. Ostrzeżenie dekompilatora o tablicy skoków `1597C40` sprawdzono pełnymi instrukcjami; zakres wariantów wynosi 0–21. Przy kompilacji skryptu wystąpił AccessDenied dla jednego JAR, po czym uruchomienie istniejącej klasy zakończyło dekompilację sześciu funkcji. Nie przedstawiamy tego jako bezbłędnej ponownej kompilacji skryptu. Właściwy span `3140190` z `.pdata` wynosi `7D`; dłuższy parametr celu nie jest dowodem większego ciała funkcji.

Root wykonał ograniczone pomiary PID38524, creation `134355497256777248`, bez wywołań funkcji gry, pełnego skanu pamięci i odczytu prywatnych payloadów. Raporty:

- `country-categories-overview-metadata-38524-20261004.txt`: 360 węzłów aktualnego Podsumowania, wybrana strona 0 i źródło krajów 1714.
- `country-categories-overview-typed-38524-20261004.txt`: 16 rzeczywistych rekordów kategorii tag3, z deskryptorem i ekstraktorem.
- `country-categories-overview-source560-38524-20261004.txt`: źródło GameLobby+560, count16/capacity19, dokładna zgodność kolejności 16 modeli z GUI, `stable=1`.
- `country-categories-items-locale-38524-20261004.txt`: rzeczywiste Itemy mają VT639CB00; pomiar odróżnia ich typ od typu kategorii i deskryptora kontenera.

Historycznych raportów z podobnym namespace nie używamy jako dowodu aktualnego źródła. Getter `E32C60` prowadzi do pola `+90` innego kontekstu; w pierwszym porównaniu +90 dawało dwa zewnętrzne modele VT637F658, a nie 16 kategorii Podsumowania. Poprawna rejestracja actual GameLobby to `118C50→E5E6A0`, prepared `E30490`, leaf `DCAB80`, pole **+560**. Także błędne wczesne wskazanie vbtable632B640 zostało skorygowane przez pełne RIP i dane PE do **631B640**. Odcinek próbujący zinterpretować adres deskryptora6246EC8 jako instrukcje w starszym raporcie nie stanowi dowodu kodu.

## Typy, źródło i powiązanie z GUI

| Element | Potwierdzony kontrakt |
| --- | --- |
| Actual GameLobby | Global rejestracji typu8416A04, supplied rekord GameLobby z bieżącego `MapDocument.vars`, primary VT6319598. Nie LobbyView+500. |
| Źródło kategorii Podsumowania | `GameLobby+560`: pointer, capacity+568, count+56C; stride8. PreparedE30490→DCAB80 zwraca adres tego nagłówka. |
| UniqueContentTypeCategory | Global typu83B4DF8; w PID38524 typ825. RTTI `CUniqueContentTypeCategory`, primary VT639ECB8. |
| Rekord kategorii | Na aktualnym UberWidget wiersza: tag3, supplied1, typ825, descriptor75EFA00, getter15824B0. |
| Reprezentacja CPdxPtr | Deskryptor z bitem0 wyzerowanym musi być75EFA00; inline pointer pod record+8 albo pointer do reprezentacji, jeśli bit0 ustawiono. Pełne instrukcje15824B0 potwierdzają ten odczyt. |
| Itemy kategorii | Nagłówek vector+10, capacity+18, count+1C, stride8. Rzeczywisty ItemVT639CB00; nie VT deskryptora kontenera. |
| Kontener GetItems | Prepared15803A0, descriptor6246EC8, VT62BF6B8. Odrębny od modelu Item. |

Widoczne wiersze występują na stronie Podsumowanie w ścieżce `1/0/4/1/(i+1)`, a ich liczniki w `1/0/4/1/(i+1)/0/1`. Element0 tego kontenera jest odrębnym, wcześniej opisanym licznikiem wydarzeń. Nowy czytnik nie nadaje mu nazwy kategorii na podstawie pozycji. Dla dynamicznej części wymaga źródła i dokładnie source.count+1 dzieci całego kontenera. Nie obcina nadmiarowych wpisów.

Pomiary wykazały counts 11,13,11,1,3,73,2,8,1,1,11,5,2,1,1,4. Są to liczby Itemów w modelach, nie liczby państw czy wierszy wizualnych. Root dopisuje licznik do własnej listy dopiero po świeżym porównaniu jawnego TEXT z count modelu; brak zgodności nie otrzymuje wymyślonego podpisu.

## Getter konceptu i zwykłej nazwy

`UniqueContentTypeCategory.GetConcept` ma prepared1580120/15801E0 i leaf **1573D10:E0**. ABI leaf: RCX wskazuje kategorię, RAX zwraca model konceptu. Nie jest to getter z ukrytym buforem tekstu jako pierwszym argumentem.

Leaf korzysta z pierwszego Itema kategorii. Dlatego czytnik odmawia dla pustej kategorii zamiast dereferencji pustej tablicy. Pełna funkcja1597C40 interpretuje signedBYTE Item+18 jako wariant0–21; reader sprawdza ten zakres przed wywołaniem. Dla wariantu4 kod dodatkowo czyta payload+50, a następnie DWORD+58 tego modelu. Te zależności są stemplowane przed i po odczycie nazwy. Getter używa rzeczywistej bazy konceptów na wątku gry, hash i lookup; posiada również własną gałąź translacji klucza/fallback. Worker nie odtwarza tej bazy, nie zgaduje nazw z wariantów i nie wywołuje getteru.

Rejestracja `Concept.GetName` prowadzi przez prepared4949840 i memberadapterA6C160 do4903EF0. Ta ostatnia funkcja dodaje `game_concept_struct`, czyli wrapperTOOLTIP. Nowy odczyt nazwy korzysta z jej osobno sprawdzonego leaf **CB97B0:B2**, który lokalizuje klucz konceptu i zwraca samą nazwę, bez wrapperu i bez body tooltipu. Podstawą tego ABI są pełne instrukcjeCB97B0 oraz dekompilacja wywołującej go funkcji4903EF0.

Model musi mieć exact primaryVT6719DC0, validator+0=6B3090, vbtable pointer+8=631B640 z DWORDs `-8,208`, secondary+ D8=6722358. AdapterA6C160 oblicza `canonical+8+vbtable[0]`; przy tej zweryfikowanej vbtable wynik jest równy canonical model. Nie przekazujemy do zwykłego getteru secondaryD8 ani nie zakładamy stałego offsetu na podstawie samej nazwy RTTI.

ABI CB97B0: RCX to zweryfikowany model członka, RDX to własny, początkowo wyzerowany PdxString16; RAX musi wrócić równy buforowi RDX. PdxString byte15 odróżnia inline od heap; heap length+8/capacity+12 muszą przejść wspólny reader. Własna alokacja jest zwalniana przez5B09350 także po odmowie i przy wyjątku. UTF-8, długość, parser rozpoznanych publicznych znaczników, tożsamość modelu i HWND/fokus/generation są sprawdzane przed publikacją. Pusta lub nieodczytana nazwa pozostaje odrębną nieodczytaną pozycją, bez fallbacku do klucza.

## API i granice implementacji

`native/map_overview_categories.inc` udostępnia:

- `mco_snapshot(doc,source,panel,catalogue)`: dwa zgodne pełne odczyty źródła, kategorii i ich powiązania z publicznymi wierszami.
- `mco_entry_current(...,index)`: bieżący owner, cały ordered source oraz konkretny model, Itemy, rekord i ścieżka GUI. Nie zależy od liczby własnych itemów dopisanych później do panelu ani od dawnego omitted_category_counts.
- `mco_name_hwnd(...,index,generation,out[256])`: pojedynczy odczyt konceptu i pojedynczy zwykły getter nazwy na HWND, z powtórnym proof i cleanup.

Limit to32 kategorii i1024 Itemów kategorii. Katalog jest pobierany na heap, a walidacja pojedynczego wpisu używa małego owner proof. Source count0 nie jest na tym etapie przedstawiany jako poprawna pusta lista Podsumowania, ponieważ GetConcept dereferencjonuje pierwszy Item i aktualna forma kategorii wymaga niepustego modelu.

Rootowy actor kopiuje panel/katalog do rezydentnego mailboxa przed wysłaniem żądania. Hook nie przechowuje wskaźnika do workerowego bufora panelu. Publikacja wymaga właściwego serial, fresh source/model, bieżącej wersji lokalizacji oraz zakończonego transportu. Jedna nieczytelna nazwa jest izolowana; błąd tożsamości, locale lub wyjątek nie otrzymuje statusu udanej partii. Pauza i zmiana fokusu zachowują własność oczekującego transportu, lecz nie rozpoczynają automatycznie nowego odczytu.

Fixture czytnika obejmuje inline/indirectCPdxPtr, nieznany tag/descriptor/getter/type, count0/nadmiar, source order/duplikaty, zmieniony drugi odczyt, Item/kind4, Concept/vbtable, pustą nazwę, UTF-8/markup, utratę fokusu/generation i cleanup po błędzie. Fixture aktora obejmuje resident kopie, serial, locale, przerwaną partię i izolację nieczytelnego wpisu. Fixture workspace obejmuje zakończenie przygotowania, ponowne wejście do tej samej strony z zachowanym cache, odmowę bez automatycznego retry, zmianę wybranego kraju i odwołanie przygotowania nazw przy przejściu do innego obszaru.

Końcowe wyniki techniczne: czytnik **162 PASS**, aktor nazw **79 PASS**, workspace **512 PASS**. Wspólny przebieg zmienionych i zależnych zakresów zakończył się wynikiem **7605 PASS**. Są to testy z substytutami granic gry, bez rzeczywistych wywołań getterów EU5 i bez NVDA. Pierwsza kompilacja fixture workspace wykazała brak pola `bookmark` w jego substytucie; uzupełniono kontrakt fixture, bez zmiany bramek czytnika lub aktora. Wynik techniczny nie dowodzi formatu ani odsłuchu nazw w rzeczywistej sesji.

Root zainstalował Core7E3E po świeżym zeroEU5/exactEXE/manifest4 i ponownym zero w updaterze. Rollback5FC7+manifest `build/inprocess-backups/20261004-050030-049/` zweryfikowany; launcher pin7E3E/CheckOnly PASS. Rzeczywisty odczyt nazw kategorii i ich przydatność z NVDA wymagają osobnej próby. Tooltip body pozostaje poza zakresem.

Nie zmieniono mechanizmu capture ani profili sterowania. `SI_INPUT_ACTIONS_ENABLED=0` pozostaje obowiązujące. Ten etap nie wybiera państwa, nie uruchamia kampanii i nie dodaje aktywacji do brakujących liczników Podsumowania.
