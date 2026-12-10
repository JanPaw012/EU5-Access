# Wczytywanie gry — pusta lista i rzeczywisty Wstecz

Stan dokumentu: 3 października 2026, po ukończeniu kodu, sprawdzeniach technicznych i instalacji. **Użytkownik potwierdził odczyt pustej listy oraz powrót przez End→Enter Wstecz** w nowej DLL. Zainstalowany Core ma SHA256 **20D5A924B04D4B5155F302610D83B221DB637CA89BF051DF7F85756B237051A3**. Poprzedni Core **0DA9AB8EBF208EF094B1A878FA5EDB7E6492E9353BD57FDD63A36A91A3BDAE73** zachowano do wycofania. Potwierdzenie dotyczy tej sesji i pustej listy; nie jest pełną weryfikacją wszystkich wariantów okna.

Użytkownik nie ma zapisanych gier. Pierwszy etap obejmuje zatem wiarygodne rozpoznanie pustego okna, informację o stanie listy oraz aktywację jego rzeczywistego przycisku Wstecz. Nie tworzono przykładowego zapisu. Wczytywanie, usuwanie, odczyt prywatnych nazw i pełnych ścieżek zapisów pozostają poza tą implementacją. Działania Ustawień sterowania są nadal całkowicie wyłączone przez `SI_INPUT_ACTIONS_ENABLED=0`.

## Źródła i zgodność

Badano bieżącą instalację `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`, z EXE SHA256 **C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF**. Kontrola instalacji na początku etapu potwierdziła zgodny manifest czterech własnych plików i przypięty launcher. Nie kopiowano zasobów ani binariów gry do workspace.

Publiczne definicje `frontend_loadview.gui`, `frontend_mainview.gui` i `load_save_menu.gui`, wraz z polską lokalizacją, ustaliły nazwy kontrolek i deklarowane wiązania. Ich wynik jest w [kontrakcie GUI](../build/reports/load-game-gui-contract-20261003.md). Sama deklaracja GUI nie była traktowana jako dowód aktywności, bieżącej widoczności lub ABI.

Celowana **Ghidra 12.1.4** pracowała na zgodnym EXE w istniejącym projekcie TEMP, bez ponownego importu i pełnej autoanalizy. Własne odczyty rejestracji, granic `.pdata` oraz instrukcje Capstone służyły niezależnemu sprawdzeniu ważnych wniosków. Wyniki i pochodzenie są w [kontrakcie natywnym](../build/reports/load-game-native-contract-20261003.md) oraz [kontrakcie odczytu zapisów](../build/reports/load-game-item-read-contract-20261003.md). Raporty celowanych dekompilacji mają `complete=true`; podczas zamykania archiwum jednej kompilacji narzędzia Java wystąpił AccessDenied, po którym istniejąca klasa wygenerowała raport. Nie przedstawiać tego jako czystego przebiegu kompilatora Java. Własne nazwy funkcji w raportach są etykietami badawczymi, a nie odzyskanymi symbolami gry.

Po nowej jednorazowej zgodzie terminalowej uruchomiono próbę **PID 30004**, creation **134354713438226475**, start **03:22:23.822 UTC**. W tej próbie działał jeszcze Core 0DA. Ograniczone sondy odczytywały graf GUI i metadane modeli, bez wywołań gry, pełnego skanu pamięci, payloadów konta, nazw zapisów lub zawartości plików save. Źródła pomiarów:

- [pierwszy odczyt pustego okna](../build/reports/load-game-open-empty-30004-20261003.txt);
- [właściwy frontend po otwarciu](../build/reports/load-game-outer-open-30004-20261003.txt);
- [ten sam frontend po Wstecz](../build/reports/load-game-outer-closed-30004-20261003.txt);
- [odczyt produkcyjnym loaderem](../build/reports/load-game-production-empty-30004-20261003.txt).

## Właściwe okno i próba odwrotna

Pierwsza sonda znalazła bezpośrednio pod `windows_layer` obiekt o nazwie `mainmenu_load_window`, z flagami `0x4000`, alpha=1 i bez dzieci. Miał typowane rekordy listy, ale nie był właściwym aktywnym frontendem. Był to istniejący placeholder; jego nazwa, model i alpha nie dowodziły otwartego ekranu. Nowa implementacja nie opiera rozpoznania na tym obiekcie.

Właściwy punkt wejścia to zewnętrzny **`mainmenu_load`**, fizycznie podłączony do `_layer_` znanego korzenia. Jego bezpośredni rekord wskazuje `FrontEndLoadView`; model `+0x28` wskazuje to samo zewnętrzne GUI, `+0x68` rzeczywisty `load_window_container`, a `+0x70` model listy. Dopiero `list+0x28` wskazuje właściwy wewnętrzny **`mainmenu_load_window`**, dołączony do tego kontenera. Otwarte i zamknięte drzewo miało 89 elementów i ten sam kontekst. Przycisk `back_button` był potomkiem właściwego frontendu, a nie placeholdera.

Zgodność tożsamości obejmuje vtable `FrontEndLoadView` RVA `0x6328FF8`, interfejs na modelu `+0x10` RVA `0x6329CD0`, właściciela `+0x28`, rzeczywisty model listy `0x642C8D0` z interfejsem `0x642C898` oraz zgodność rekordów obu okien. Identyfikatory typów są odczytywane ze świeżych globalnych pól rejestracji, nie wpisane jako stałe. W tej sesji frontend miał typ 406, dwa konteksty listy 1171/1170, PlaythroughItem 8 i SaveGameItem 7.

Próba odwrotna po powrocie użytkownika przez Wstecz potwierdziła następujące zmiany pełnych 20-bitowych flag:

| Element | Otwarte | Po Wstecz |
| --- | --- | --- |
| zewnętrzny `mainmenu_load` | `0x6020` | `0x6038` |
| właściwy wewnętrzny `mainmenu_load_window` | `0x6020` | `0x6038` |
| `load_window_container` | `0x24020` | `0x24028` |
| rzeczywisty `back_button` | `0x4000` | `0x4008` |

Alpha obu głównych okien pozostała równa 1 w obu stanach. To ważny wynik: stan ukryty jest rozpoznawany przez zmierzone flagi i pełną tożsamość grafu, nie przez pojedynczy odczyt alpha. Okno i modele pozostały podłączone po zamknięciu. Nie zakładać ich zniszczenia ani wymagać nieobecności wszystkich obiektów w pamięci. Ta próba odwrotna dotyczy zwykłego powrotu w sesji ze starym Core; nie jest potwierdzeniem wywołania Wstecz przez nową dostępność.

## Stan listy i zakres odczytu

Ghidra i instrukcje ustaliły wektor grup na `SaveList+0x168`: pointer, capacity na `+0x170`, count na `+0x174`, elementy jako wskaźniki stride8. `PlaythroughItem+0x70` zawiera natomiast tablicę osadzonych zapisów stride`0x80`, z count na `+0x7C`; nie jest to kolejny wektor wskaźników. Odczyt metadanych sprawdza limity, zakresy, membership, identyfikatory, brak duplikatów oraz zgodność powtórnych próbek. Trwająca przebudowa grafu powoduje odmowę odczytu, a nie fałszywy komunikat o pustej liście.

Stan gotowości wynika z rzeczywistej pending-byte `+0x18B` i kontraktu `IsWindowEnabled`: blokujący signedDWORD `+0x1A0<1`, pending0, disabled-byte `+0x189=0` oraz brak workera albo jego phase2/3. Podczas odczytu zapisów lub nieaktywności modelu prezentacja mówi „Wczytywanie zapisów. Lista nie jest jeszcze gotowa”. Dopiero stabilny gotowy model z liczbą grup0 daje „Brak zapisów do wczytania”. Błąd grafu, modelu lub bindingu wstrzymuje nawigację z osobnym komunikatem.

Obecny dokument dostępności ma **dwie pozycje**: informację i rzeczywisty Wstecz. Jeżeli przyszła sesja ma niepuste grupy, ten etap podaje wyłącznie liczby rozgrywek/zapisów oraz jawny komunikat, że odczyt wpisów nie jest jeszcze obsługiwany. Nie czyta ich prywatnych nazw, dat, ścieżek ani ostrzeżeń. Kontrakt statyczny dla takich danych jest materiałem do dalszej pracy, a nie działającą pełną listą.

Produkcyjna sonda z kodem loadera potwierdziła `layout=1`, `model=1`, `active=1`, `hidden=0`, **groups=0/pending=0**, dokument loaded=1/count=2, binding=1/depth=6/resolved=6, surface=1 i other_contexts=1, końcowe stable=1. Zarówno native_calls, jak i private_payloads_read były równe 0. Jest to niezależny dowód odczytu rzeczywistego pustego okna; sonda nie aktywowała Wstecz ani nie wykonywała mowy NVDA.

## Wiązanie i aktywacja Wstecz

Publiczne GUI wiąże `back_button` z `FrontEndLoadView.OnBack`. Rejestracja RVA `0x12D550` wskazuje preparedwrapper **`0xF09020`**, prowadzący do natywnego **`0xEF9AC0`**. Native leaf ma ABI `void(FrontEndLoadView*)`; preparedwrapper ma odrębny kontrakt trzech parametrów. Implementacja nie wywołuje preparedwrappera jako metody this-only.

Pomiar rzeczywistego przycisku wykazał `A00` manager z jednym trybem `single`, descriptor0, pojedynczy rekord `A08` tag0/enabled3, zerowe kody i konteksty. Jedyny callback to vtable `0x630B4B0`, funkcja `0xE75C20`, owner równy przyciskowi. Wyrażenie ma wrapperF09020, kind3, jedną zależność typu frontend, index0, brak argumentów, literałów i wyrażeń zagnieżdżonych. Pozostałe listy akcji przycisku są puste. Sam generyczny callback bez tej kontroli nie byłby dowodem OnBack.

Binding niezależnie sprawdza świeżą rejestrację typu, tożsamość i właściciela frontend oraz fizyczny łańcuch od przycisku do zewnętrznego widoku. Obsługuje wyłącznie nierozwiązany tag0/null/nonfinal i bezpośrednio dostarczony tag1 modelu; najbliższy dostarczony rekord jest wiążący. Nie pomija obcego lub finalnego null, nie wywołuje getterów tag2/3. Kontroluje rodziców i ich dzieci, kontekst, przekierowania, brak cykli, stan przodków, dodatkowe akcje i stabilność dwóch próbek. Cała struktura bindingu musi być identyczna w obu próbkach.

Enter na Wstecz lub Escape z dowolnej pozycji przesyła pojedyncze żądanie przez istniejący transport na **wątek HWND gry**. Przed pełnym natywnym zdarzeniem przycisku aktor ponownie wiąże ten sam view/model/list/inner/button, sprawdza fokus, świeżość żądania, konteksty, warstwy i silnikowe zasłonięcie. Nie używa współrzędnych, natywnego Tab/Enter ani callbacku z workera lub LLhook. Żądanie Wstecz ma własny ID91.

Wynik dispatch nie jest sukcesem powrotu. Kontroler wstrzymuje własną nawigację na czas żądania i następnie przez najwyżej 3 s czeka na **ten sam frontend/listę w niezależnie zmierzonym stanie ukrytym oraz świeże rozpoznane menu**. Najpierw odnajduje obecny graf, zanim dotknie zachowanych adresów. Dopiero oba dowody dają komunikat „Okno wczytywania zamknięte przyciskiem Wstecz. Powrót do menu”. Timeout, zmiana modelu, brak fokusu, zasłonięcie lub błąd wywołania powodują zrozumiałą odmowę; nie ma automatycznego ponowienia. Techniczny wynik oraz osobne potwierdzenie użytkownika są opisane poniżej.

## Obsługa klawiatury

Użytkownik sprawdził Górę/Dół, odczyt informacji oraz End→Enter Wstecz. Escape korzysta z tej samej implementacji, lecz nie miał osobnej próby użytkownika w tym etapie. Automatycznej pierwszej zapowiedzi nie oceniano oddzielnie.

| Klawisz | Działanie |
| --- | --- |
| Góra/Dół | przejście między informacją a Wstecz |
| Home | informacja o liście |
| End | rzeczywisty Wstecz |
| Enter na informacji | objaśnienie pozycji odczytowej, bez akcji gry |
| Enter na Wstecz | jedno żądanie rzeczywistego OnBack |
| Escape | to samo żądanie Wstecz |
| Ctrl+Shift+F12 | dotychczasowa pauza dostępności |

Ten etap używa istniejącego trybu nawigacji; nie dodaje remapu, odbioru klawiszy, persistent shield ani obszarów Tab. Zwykłe modyfikatory, skróty NVDA/systemowe i klawisze poza aktywną nawigacją zachowują dotychczasową drogę przekazywania. Nie należy przenosić proponowanego drzewa, osobnego Wczytaj lub jego drugiego Entera z raportu planistycznego do opisu obecnej funkcji.

## Sprawdzenia i ograniczenia

Core zbudowano z `-Werror`. Końcowe istniejące raporty techniczne:

| Zakres | Wynik | Co potwierdza |
| --- | --- | --- |
| [binding Wstecz](../build/reports/load_game_binding_selftest.20261003.txt) | **109 PASS** | poprawny typed chain; odmowy dla obcego typu/owner/wrapper, dodatkowych akcji, getterów, null, cykli, ukrytych przodków i zmiany pomiędzy próbkami |
| [content](../build/reports/load_game_content_selftest.20261003.txt) | **57 PASS** | rozpoznanie modeli i pustego/busy/niewspieranego stanu, format informacji, odmowy niezgodnych struktur |
| [kontroler](../build/reports/load_game_controller_selftest.20261003.txt) | **20 PASS** | zachowanie właściciela pending, brak przedwczesnego otwierania nawigacji, wymaganie obu dowodów ACK i timeout bez retry |

Fixtures działają na własnych syntetycznych danych; nie uruchamiają EU5, hooków, HWND, mowy ani natywnych callbacków. Odczyt produkcyjny potwierdza model pustej listy, lecz także nie wywołuje gry. Żaden z tych wyników nie potwierdza odsłuchu NVDA lub powodzenia Wstecz w nowym Core.

Statyka wykazała dodatkowo, że `SaveGameItem.Select` i `PlaythroughItem.LoadLatest` są ścieżkami **wczytywania**, a nie biernym wyborem. Rzeczywista karta wykonuje również `FrontEndLoadView.SetInitSettings` przed Select/LoadLatest. Dlatego nie można bezpiecznie dopisać aktywacji przez samą końcową metodę. Load i Delete są celowo nieaktywne. Niepuste wiersze, ich compiled binding, deskryptory, daty/zgodność, multiplayer, modalne potwierdzenia i końcowy stan załadowanej gry pozostają niezmierzone runtime. Nie dodano wyszukiwarki ani filtrów chmury na podstawie samych kluczy lokalizacji.

## Instalacja i potwierdzona próba NVDA

Agent prowadzący potwierdził zakończenie instalacji 3 października: updater ponownie sprawdził zamkniętą grę, zgodny EXE i komplet manifestu czterech plików, po czym wymienił wyłącznie własny Core na 20D5. Poprzedni 0DA i manifest są w `build/inprocess-backups/20261003-060237-116/`. Przypięty launcher i CheckOnly przeszły kontrolę. Proxy oraz pozostałe własne pliki bez zmian; bez OCR, paneli aktualności lub stałego procesu pomocniczego.

Po nowej jednorazowej zgodzie terminalowej, bez reguły prefiksowej, rozpoczęto próbę **PID 9128**, creation **134354737938992492**, start **04:03:13.899 UTC**. Użytkownik został poproszony o otwarcie Wczytaj grę, odczyt pustej informacji i End→Enter Wstecz oraz sprawdzenie powrotu działającego menu. Są to fakty przekazane przez agenta prowadzącego; podczas przygotowania tego dokumentu nie wykonywano dodatkowego startu, sondy, builda ani testów.

Istniejący [własny log aktywacji PID9128](../build/reports/load-game-trial-activation-9128-20261003.txt) potwierdza wejście z menu ID2 o 04:04:12.266 UTC oraz **jedno Wstecz ID91/token4** o **04:04:19.165 UTC**. Wywołanie wykonało się na wątku 1352, zgodnym z expected_thread=1352; age żądania 31 ms, wynik7 oznacza dispatch. Następnie o **04:04:19.451 UTC**, **286 ms później**, zapisano `load_game_back_menu_recognized`. To dowód przejścia przez oba wymagane warunki powrotu. Kontroler zapisuje ten wpis po próbie `ca_say` niezależnie od jej wyniku, więc sam log nie dowodzi powodzenia kanału mowy ani fizycznego odsłuchu. [Log odkrywania menu](../build/reports/load-game-trial-menu-discovery-9128-20261003.txt) potwierdza rozpoznanie okna po wejściu; nie ma `scan_begin`, a scanned_bytes pozostaje równe 0.

Niezależnie od logu użytkownik odpowiedział: **„Odczyt i powrót działają.”** Agent prowadzący odniósł tę odpowiedź do próby Góra/Dół oraz End→Enter Wstecz w PID9128. Jest to potwierdzenie działania z NVDA dla pustego okna i powrotu, a nie wyłącznie wynik fixtures lub kanału mowy. Nie rozszerzać go na niepustą listę, Load/Delete, Escape, inne języki ani wszystkie stany busy/modalne. Nie powtarzać tej udanej próby tylko dla ponownego potwierdzenia.

**Jeden następny krok:** gdy użytkownik będzie miał rzeczywiste zapisy, ograniczonym odczytem zmierzyć pierwszy wiersz, jego model/deskryptor i pełny binding, bez uruchamiania Load lub Delete. Nie tworzyć zapisu automatycznie dla pomiaru. Każdy kolejny start EU5 przez asystenta wymaga nowej jednorazowej zgody terminalowej bez trwałej reguły. Działania Input pozostają wyłączone.
