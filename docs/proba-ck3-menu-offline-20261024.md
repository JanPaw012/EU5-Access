# CK3 Access: pierwsza próba strukturalna menu EU5 — 24 października 2026

Aktualizacja tego samego badania: [rozwinięcie using/block](#druga-próba-rozwinięcie-deklaracji)
poniżej potwierdza 8/8 węzłów czterech przycisków wraz z dziećmi.
Późniejsze [badanie przekazania podpisu](#przekazanie-podpisu-przycisku-do-dziecka)
potwierdza statyczną drogę settera do tekstu dziecka; rozdziela ją od
ówczesnych luk lokalizacji i nazwy wybieranej przez fabrykę.
[Dalsze badanie lokalizacji](menu-lokalizacja-podpisu-20261024.md)
wyjaśnia drogę klucza przez kompilator i potwierdza4/4 podpisów offline.
Poniższy pierwszy wynik opisuje wcześniejszy etap samych obrysów.

## Wynik

**Dostosować metodę do narzędzi badawczych.** Istniejące dane wystarczają
do małej próby offline. Dla czterech sąsiednich przycisków dolnego menu
otrzymano jeden optymalny wariant, 4/4 zgodne podpisy oraz 3/3 zgodne
niepuste nazwy. Po usunięciu lub powtórzeniu jednego elementu są po cztery
równorzędne warianty. Resolver musi pokazywać niejednoznaczność; sam
deterministyczny wybór jednego wariantu jej nie rozstrzyga.

Nie jest to jeszcze ocena pełnego parsera CK3 ani rozwinięcia całego menu.
Cztery identyczne klasy przy równej liczebności dają naturalnie jeden
wariant pozycyjny. Zgodność z podpisami wspiera wynik tylko tej próbki;
nie dowodzi odporności na przestawienie identycznych przycisków.

## Pochodzenie i przydatność danych

- [Archiwalne drzewo](../build/reports/20260927-142039-520-scene-tree.json):
  prototyp 0.5.4, CreatedUtc 27 września 2026 14:20:04, PID28980,
  EXE C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
  Top-level i SceneTree Complete=true, Rejected=0, 2315 węzłów,
  jeden mainmenu_panel; skan 2712/2712 ponownie czytelnych kandydatów.
- Schemat zachowuje Address, Parent, Vtable, Type, Name, Text, ChildCount,
  Depth, ChildrenVerified. Brak jawnego indeksu dziecka, ale
  [SceneTree.Read](../src/SceneTree.cs) dodaje węzły kolejką FIFO i wkłada
  dzieci w kolejności dwukrotnie zgodnej tablicy. Grupowanie po rodzicu
  z zachowaniem kolejności JSON odtwarza kolejność rodzeństwa. We wszystkich
  2315 węzłach liczba zapisanych dzieci zgadza się z ChildCount.
  To przegląd zachowanego kodu producenta, bez osobnego przypięcia hasha
  historycznego binarium prototypu.
- Bieżąca kontrola dysku: Steam app3450310, installdir Europa Universalis V,
  build24187685; instalacja `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`,
  `binaries/eu5.exe`, FileVersion1.0, świeży SHA256 zgodny z powyższym.
  Nie odczytywano pamięci procesu ani nie uruchamiano gry.
- Lokalnie przeczytano `game/main_menu/gui/frontend_mainview.gui`,
  deklarację button_wax w `shared/main_menu_buttons.gui` oraz
  FrontEndBottomSectionButton w `shared/frontend_templates.gui`.
  Treści plików gry nie skopiowano do projektu. Hashe głównej deklaracji
  i definicji typu zapisuje [wynik JSON](../build/reports/ck3-menu-pairing-offline-20261024.json).
  Nie ma historycznego hasha GUI z 27 września; zgodny EXE nie dowodzi
  niezmienności wszystkich zasobów GUI.
- Punkt odniesienia CK3: zapisany commit ceb082e, [ocena](ocena-ck3-access-20261024.md)
  i [manifest](../build/reports/ck3-access-review-20261024/sources.json).
  Przeczytano guimap.py, część pairing.py obejmującą klasy, align_row,
  live_tree/pairs oraz LICENSE: MIT, copyright2026 aradix85.
  Bez importu lub wykonania modułów referencyjnych, pobierania repozytorium
  i instalowania zależności. Własny prototyp nie kopiuje implementacji CK3.
  SHA256 tych trzech zapisanych źródeł są zgodne z manifestem;
  lokalne odnośniki nowego raportu wskazują istniejące pliki.

## Zakres parsera i dopasowania

[Własne narzędzie](../tools/Study-EU5MenuPairing-20261024.py) używa wyłącznie
standardowej biblioteki Python. Tokenizuje komentarze, cytowane ciągi,
klamry i przypisania; zachowuje drzewo bloków i bezpośrednie atrybuty.
Odrzuca niezrównoważone klamry. Pomija bloki właściwości podczas wybierania
bezpośrednich deklaracji button_wax. Sprawdza jeden jawny alias
button_wax → button; obserwowana klasa to CPdxGuiUberButton.

Nie rozwija using, blockoverride, lokalnych typów ani dziedziczonych dzieci.
Nie jest pełnym parserem semantyki GUI EU5. Przegląd tych konstrukcji
w plikach pokazuje, dlaczego pełny eksperyment wymaga kolejnego etapu.
Nie wolno przedstawiać tego wyniku jako uruchomienia guimap.py na EU5.

Zakotwiczenie poddrzewa używa unikalnego settings_button i sprawdza jego
przynależność do mainmenu_panel; po stronie deklaracji wybiera rodzica
z czterema bezpośrednimi button_wax. **Wybór próbki używa nazwy.** Dopiero
wyrównanie czterech elementów korzysta wyłącznie z klasy i kolejności.
Nie jest to ślepe odnalezienie okna od korzenia.

Badany publiczny fragment to anonimowy VBox na głębokości6 i jego cztery
przyciski na głębokości7 oraz publiczne dzieci tekstowe. Żadnych wartości
konta, profilu, edytorów lub pozostałych gałęzi nie zapisano w wyniku.
Adresy archiwalne służą wyłącznie jako klucze JSON.

Wyrównanie ma koszty odpowiadające CK3: pair0, mismatch3, repeat0,3,
disk-only1, live-only2. Własna implementacja zachowuje wszystkie optymalne
przyporządkowania zamiast jednej ścieżki wybranej przez ORDER CK3.
Nie przenosi mapy klas CK3: sprawdza tylko jeden lokalny alias EU5.

## Kandydaci i niezależne porównanie

| Pozycja | Kandydat deklaracji | Archiwalny widget | Podpis archiwalny | Kontrakt EU5 |
| --- | --- | --- | --- | --- |
| 0 | anonimowy button_wax | anonimowy CPdxGuiUberButton | Osiągnięcia | ID6, OpenAchievements |
| 1 | settings_button | settings_button | Ustawienia | ID7, OnSettings |
| 2 | credits_button | credits_button | Twórcy | ID8, OnCredits |
| 3 | exit_button | exit_button | Wyjdź | ID9, OnQuit |

Nazwy 3/3 i teksty 4/4 porównano po wyrównaniu; teksty są zgodne również
z label_texts w [rdzeniu](../native/eu5access_inprocess.c).
Brak nazwy w pierwszym wierszu nie jest dodatnim dowodem tożsamości.
Tabela akcji pochodzi z [kontraktu menu](aktywacja-menu-ghidra-20261001.md)
i przeglądu lokalnej deklaracji, nie z odczytu callbacków archiwalnego
widgetu. [Aktywacja](../native/menu_activation.inc) wymaga świeżej tożsamości,
stanu, modeli i pełnego zdarzenia na HWND; próbka ich nie dostarcza.
menu_entries.inc opisuje prezentację, nie rozstrzyga wiązania.

W tym zakresie: jednoznaczne strukturalnie 4/4, błędne według niezależnych
podpisów 0/4, niejednoznaczne0/4, brakujące0/4. To **4 z10** centralnych
pozycji MENU_COUNT, a nie 10/10 ani pokrycie całego menu.

## Sprawdzenia, koszt i granice

Końcowy przebieg własnego narzędzia PASS: spójne liczniki całego archiwum,
pochodzenie pod mainmenu_panel, jeden alias typu, dopasowanie bazowe,
dokładne publiczne podpisy, parser cytowanego `#`/klamer i zagnieżdżonej
nazwy. Dwie syntetyczne modyfikacje listy klas:

| Próba | Liczby deklaracje/runtime | Koszt | Optymalne warianty | Wniosek |
| --- | --- | --- | --- | --- |
| Archiwalna baza | 4/4 | 0 | 1 | kandydaci zgodni w tej próbce |
| Brak elementu | 4/3 | 1 | 4 | bez wiedzy, którego przycisku brakuje |
| Powtórzenie | 4/5 | 0,3 | 4 | bez wiedzy, który przycisk się powtórzył |

Próby syntetyczne nie są pomiarami gry. Test parsera wymagał poprawki
wyboru dzieci: blok właściwości margin nie jest przyciskiem; pierwszy
przebieg odmówił zamiast opublikować dopasowanie. Końcowe ponowienia
wynikały z tej poprawki oraz dodania kontroli aliasu/pochodzenia/podpisów.
Nie uruchamiano kompilacji ani zestawów testów DLL.

Koszt przygotowania: jedno własne narzędzie, trzy lokalne pliki GUI
przeczytane celowo, jedno zachowane drzewo, przegląd producenta schematu,
rdzenia i kontraktu menu oraz zapisanych źródeł CK3. Bez nowego harvestu,
Ghidry lub zależności zewnętrznych. Nie mierzono wydajności parsera ani
czasu całego badania; czas uruchomienia terminala nie jest takim pomiarem.

Complete dotyczy zakresu technicznego archiwum; nie dowodzi widoczności,
modalności, enabled, aktualnej sesji ani możliwości akcji. Nie powstał nowy
kontrakt runtime K-GUI/K-ACTION, zmiana DLL, klawisz ani nowa funkcja NVDA.
Gra nie jest potrzebna do tego badania; jeśli nadal działa, można zamknąć
ją zwykłym sposobem. Nie sprawdzano, czy obecnie jest uruchomiona.

## Następny krok pierwszej próby — wykonany poniżej

Rozwinąć offline deklaracje używane przez te same cztery przyciski
(button_wax, using i blockoverride), porównać wszystkie ich dzieci
z zachowanym poddrzewem i raportować wszystkie równorzędne warianty.
To sprawdzi właściwą korzyść guimap przed rozszerzeniem na pozostałe6
przycisków lub budową ogólnego resolvera. Obecna próba uzasadnia dalszą
adaptację narzędzi, nie wdrożenie dopasowania do aktywacji.

## Druga próba: rozwinięcie deklaracji

**Wynik: dostosować i wykorzystywać guimap do analizy offline.**
Wykonano rozwinięcie tych samych czterech button_wax wraz z odziedziczonymi
dziećmi. Zapisane drzewo zawiera dokładnie cztery przyciski i po jednym
potomnym CPdxGuiUberTextbox, bez dalszych potomków: **8/8 zgodnych węzłów**,
0 brakujących, 0 dodatkowych, 0 błędnych klas, 0 niejednoznacznych przypisań
w tej próbce. Jest jeden wariant kolejności czterech przycisków oraz jeden
wariant dziecka pod każdym z nich. Nie doliczamy rodzica VBox ani tooltipów.

### Narzędzie i źródło parsera

[Drugi prototyp](../tools/Study-EU5MenuExpansion-20261024.py) i
[wynik z hashami](../build/reports/ck3-menu-expansion-offline-20261024.json)
zachowują pierwszy wynik bez nadpisania. Tym razem wykonano rzeczywiste
przejrzane funkcje guimap z zapisanej rewizji ceb082e, a nie tylko własny
parser obrysów. SHA256 źródła guimap:
`1E9BB14C49A24C791340F2CA399813A4749CF6CE832E46D1F4F6A3D3C25E681E`.
Źródło i [pełna licencja MIT](../build/reports/ck3-access-review-20261024/LICENSE.txt)
z copyright2026 aradix85 są zgodne z manifestem. Atrybucję wskazuje również
docstring własnego narzędzia.

Narzędzie wybiera przez AST jawną listę przejrzanych funkcji/klas oraz
stałe TOKEN/MAX_DEPTH. Wykonuje je z odroczonymi adnotacjami i standardowymi
re/pathlib; nie wykonuje importów modułu referencyjnego ani jego odkrywania
ścieżek, lokalizacji, modów czy okien. Wykorzystuje tokenizer, parser,
tablice typów, Templates, inherited, inline_using, fill_blocks i flattened.
Własny ograniczony spacer zastępuje pełne build: pomija deklarowane
tooltipwidget, rozpoznaje tylko sprawdzone klasy button/textbox i siedem
jawnych grup właściwości. Nieznana grupa/klasa odmawia, zamiast znikać
z mianownika. Nie wykonano całego guimap.py ani pairing.py jako modułów.
Wyrównanie wszystkich optymalnych wariantów pochodzi z własnego narzędzia
pierwszej próby, importowanego bez wykonania jego main.

Nie kopiowano deklaracji GUI gry ani ich rozwiniętych ciał do projektu.
JSON zawiera hashe, identyfikatory użytych typów/szablonów i bloków,
publiczne klucze/podpisy oraz podsumowania klas i dopasowania.

### Zakres zależności i rozwinięcia

Ponownie ustalono bieżącą instalację z manifestu Steam: ten sam katalog,
app3450310/build24187685, FileVersion1.0; nowy hash EXE zgodny z C0DB.
Nie jest to sprawdzenie działającego procesu. To samo archiwum z27 września
ma niezmieniony SHA25642B04C7E1A7CB00ABAA16A6CA914C25554D88CB059548E3702A183CC7E671AB4.
Weryfikacja dotyczy całych poddrzew czterech przycisków: ChildrenVerified,
liczby dzieci i brak dalszych potomków. Historyczne adresy pozostają
wyłącznie kluczami danych offline.

Jawny zbiór obejmuje osiem lokalnych plików GUI:

- `game/loading_screen/gui/shared/defaults.gui`, `tooltip.gui`,
  `shared/sounds.gui`, `textformatting.gui`, `preload/fonts.gui`;
- `game/main_menu/gui/shared/main_menu_buttons.gui`,
  `shared/frontend_templates.gui`, `frontend_mainview.gui`.

Rozwinięcie użyło18 nazw typów/szablonów; kompletna lista i hashe ośmiu
plików są w JSON. Są wśród nich button_wax → button → uberbutton,
button_common_template, button_common_textobj_template,
button_common_textobj_font, textbox → ubertextbox, text_single_template,
szablony czcionek, dźwięków i FrontEndBottomSectionButton.
Dziedziczenie zaczyna od bazy; using wstawia treść w miejscu użycia;
blockoverride zastępuje zawartość nazwanego slotu. Przejście przez
buttonText odsłania pole tekstowe jako rzeczywiste dziecko przycisku,
bez sztucznego węzła buttonText w dopasowaniu runtime.

Zachowano sześć napotkanych nazw bloków, w tym button_texture,
button_push_properties, button_text_properties i small_button_size;
instancje używają override button_texture. Pozostałe grupy to właściwości,
nie dodatkowe widgety. Wykluczenie tooltipwidget jest granicą tej próby:
żaden z czterech archiwalnych przycisków nie ma takiego potomka.
Nie dowodzi to ogólnej semantyki tworzenia tooltipów EU5 ani ich odczytu.

Nie założono kolejności ładowania warstw EU5 według CK3. Używane definicje
są jednoznaczne w jawnym zbiorze; duplikat używanej definicji globalnej
powoduje odmowę. Nie zbadano wszystkich plików i potencjalnych nadpisań
przez inne warstwy/mody. Zgodność z archiwum potwierdza tylko tę próbkę,
nie kompletny model ładowania zasobów.

### Tabela pełnego badanego fragmentu

| ID menu | Przycisk | Klucz na deklaracji przycisku | Rozwinięte dzieci / runtime | Koszt / warianty dziecka |
| --- | --- | --- | --- | --- |
| 6 | anonimowy, Osiągnięcia | ACHIEVEMENTS_LABEL | 1 Textbox / 1 Textbox, bez wnuków | 0 / 1 |
| 7 | settings_button | SETTINGS | 1 Textbox / 1 Textbox, bez wnuków | 0 / 1 |
| 8 | credits_button | CREDITS | 1 Textbox / 1 Textbox, bez wnuków | 0 / 1 |
| 9 | exit_button | QUIT | 1 Textbox / 1 Textbox, bez wnuków | 0 / 1 |

Klasy/kolejność służą dopasowaniu, a nazwy3/3 i publiczne podpisy4/4
są późniejszą kontrolą względem rdzenia i wcześniejszego kontraktu menu.
Zakotwiczenie nadal wykorzystuje settings_button — nie jest to odnalezienie
nieznanego okna bez nazw. Cztery identyczne poddrzewa nie rozróżniają zamiany
dwóch przycisków o tym samym kształcie; kontrola podpisów nadal jest potrzebna.

**Luka semantyczna:** odziedziczony Textbox nie ma własnego atrybutu text
w rozwinięciu guimap. Klucz jest na przycisku, podczas gdy archiwalny
Textbox zawiera lokalizowany podpis. To zgodność obserwowanej struktury
i treści, ale nie dowód mechanizmu przeniesienia tekstu w buttonText.
Nie dopisano dziecku klucza z rodzica ani nie wywołano formattera gry.
Znaczenie nazw kluczy porównano z czterema znanymi podpisami; nie uruchamiano
resolvera całej lokalizacji.

### Sprawdzenia i potrzebne dostosowania

Końcowy przebieg PASS. Własne małe fixtures sprawdzają dziedziczenie,
using, podmianę treści w miejscu slotu, kolejność nadpisania atrybutów,
pusty override i odmowę brakującego szablonu. Dodatkowo sprawdzono
cytowane znaki `#`/klamry oraz kontrolę kompletności wejścia.

Istotny wynik przeglądu/testu: guimap.parse przyjmuje EOF wewnątrz
niedomkniętego bloku. Własny wrapper sprawdza bilans klamer na tokenach
przed parsowaniem każdego z ośmiu plików i odrzuca zarówno brak końcowej
klamry, jak i nadmiarową klamrę; klamry wewnątrz cytowanego tekstu nie
zmieniają bilansu. Nie zmieniono zapisanej implementacji referencyjnej.
Pliki czytane są rygorystycznie jako UTF-8-sig; nie zastępujemy błędów
dekodowania znakami zastępczymi. Hashe wejść sprawdzono przed i po przebiegu.

| Syntetyczna zmiana dziecka | Koszt | Optymalne przyporządkowania | Wynik |
| --- | --- | --- | --- |
| Brak Textbox | 1 | 1, pusta mapa | brak; nie zaliczać jako exact |
| Dwa Textbox zamiast jednego | 0,3 | 1, repeat | dodatkowy element; nie zaliczać jako exact |
| Icon zamiast Textbox | 3 | 2 | błędna klasa / niejednoznaczność |

Jeden wariant sam nie wystarcza: potrzebne są również zgodne klasy,
liczby i brak luk/repeat w tym stałym fragmencie. Identyczne struktury
pozostają nierozróżnialne po samej klasie/kolejności.

Koszt przygotowania tego etapu: jedno nowe narzędzie standardowego Pythona,
osiem jawnych plików,18 zależności typów/szablonów, ta sama próbka runtime.
Pole offline_total_seconds w końcowym raporcie wynosi około0,343s i obejmuje
kontrolę hasha EXE, odczyty, rozwinięcie, porównanie oraz fixtures do chwili
utworzenia raportu; wyklucza start terminala/Pythona i zapis raportu.
To jeden przebieg, nie benchmark ani pomiar kosztu czytnika w EU5.
Ponowienia wynikały z dodania strażników kompletności i poprawnego opisu
metryki; nie powtarzano testów DLL, starych prób użytkownika ani gry.

Brak nowej statyki Ghidry, świeżego pomiaru pamięci, oceny NVDA lub kontraktu
runtime. Mapa wspólnych kontraktów nie wymaga zmiany: narzędzie nie zmienia
żadnej gwarancji K-GUI/K-TEXT/K-ACTION ani ich odbiorców. Instalacji,
sterowania i DLL nie zmieniono; brak nowej funkcji lub klawisza do próby.
Gra nie jest potrzebna — jeśli nadal działa, można zamknąć ją zwykłym
sposobem; obecnego stanu procesu nie sprawdzano.

### Jeden następny krok po drugiej próbie

Sprawdzić tę samą metodę offline na pozostałych sześciu publicznych
przyciskach centralnego menu, z zachowaniem jawnych braków i wariantów.
To da bardziej zróżnicowany przykład niż cztery identyczne poddrzewa
i pozwoli ocenić, czy korzystne rozwijanie szablonów nie ukrywa powtórzeń
lub warunkowych wariantów Kontynuuj. Nie wymaga jeszcze startu gry ani
integracji z DLL.

## Przekazanie podpisu przycisku do dziecka

24 października 2026, po drugiej próbie. **Silnik ma jawną drogę
przekazania `text` przycisku do jego pola tekstowego.** Nie jest to
dziedziczenie atrybutu przez wszystkie dzieci. Brak własnego `text` na
Textbox w rozwinięciu guimap nie oznacza zatem braku podpisu w runtime.
Droga prowadzi przez dedykowany wskaźnik dziecka `button+908`, jego
setter i końcowy ciąg `textbox+3C8`, czytany przez naszą warstwę.

To nowy wynik statyczny, wsparty wcześniejszym archiwum, nie nowy pomiar
pamięci ani odsłuch NVDA. Nie wprowadzono reguły automatycznego kopiowania
klucza rodzica do dowolnego Textbox w parserze offline.

### Źródła i granice dowodu

Świeżo sprawdzono lokalizację Steam app3450310/build24187685,
FileVersion1.0 oraz SHA256 EXE C0DB pod wskazaną wcześniej ścieżką.
Wykorzystano istniejący projekt `%USERPROFILE%\AppData\Local\Temp\eu5-ghidra-static\EU5Static`,
Ghidrę12.1.4, zgodny hash programu i celowane funkcje bez pełnej
autoanalizy. Transakcje narzędzia są wycofywane. Zapis ciał dekompilacji
i instrukcji jest wyłącznie w TEMP; nie kopiowano gry do repozytorium.

[Zbiorczy manifest dowodów](../build/reports/buttontext-evidence-20261024.json)
podaje ścieżki/hash pięciu raportów Ghidry,14 celowanych dekompilacji
ukończonych bez DECOMPILE_FAILED oraz11 artefaktów instrukcji niezależnego
Capstone. [Własne narzędzie PE](../tools/Study-EU5ButtonTextStatic-20261024.py)
zapisuje wyłącznie metadane w projekcie; sprawdza EXE przed i po odczycie,
granice sekcji oraz funkcji pdata/unwind. Końcowe instrukcje w realnym
TEMP i hash bieżącego narzędzia zweryfikowano przed publikacją manifestu.
Wcześniejsze raporty eksploracyjne z sandboxowego TEMP nie są trwałym
źródłem instrukcji; właścicielskim dowodem jest zbiorczy manifest.

Pełny liniowy decode Capstone jest zgodny z rozmiarem dziewięciu z11
zakresów. E0EF10 i3292D60 mają niepełny liniowy decode; nie przedstawiamy
tego jako kompletnego dowodu ich wszystkich ścieżek. Ich przepływ
odtworzono w Ghidrze. Instrukcje niezależnie potwierdzają szczególnie
wywołania settera, slot248, pole908 i końcowy adres3C8. Nazwy funkcji
w raportach są robocze, nie symbolami SDK.

Odrzucona hipoteza: funkcja32E5CE0 znaleziona podczas szukania offsetu438
okazała się wyszukiwaniem zasobów, nie parserem definicji przycisku.
Roboczej etykiety ButtonDefinitionApply z raportu TEMP nie należy używać
jako dowodu tej interpretacji. Podobnie E26090 z gałęzi wspólnych
właściwości3310/3A2F nie zastępuje drogi zwykłego podpisu `text`.

### Ustalony przepływ

| Etap | Własny wniosek z Ghidry i instrukcji zgodnego EXE |
| --- | --- |
| Tokeny GUI | Tablica66D50F0/F8 wiąże AD z buttonText;66D4F10/18 wiąże8F z text. Są to nazwy właściwości, nie wskaźniki runtime. |
| Wejście właściwości przycisku | VT631BF20, slot78 → DB3650; pozostałe właściwości delegowane do E0EF10, następnie3292D60. |
| Obsługa text | 3292D60 rozpoznaje8F i dopuszczone postacie wartości; przekazuje ciąg do32929C0. To nie odczyt lokalizacji przez guimap. |
| Właściwy odbiorca | 32929C0 najpierw wywołuje3292A90, następnie odczytuje button+908 i wywołuje na tym obiekcie virtual248 z przekazanym ciągiem. Nie szuka pierwszego dowolnego Textbox w całym poddrzewie. |
| Utworzenie dziecka | 3292A90 tworzy je tylko przy pustym908. Korzysta z kontekstu widgetu+E0 i jego fabryki+438, wyszukanej nazwy z rejestru oraz rodzica-buttonu. Fabryka32AECC0 znajduje nazwaną definicję przez32C8AA0 i buduje przez32ADFC0. Wynik przechodzi sprawdzenie RTTI CPdxGuiTextbox i jest zachowany w908. |
| Setter Textbox | Dla VT630BC60 slot248 to323AFE0. Przechodzi przez przygotowanie tekstu323A8F0, opcjonalny kontroler408 i virtual280. To także wspólna funkcja spotykana w innych klasach, więc konieczny jest właściwy VT. |
| Zastosowany tekst | Dla tego VT slot280 to3233680. Porównuje i kopiuje ciąg do3C8, uwzględnia limit znaków UTF-8 i powiadomienia. Jest to pole już czytane przez dostępność. |

W3292A90 pole `+E0` jest kontekstem GUI, a `context+438` prowadzi do
fabryki. Nie jest to `definition+438` ani dowód, że sam offset zawiera
blok buttonText. Funkcja3248CD0 dostarcza identyfikator używany do
odnalezienia nazwy w rejestrze; nie wykonano rozstrzygającego pomiaru
zawartości tego rejestru w sesji.

### Co to wyjaśnia w próbce i czego jeszcze nie dowodzi

Deklaracja button_common_textobj_template wprowadza Textbox wewnątrz
buttonText, a instancja przycisku zawiera text z kluczem. Archiwum pokazało
po jednym Textbox z właściwym podpisem pod każdym z czterech przycisków.
Nowa statyka wyjaśnia, jak podpis dostarczony przyciskowi może trafić
do dedykowanego Textbox i finalnego3C8. Nie trzeba dopisywać brakującego
atrybutu text do odziedziczonej deklaracji dziecka, aby wyjaśnić ten wynik.

Na zakończenie tej fazy pozostawały dwie dokładnie określone granice
(lokalizację uzupełnia późniejszy raport wskazany powyżej):

- Nie odtworzono całego wcześniejszego przekształcenia klucza GUI
  (np. SETTINGS) w lokalizowany ciąg. 323A8F0 przygotowuje już dostarczony
  tekst, m.in. ma warianty pseudolokalizacji; nie stanowi dowodu kompletnego
  resolvera klucza. Sam setter nie uprawnia do tłumaczenia kluczy offline.
- Fabryka wyszukuje nazwę definicji; nie powiązano niezależnie wartości
  nazwy z rejestru z konkretnym literalem buttonText ani nie zmierzono908
  w archiwalnym procesie. Połączenie tej nazwy bloku z jego konkretną
  instancją jest zgodne z deklaracją i4/4 publicznych poddrzew, ale nie
  kompletnym kontraktem całego parsera/fabryki EU5.

Wniosek można więc stosować do opisu pochodzenia publicznego podpisu:
„klucz zadeklarowano na przycisku; silnik przekazuje tekst przez jego
dedykowane dziecko”. Nie wolno zamienić tego w ogólne „każdy Textbox
dziedziczy text rodzica” ani w nowe dopuszczenie pamięci/funkcji DLL.

### Kontrakt badawczy i sprawdzenia

Identyfikacja: powyższy zgodny EXE, dokładny wariant publicznego menu,
VT631BF20 oraz VT630BC60. Zależności: K-EXE, K-GUI, K-TEXT; K-HWND/K-ACTION
pozostają wymaganiami przyszłych wywołań, których tutaj nie wykonywano.
Obserwowane ABI settera32929C0 to RCX=button, RDX=wskaźnik ciągu gry;
wywołanie dziecka zachowuje ten argument. Kod przygotowuje/kopiuje własne
ciągi tymczasowe i zwalnia własny heap; z tego badania nie wynika prawo
czytnika do zwalniania wskaźników gry lub wywoływania settera.

To nie nowy kontrakt wywołania: nie zmierzono wątku, lifetime908,
świeżej tożsamości lub stanu. Utrata tożsamości, inny VT, prywatny edytor
lub nieznana rodzina nie pożyczają tej interpretacji. Ten sam323AFE0
w edytorach nie pozwala na ogólne logowanie ich treści. Odbiorca w produkcji
nadal wymaga rzeczywistego, świeżo sprawdzonego publicznego tekstu.

Sprawdzenia: hash EXE/programu Ghidry, funkcje/zakresy i virtuale, celowany
przegląd instrukcji oraz hashe zachowanych artefaktów. Dotychczasowy wynik
archiwum8/8 nie był ponawiany i nie jest nowym pomiarem908. Nie dodano
fixture udającego wykonanie gry, nie kompilowano ani nie testowano DLL.
Własny indeks zakresów PE przyspieszono po przerwaniu zbyt szerokiego
przebiegu eksploracyjnego; wyniki offsetowych kandydatów nie były dowodem
semantyki. Nie uruchomiono gry, sond runtime ani NVDA.

Faza statyczna zakończona. Gra nie jest potrzebna; jeśli nadal działa,
można zamknąć ją zwykłym sposobem. Brak nowej funkcji lub klawisza do próby.
Ówczesny następny krok w tym wątku: rozpoznać wcześniejsze przetwarzanie
klucza text na ciąg lokalizacji, zanim dopuścimy semantyczne przypisanie
klucza do dziecka w narzędziu offline. Nie wymaga to automatycznego startu.
