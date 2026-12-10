# Uzgodnienia obsługi EU5 Access

Aktualne zasady wyodrębnione 5 października 2026 z AGENTS i raportów;
obsługę lobby i Zasad uzupełniono 18 października 2026.
To opis przyjętej obsługi; zakres rzeczywistego potwierdzenia NVDA podaje
[STATUS](../STATUS.md), a kontrakty techniczne [indeks API](api-index.md).
Nie zastępują nowego zlecenia ani jednorazowej zgody na start EU5.

## Wspólna nawigacja

Na obecnym etapie 5D52 (Core CDD7) tester, menu i Twórcy udostępniają
odczyt przez Góra/Dół i Home/End. W testerze Dół lub End wybiera OK,
Enter na OK i Escape żądają zamknięcia. W menu i w Twórcach Enter oraz
Escape trafiają do gry. Zakres najnowszego odbioru podaje
[raport wspólnej nawigacji](wspolna-nawigacja-5d52-20261208.md).
Dodatkowe pozycje menu obejmują widoczny wariant Kontynuuj i konta,
Mody i DLC, wersję oraz sumę kontrolną. Home i End obejmują całą listę.

- Góra/Dół: poprzednia/następna widoczna pozycja bieżącego obszaru; bez zmiany gry.
- Home/End: pierwszy/ostatni element bieżącej listy. Nie zawijać list automatycznie.
- Enter: aktywacja wybranej, świeżo potwierdzonej akcji. Informacja bez akcji nie wywołuje gry.
- Tab/Shift+Tab: kolejny/poprzedni obszar tam, gdzie go przygotowano, z osobną zapamiętaną pozycją.
- Lewa/Prawa: właściwa wartość suwaka lub nawigacja/rozwijanie drzewa, zależnie od kontrolki. Spacja: właściwy checkbox.
- Ctrl+Shift+F12: pauza/wznowienie nawigacji i zwolnienie jej klawiszy dla NVDA/gry, także Home/End.
- Nowe miejsce: nazwa obszaru i bieżący element. Odczyt: nazwa, istotny typ/stan/wartość, bez nadmiarowych powtarzanych prefiksów.
- Większy dokument: jeden fragment/wiersz na pozycję, bez „Tekst” przed każdą linią. Rozpoznane znaczniki stylu usuwane, treść i akapity zachowane. Nie poprawiać heurystycznie lokalizacji gry.
- Zmiana pozycji, modelu/danych, pauza lub utrata fokusu anuluje oczekiwanie/potwierdzenie. Błąd nie odbiera skrótów NVDA/systemu ani możliwości wyjścia.

## Tooltipy — uzgodniony panel i zagnieżdżenia

21 października, po fazie58: NVDA potwierdziło ruch treści i przejście
do listy odnośników bez timeoutu. Przygotowana korekta pojemności
odczytu zachowuje klawisze, komunikaty i terminy. Dziecko Religii
wymaga próby nowej DLL; nie powtarzamy udanej nawigacji bez potrzeby.

21 października, po sesji57: przygotowany wspólny odczyt Góra/Dół,
Home/End, Tab/Shift+Tab i Enter na treści zatwierdza pozycję dopiero po
końcowych kontrolach, a BUSY jej nie przesuwa. Odmowa dziecka zachowuje
rodzica i obie pozycje. Klawisze, komunikaty i terminy bez zmian; otwarcie
odnośnika i Escape mają własne drogi. Zmiana wymaga próby nowej DLL,
nie ponawiamy1E68. Gra do przygotowania nie jest potrzebna.

21 października, po sesji56: przygotowano wspólny odczyt przed otwarciem
panelu, z zachowaniem rodzica po niespójności oraz mową dopiero po końcowych
kontrolach. Dodany model listy bloków używa wspólnego czytnika potwierdzonej
rodziny. Klawisze, komunikaty i limity bez zmian; nowy odsłuch wymaga
poprawionej DLL. Faza56 zakończona, gra do przygotowania nie jest potrzebna.

21 października, F27D: przygotowane oczekiwanie na własny deferred Remove
nie ponawia akcji i nie odnawia terminu. Czytnik wspólnej właściwości
kontenerów używa osobnych potwierdzonych układów. Klawisze pozostają
bez zmian; pełna treść i powroty nowych wariantów wymagają oceny NVDA.

21 października, przygotowana DF4E: pojedynczy Enter na odnośniku MAP
ma jeden spójny odczyt rodzica, z odrzuceniem wyniku po nieudanej końcowej
kontroli. Bez ponowienia akcji lub wydłużenia limitu. Klawisze pozostają
Alt+T → Tab → Enter i Escape po jednej warstwie; pełna treść nowego
czytnika ikon i dziecka nadal wymaga odbioru w grze/NVDA.

20 października, [AD9C](tooltipy-escape-zasady-20261020.md): przygotowano
zakresy odczytu i unieważnienie niespójnej próbki. Klawisze i termin
tooltipu pozostają. W sesji52 potwierdzono Grafikę; Religia i Dyplomacja
nadal odmawiają, Zestawy nie zamykają się pojedynczym Escape, a Escape
Zasad zatrzymał rzeczywisty dialog potwierdzenia. Przygotowany czytnik
wspólnego modelu Dyplomacji i diagnostyka nie zmieniają klawiszy ani
zasad potwierdzania. Instalacja i rzeczywisty odbiór w STATUS.

20 października, E18C: etap szczegółowej diagnostyki zaakceptowanego
planu. Klawisze i warunki dopuszczenia pozostają bez zmian. Wynik
pojedynczego Alt+T/Enter/Escape zgłasza użytkownik; po odmowie nie
ponawiamy akcji w celu wymuszenia przejścia. Po zakończeniu wspólnej
fazy pomiarów asystent wyraźnie informuje, czy gra jest jeszcze potrzebna.

Uzgodnienie użytkownika z 7 października2026, przygotowane w kodzie8 października.
Zastępuje wcześniejszą propozycję F1. Stan instalacji i próby podaje STATUS;
zakres kodu oraz dowodów opisuje [panel i silnik](tooltipy-panel-i-silnik-20261008.md).

- Lewy Alt+T: przy fokusie gry otwiera/pobiera podpowiedź bieżącego elementu wybranego w naszej nawigacji, o ile skrót nie jest zajęty przez grę. Nie wymaga fokusu myszy ani aktywacji zwykłej akcji elementu. Bieżące przypisania profilu i GUI są sprawdzane przed przejęciem skrótu; AltGr i skróty NVDA/systemu pozostają wolne. Zakres rozpoznanych źródeł podaje raport implementacji.
- Przy potwierdzonym braku: „Ten element nie ma podpowiedzi”, bez zmiany pozycji lub ekranu. Nieudany odczyt, nieobsługiwany formatter albo utrata źródła daje osobną odmowę, np. „Nie udało się odczytać podpowiedzi”; nie przedstawiać go jako braku tooltipu.
- Rozpoznana nieobsługiwana treść kończy odczyt odmową formatu bez czekania na timeout. Zajęty czytnik lub niegotowa para klatki może oczekiwać wyłącznie do pierwotnego terminu; nie oznacza nieobsługiwanego formatu. [Przygotowany wariant7883](tooltipy-wspolne-klasy-20261020.md), bez nowej próby NVDA.
- Gdy rzeczywisty tekst nie ma własnego popupa, ale ma odnośniki gry, Alt+T otwiera „Podpowiedzi w tekście elementu”: jego pełny tekst i listę odnośników, otwieranych Tab → Enter. Widok nie udaje body własnego tooltipu. Escape z dziecka wraca do tej listy, kolejny do elementu ekranu. [Poprawka i granice próby](tooltipy-tekst-elementu-i-zasady-busy-20261014.md).
- Przekroczenie czasu daje „Nie udało się odczytać podpowiedzi: przekroczono limit czasu”. Przy otwieraniu dziecka komunikat dotyczy podpowiedzi z treści, a rodzic zachowuje obszar i obie pozycje. Nie ponawiać odczytu automatycznie.
- Przy niepotwierdzonej stabilności obserwacji: „Nie można potwierdzić stabilnej treści podpowiedzi”. Nie oznacza to braku tooltipu ani nieobsługiwanego formatu. Nieudane dziecko zachowuje rodzica i jego pozycje; Escape wraca zgodnie ze zwykłą obsługą. [Przygotowana76DA i granice próby](stabilizacja-lobby-tooltipy-20261020.md).
- Panel w warstwie dostępności ma dwa obszary/listy: **Treść podpowiedzi**, potem **Podpowiedzi z treści**. Tab/Shift+Tab przełączają listy. Góra/Dół/Home/End czytają wybraną listę, z osobną zapamiętaną pozycją. Otwarcie ustawia pierwszą pozycję treści i ogłasza źródło podpowiedzi.
- Treść zachowuje nagłówki, akapity i kontekst wartości, bez „Tekst” przed każdą linią. Sam body gettera nie zastępuje pełnej treści z dodatkowymi częściami widocznymi w tooltipie gry.
- Druga lista zawiera wszystkie podpowiedzi udostępnione przez rzeczywiste odnośniki bieżącej treści, w kolejności ich występowania. Podpis pochodzi z gry; cel wymaga rozpoznanego typu i świeżego modelu. Nie tworzyć podpowiedzi ze zwykłych słów, nie otwierać dowolnej akcji/URL jako tooltipu. Brak odnośników ogłasza „Brak podpowiedzi w treści”. Nierozpoznane odnośniki oznaczają niepełne rozpoznanie, nie pustą listę.
- Enter na pozycji drugiej listy otwiera jej podpowiedź jako kolejną warstwę tego samego panelu z tymi samymi dwiema listami. Enter na zwykłym fragmencie treści nie aktywuje gry. Nie pobierać automatycznie całego drzewa zagnieżdżeń.
- Każda warstwa zachowuje obie pozycje i wybrany obszar. Escape zamyka tylko bieżącą warstwę i wraca do poprzedniej, odczytując zachowaną pozycję; po zamknięciu ostatniej wraca do tego samego elementu i obszaru poprzedniego ekranu. Escape panelu nie może równocześnie zamknąć ekranu gry.
- Przed otwarciem dziecka, odczytem i powrotem wymagane są świeże źródło, model, widoczność/warstwy i fokus. Błąd otwarcia dziecka zostawia bieżącą podpowiedź z komunikatem. Zmiana źródła/ekranu/modelu, obca modalność, utrata fokusu lub pauza unieważnia stos; nie odtwarzać usuniętych widgetów ani tekstu poprzedniego elementu. Powrót jest ogłaszany tylko po potwierdzeniu bieżącego celu.
- Ctrl+Shift+F12 oraz skróty NVDA/systemu pozostają dostępne. Nowy skrót wymaga własności down/up wyłącznie dla obsłużonego Alt+T, bez ogólnej osłony klawiatury, syntetycznego wejścia lub reaktywowania SI_INPUT_ACTIONS_ENABLED.

## Menu, tester i Twórcy

- 28 października przywrócono czytnik542F. Poniższy odbiór BE00 pozostaje
  historycznym wynikiem eksperymentu. Przygotowywany kanał MCP służy
  pomiarom asystenta; nie zmienia klawiszy ani nie zastępuje próby NVDA.
  [Stan wdrożenia](mcp-diagnostyka-542f-20261028.md).
- Menu: Kontynuuj i Hostuj nową grę wymagają drugiego Entera po zapowiedzi, w 5 s, na tym samym celu. Pozostałe zwykłe przyciski pojedynczego Entera.
- Wersja i suma kontrolna są własnymi przyciskami kopiowania, nie widgetami gry. Enter kopiuje wyłącznie świeżą wartość; sukces po sprawdzeniu CF_UNICODETEXT, bez prefiksu/fallbacku.
- Wpis ładowania dopuszczony tylko przy potwierdzonej aktywnej fazie w rozpoznanym menu; tekst zachowany w obiekcie GUI nie dowodzi obecności na ekranie.
- Tester ma komunikat i rzeczywisty OK. End/Dół wybiera OK, Enter go aktywuje w obsługiwanym wariancie. Sukces: zanik tego testera i rozpoznane menu. Escape gry może zamknąć dialog bez callbacku OK — nie utożsamiać tych dróg.
- Twórcy: pełny dokument z nagłówkami; End wybiera Wstecz. Enter na Wstecz lub Escape z panelu używa tego samego rzeczywistego przycisku; wymagane ukrycie obu części panelu i menu.
- 5D52, Core FF90: 9 grudnia użytkownik potwierdził przejście menu → Twórcy → menu klawiaturą. Sonda potwierdziła odczyt menu po ACK. Escape pozostaje osobną próbą. [Odbiór](tworcy-aktywacja-5d52-20261202.md#próba-klawiatury-na-ff90--9-grudnia).
- Core BE00 czyta rzeczywiste podpisy dziewięciu prostych przycisków menu i Wstecz Twórców bez identyfikowania ich polskim literałem. Klawisze i polskie instrukcje pozostają te same; zmiana podpisu lub tożsamości Wstecz przed wykonaniem unieważnia żądanie. Kontynuuj zachowuje dotychczasową obsługę. [Zakres wdrożenia i dowodów](podpisy-przyciskow-wdrozenie-20261024.md): testy i instalacja zakończone;28 października użytkownik potwierdził nawigację menu/Twórców, odczyt NVDA, Home/początek, End/końcowy Wstecz oraz powrót przez Wstecz i Escape. Odbiór z planu zakończony.
- OCR w DLL, trzy panele aktualności i Twórcy: Wolniej/Wstrzymaj/Szybciej wycofane. Nie przywracać bez nowego polecenia.

Źródła: [aktywacja menu](aktywacja-menu-ghidra-20261001.md),
[tester](stan-ok-i-warstwy-ghidra-20261001.md), [Twórcy](odczyt-tworcy-20261002.md),
[schowek](schowek-i-drzewo-osiagniec-20261002.md).

## Mody i DLC

- Pozycja menu po Wyjdź, przed blokiem konta. Enter otwiera przez rzeczywisty mods_gui_button.
- Cztery obszary Tab/Shift+Tab: Zestaw, DLC, Mody, Przyciski panelu. Strzałki/Home/End czytają bieżący obszar. Szczegóły i zakres potwierdzeń niżej.
- Enter na ostatnim przycisku lub Escape zamyka cały panel przez rzeczywisty widget; wynik wymaga ukrycia tego samego okna i rozpoznanego menu. Zamknięcie nie uruchamia Zapisz/Zastosuj.
- Przygotowane ostrzeżenie „Problemy z zestawem modów” ma pierwszeństwo przed panelem. Góra/Dół/Home/End czytają pytanie i kontrolki; End wybiera OK, End → Góra Anuluj. Enter na Anuluj lub Escape anuluje; OK wymaga drugiego Entera w15s po zapowiedzi kontynuacji zapisu lub Zastosuj mimo problemów. Nie potwierdzać automatycznie. „Pokazuj to ostrzeżenie” odczytowe, bez zmiany konfiguracji lub domniemanego stanu checkboxa; tooltip poza zakresem. [Pomiar i zakres](mody-dlc-ostrzezenie-20261006.md); instalacja/NVDA w STATUS.

## Osiągnięcia

- 5D52, Core 2706: wspólny odczyt nagłówka i zakładek w Ustawieniach oraz Osiągnięciach. Home wybiera nagłówek, góra/dół przemieszczają odczyt, End wybiera ostatnią zakładkę. Próba obejmuje nazwy zakładek. [Rozpoznawanie okna i źródła tekstu](wspolny-frontend-5d52-20261209.md).
- Core 712B dodaje odczyt treści aktywnego filtra. Tab i Shift+Tab przechodzą między zakładkami i treścią. Góra/dół/Home/End czytają grupy, liczniki i wpisy w grupach rozwiniętych w grze. [Zakres próby](wspolny-frontend-5d52-20261209.md#treść-i-osobne-obszary-nawigacji-w-core-712b).

- Dwa filtry, niepuste grupy, ich osiągnięcia oraz końcowy Zamknij. Nowe otwarcie/filtr zwija grupy; odświeżenie zachowuje tylko to samo źródło/model i pozycję.
- Prawa rozwija grupę i pozostaje na niej; Dół lub kolejna Prawa wybiera pierwszy wpis. Lewa z wpisu wraca do grupy, kolejna Lewa ją zwija.
- To własne drzewo prezentacji, bez wywoływania wizualnego ToggleCollapsed gry. Cały model dostępny niezależnie od wzrokowego przewijania.
- Wpis czyta nazwę, stan zdobycia i opis. Filtr wymaga potwierdzonej zmiany modelu/listy. End → Enter i Escape używają rzeczywistego Zamknij; wynik wymaga ukrytego okna i menu.

Źródła: [Osiągnięcia](osiagniecia-20261002.md), [drzewo](schowek-i-drzewo-osiagniec-20261002.md).

## Formularze konta i dokumenty

- Enter na polu otwiera standardowy edytor/listę Windows wewnątrz DLL na HWND. Enter zapisuje setterem do formularza; Escape własnego edytora anuluje. Hasło ES_PASSWORD, odczyt puste/wypełnione. Prywatne wartości nie trafiają do naszych logów/sond.
- Stwórz konto: 14 pozycji, opcjonalny marketing Spacją/Enterem. Utwórz wymaga drugiego Entera w 15 s na tych samych danych; nie wysyłać próbnej rejestracji automatycznie. Samo Hide nie potwierdza konta.
- Umowa/Polityka prywatności: wewnętrzny legal_docs_viewer ma pierwszeństwo przed formularzem. **Zamknięcie wyłącznie po wybraniu OK i Enterze**; End wskazuje OK. Escape tylko objaśnia. OK oznacza dokument jako przeczytany, nie akceptuje umowy ani nie tworzy konta. Nie dodawać własnego Zamknij/Hide/Logout.
- Zaloguj się z menu i z tworzenia konta prowadzi do rozpoznanego formularza. Nie ponawiać logowania automatycznie. Sukces auth: ten sam LoginView/backend, świeża faza 4 SDK; stan GUI/powrót sprawdzane osobno, nie tylko stan 1 UI/Hide.
- Konto czyta rzeczywiste login_status prywatnym kanałem. Użytkownik upoważnił do nazwy profilu oraz e-maila, jeśli są tym elementem menu. Nie pobierać pełnego adresu ze schowanego SDK ani nazywać zamaskowanego adresu nazwą profilu.
- Po zalogowaniu Profil społeczny/Wyloguj się zastępują Stwórz konto/Zaloguj się. Modal „Nie znaleziono profilu społecznościowego” wymaga osobnego rozpoznania; nie obchodzić zasłonięcia ani nie tworzyć profilu automatycznie.
- Profil: zapis edytora nazwy zmienia draft, nie serwer. Utwórz profil może także zmienić istniejącą nazwę: drugi Enter w 15 s po wyraźnym odczycie skutku/nazwy, na tych samych danych/modelu. Sukces wymaga własnego żądania, ProfileApi.phase 7, ukrytego formularza i świeżego menu; faza 4 uwierzytelnienia nie wystarcza. Anuluj/Escape używają rzeczywistego przycisku Hide; nie anulują już wysłanego żądania serwerowego.
- Nie prosić o dane w czacie, nie ponawiać operacji konta lub nazwy automatycznie. Reset hasła i inne stany wymagają własnego rozpoznania.

Źródła: [tworzenie konta](tworzenie-konta-20261002.md), [logowanie](logowanie-20261002.md),
[profil](profil-spolecznosciowy-20261002.md), [udany zapis](proba-zapisu-profilu-20261003.md).

## Ustawienia i kwarantanna sterowania

- 5D52, Core 712B: Tab i Shift+Tab przełączają zakładki, opcje aktywnej strony oraz dwa przyciski panelu. Góra/dół/Home/End czytają bieżący obszar. W znanych wariantach listy rozwijanej i suwaka czytnik podaje pokazaną wartość. Ten etap jest odczytowy.
- Core 4451 dodaje „Zaznaczone” i „Niezaznaczone” dla rozpoznanego pola wyboru oraz Enter na wybranej karcie. Przy czystych Ustawieniach End w obszarze przycisków wskazuje „Zamknij panel”, a Enter korzysta z krzyżyka i potwierdza powrót do menu. [Zakres próby](wspolny-frontend-5d52-20261209.md#stan-pól-wyboru-karty-i-zamknięcie-ustawień).
- Kandydat 8569 przełącza rozpoznane pole wyboru Spacją i czyta nowy stan po potwierdzeniu. W zmienionych Ustawieniach pierwszy Enter na „Zapisz” lub „Odrzuć” podaje skutek. Drugi Enter na tej samej pozycji w ciągu 15 sekund wywołuje akcję. Odrzucenie pozostawia otwarty panel, zapis przywraca menu główne. [Zakres próby](wspolny-frontend-5d52-20261209.md#próbna-edycja-i-akcje-frontendu).
- Kandydat ECD7 przechodzi o jeden krok suwakiem float lub o jedną pozycję standardowego selektora klawiszami Lewa/Prawa. Potwierdzony wynik czyta jako aktualną wartość. Enter na rozpoznanych grupach osiągnięć i zapisów oraz na kartach rekomendowanych krajów aktywuje wybraną pozycję. [Zakres próby](wspolny-frontend-5d52-20261209.md#wspólny-kolektor-i-edycja-wartości).

- Pojedyncza zweryfikowana podpowiedź własnego ustawienia nie powinna wstrzymywać całej nawigacji. Jawna akcja usuwa ją mechanizmem gry na HWND przed ponowną walidacją; nie dotyczy obcych podpowiedzi ani modalnych okien. Nie udostępnia jeszcze treści tooltipów. [Kontrakt i zakres próby](ustawienia-podpowiedz-20261007.md).
- Trzy obszary Tab/Shift+Tab: zakładki, opcje strony i przyciski zapisu. Strzałki wybierają, Enter dopiero przełącza kategorię; zachować osobne pozycje.
- Siedem rzeczywistych zakładek EU5. Natywne dolne akcje to Odrzuć i dynamiczne Zapisz/Zamknij; nie dodawać czterech bazowych przycisków Jomini. Własne pozycje przygotowane wcześniej nie dowodzą dostępności aktora remapu.
- Suwaki/liczby/checkboxy/listy: rzeczywisty zakres, krok i formatter, setter/predykaty na HWND; odczyt żądanej wartości po zmianie. Nietypowe/niepotwierdzone typy jawnie odczytowe.
- Odrzuć: rzeczywiste Restore, nie wymuszać enabled dla remapu. Zapisz/Zamknij uruchamia Apply/zapis, także przy podpisie Zamknij; zapowiadać skutek. Void nie dowodzi poprawności pliku. Escape panelu objaśnia przyciski, bo krzyżyk może otworzyć osobny modal.
- **SI_INPUT_ACTIONS_ENABLED=0:** wyłączone remap, capture, Save/Load/Default profilu, nazwa pliku i własne Cofnij. Lista przypisań pozostaje odczytowa. Nie przywracać aktora samą zmianą porównania tagu −1→0.
- Incydent ujawnił trwała osłona przechwytująca klawiaturę przed jawnym odbiór klawisza i błędne sprawdzenie pustego natywnego slotu. Powrót tej funkcji wymaga dowodu obu stanów, zawsze działającej pauzy/wyjścia oraz nowej próby. Nie generować klawiszy ani zgadywać VK→SDL. Przy present=1 bez podpisu powiedzieć, że przypisanie istnieje, ale gra nie podała nazwy.
- Historyczne wymagania nieczynnych operacji profilu (drugie potwierdzenie w 15 s, cofanie śledzonych slotów/draftu bez cofania zapisanych plików) zachowane w raporcie uzupełnienia; nie oznaczają zgody na reaktywację.

Źródła: [trzy obszary](ustawienia-trzy-obszary-20261003.md),
[nietypowe kontrolki](ustawienia-brakujace-kontrolki-20261003.md),
[incydent](../build/reports/settings-input-freeze-50452-20261003.md),
[Ghidra Show](../build/reports/settings-input-show-incident-50452-20261003.md).

## Wczytywanie i Nowa gra

- 5D52, Core 712B: Wczytaj grę czyta liczbę grup na liście i „Wstecz”. Rekomendacje czytają kraje, ich style gry i „Wstecz”. Oba ekrany mają odczyt strzałkami, Home i End po zwykłym otwarciu przez grę.

- Wczytaj grę: obecnie odczyt pustej listy i Wstecz. SaveGameItem.Select oraz LoadLatest faktycznie wczytują zapis — nie używać ich do strzałek. Zapisy/ich usuwanie wymagają nowego powiązania; nie tworzyć próbnego zapisu automatycznie.
- Powitanie MainView i rekomendacje SinglePlayerView są osobne. Drogi do rekomendacji/dowolnego kraju oraz Graj wymagają dwóch Enterów w 15 s. SelectScenario tylko wybiera; StartGame jest osobną akcją.
- Pomijanie powitania i podstawowego samouczka to różne opcje zapisywane od razu; zapowiadać skutek bez domniemanego I/O-success. Nie pomijać callbacku audio +0xC0.
- Karta rekomendowanego kraju używa rzeczywistego wewnętrznego przycisku z pełnymi Select/Warp i Widget+0x38. Nie używać zasłoniętej karty zewnętrznej ani pomijać callbacku. Nieczytelna pozycja nie blokuje dalszych strzałek, ale nie ma aktywacji.
- Po usunięciu menu podczas przejścia czekać wąsko na nowy kontekst, bez szerokiego skanu i retry akcji. Nie utożsamiać dispatch/Hide/nowego ekranu oczekiwania z rozpoczętą kampanią.

Źródła: [Wczytaj](wczytywanie-gry-20261003.md), [Nowa gra](nowa-gra-20261003.md).

## Mapa wyboru kraju

Poniżej opisano kod wspólnej poprawki z 18 października. Odmowę kontroli mapy
na5860 poprawiono w7F9E; użytkownik potwierdził odczyt nazw i pozycji Listy.
Na EFE6 potwierdzono odczyt kluczy, grup i zastosowanie filtra; natywne
sortowanie nadal wymaga próby. Dodatkowe akcje
lobby, Ironman/reset i okno zestawów nadal wymagają próby nowej DLL.
Aktualną diagnozę i ocenę NVDA podaje [STATUS](../STATUS.md).

- Cztery obszary Tab/Shift+Tab: Lista krajów, zakładki informacji, treść strony i przyciski. Każdy zachowuje pozycję; przejście obszaru nie zmienia kraju ani strony.
- Siedem przycisków w kolejności: Graj, Lista krajów, Losowy kraj, Tryb obserwatora, Wyczyść obserwowany kraj, Zasady gry, Wstecz. W obszarze przycisków End → Góra nadal wskazuje Zasady gry.
- Domyślnie Enter na przycisku Lista krajów otwiera płaską listę. Potwierdzona zamknięta lista gry otrzymuje jedno pełne zdarzenie i wymaga potwierdzenia otwarcia; już otwartej nie przełączamy ponownie. Nieznany stan daje odmowę, także przy zerowej liczbie krajów.
- Płaska lista zachowuje rzeczywistą kolejność krajów udostępnioną przez grę. Przygotowanie pomija geografię i grupy. Nazwy pobierane są na żądanie, w blokach do16 pozycji obejmujących wskazany kraj; bez odczytu wszystkich nazw ani następnego bloku w tle.
- **Spacja wyłącznie na przycisku Lista krajów** przełącza lokalną prezentację lista/drzewo i zapowiada wybór. Enter otwiera wybraną prezentację. Samo przełączenie nie zmienia gry ani nie otwiera listy. Spacja na innych pozycjach lobby nie jest tym przełącznikiem.
- Góra/Dół/Home/End wybierają kraj bez zmiany gry. Enter wybiera go dopiero po świeżym sprawdzeniu źródła, pełnej referencji i dostępności; wynik wymaga potwierdzenia tego samego kraju w modelu wyboru. Nie rozpoczyna kampanii i nie jest automatycznie ponawiany.
- **Lewa lub Prawa w gotowej płaskiej liście** otwiera własny panel Sortowanie. Pięć pozycji: Nazwa kraju, Trudność, Typ kraju, Ludność, Unikalna zawartość. Góra/Dół/Home/End tylko wybierają klucz; Enter wykonuje jedno natywne sortowanie. Na bieżącym kluczu przełącza kierunek, na innym stosuje domyślny kierunek gry. Escape wraca do listy. Tab/Shift+Tab przełącza Sortowanie i Filtr geograficzny, z osobną pozycją w każdej liście.
- Filtr geograficzny ma zakresy Wszystkie kraje, kontynenty i podgrupy dawnego drzewa oraz Nieustalone, jeśli występują. Góra/Dół/Home/End wybierają zakres; Enter stosuje go wyłącznie w warstwie dostępności, bez wyboru kraju lub zmiany kolejności gry. Zachować pozycję pasującego kraju, inaczej przejść do pierwszego wyniku. Pierwsze jawne wejście przygotowuje podział i nazwy grup; zwykłe otwarcie Wszystkich krajów nie czyta geografii. Escape/wyjście do Sortowania/pauza/fokus przerywają przygotowanie bez odtwarzania Entera. Gotowy filtr pozostaje po sortowaniu wyłącznie po świeżym potwierdzeniu kryterium i kraju; odmowa nie przełącza go samoczynnie na Wszystkie. Jawny Enter na Wszystkie kraje usuwa filtr. [Zakres i sprawdzenia](plaska-lista-krajow-20261018.md#filtry-geograficzne).
- Przy chwilowej aktualizacji GUI otwarcie panelu, ruch po kluczach/zakresach i Tab mogą dokończyć czysty odczyt w pierwotnych300ms od klawisza. BUSY nie przesuwa pozycji ani nie czyta starej treści. Nowy klawisz zastępuje odczyt; Escape, fokus, pauza lub utrata źródła go anulują. Przygotowanie katalogu ma jeden termin15s od wejścia i zachowuje postęp podczas BUSY. Enter nie jest odkładany ani odtwarzany, także po zakończeniu przygotowania. [Kontrakt](sortowanie-filtry-odczyt-busy-20261018.md).
- Przygotowanie filtra jest zapowiadane raz na operację; odebranie partii nazw nie powtarza zapowiedzi. Ostrzeżenie o niegotowym grafie/kontrolkach mapy wymaga500ms ciągłej odmowy i nie powtarza się po pojedynczym dobrym odczycie. Wejście jest wstrzymywane od pierwszej odmowy; timery dotyczą wyłącznie mowy. Gotowa nawigacja nadal wymaga świeżego proof.
- Po wysłaniu sortowania stare nazwy są unieważniane. Sukces wymaga potwierdzenia klucza, kierunku, zakończenia aktualizacji oraz pełnego świeżego źródła z tymi samymi krajami i wyborem. Nowy porządek pochodzi z gry, nazwy pozostają leniwe, a wskazanie podąża za pełną referencją kraju. Brak tego kraju oznacza ograniczenie pozycji do bieżącej listy. Odmowa lub timeout nie ponawia sortowania; niepotwierdzona lista wymaga ponownego otwarcia.
- Drzewo pozostaje do porównania: kontynent → podkontynent → kraj według rzeczywistej stolicy i geografii EU5. Prawa rozwija, Lewa wraca do rodzica lub zwija. Nieustalone powiązanie oznaczamy Nieustalone, bez zgadywania po tagu/nazwie. Grupa czyta nazwę, stan i „Liczba krajów: N”; kraj samą nazwę. Nazwy krajów są pobierane po rozwinięciu podgrupy, nazwy grup z lokalizacji gry. Sam ruch nie wybiera kraju.
- Przygotowane wyjście z Listy lub drzewa: Tab, Shift+Tab i Escape żądają zamknięcia rzeczywistej Listy jej pełnym przełącznikiem. Świeże potwierdzenie ukrycia i niezmienionego kraju udostępnia docelowy obszar; Escape wraca do przycisku Listy. Stary cache zostaje unieważniony, a opis wymaga całego świeżego źródła. Gdy jego odczyt odmówi, docelowy obszar informuje o niedostępnych informacjach i pozwala przejść Tabem do przycisków. Przy już potwierdzonym zamknięciu nie przełączamy Listy ponownie. Nie ma drugiego wyboru kraju ani samoczynnego ponowienia przełącznika. Ponowne jawne otwarcie odczytuje Listę od nowa zgodnie z regułą filtrów poniżej. Przy oczekującym natywnym odczycie nazw przejście odmawia i nie wykonuje się później. Pauza lub utrata fokusu anuluje zamiar, ale wynik wysłanego zdarzenia jest odbierany. Poprawiony handoff ECFF wymaga próby w grze; trzymany Shift nadal podlega bramce modyfikatorów aktora.
- Losowy kraj, Tryb obserwatora i Wyczyść obserwowany kraj wymagają drugiego Entera w15s po zapowiedzi skutku. Losowanie nie obiecuje innego kraju, jeśli gra zwróci ten sam wybór. Wyczyść jest dostępne dla rzeczywiście wybranego obserwowanego kraju przy włączonym trybie obserwatora.
- Włączenie Obserwatora jest **wstrzymane, gdy gra wymaga własnego osobnego potwierdzenia**. Ten wariant nie ma jeszcze obsługi okna i nie jest omijany prostszym callbackiem. Pozostałe rozpoznane warianty wymagają bieżących warunków gry i potwierdzenia trybu oraz wyczyszczenia wyboru. Niczego nie akceptujemy automatycznie.
- Podsumowanie: nazwane liczniki są odczytowe, bez rozwijania. Zawartość: Enter/Prawa na nagłówku rozwija kategorię, Lewa z wpisu wraca do nagłówka, kolejna Lewa zwija. Potwierdzenie wymaga rzeczywistej kategorii, strzałek/listy i tego samego kraju/modelu. Dzieci czytają publiczne nazwy/typy, bez aktywowania linków ani body tooltipów.
- Graj wymaga pełnej sekwencji callbacków na HWND i dwóch Enterów w15s z rzeczywistą nazwą kraju oraz ostrzeżeniem o nieobsługiwanej rozgrywce. Gotowość lobby lub void nie dowodzą wczytania kampanii. Bieżący etap pozostaje bez próby Graj i bez rozpoczynania kampanii.
- Powrót menu po mapie dopuszcza zmierzony jeden korzeń tylko z typowaną tożsamością frontendu przed/po i przy każdym użyciu. Wszystkie zachowane okna tej rodziny muszą być potwierdzone jako zamknięte; nie stosować wyjątku do dowolnego startu.

- Dyplomacja w przygotowanej DLL6C7C ma pozycje „Organizacja międzynarodowa N”, „Kategoria relacji N” i „Relacja N w kategorii M”. To etykiety lokalnej pozycji. Góra/Dół/Home/End przeglądają źródła, Alt+T żąda rzeczywistej podpowiedzi, Enter objaśnia obsługę. Tab zachowuje pozycję; Escape obszaru wraca zgodnie ze wspólną nawigacją. Odczyt body i powrót panelu wymagają próby nowej DLL.

### Zasady gry

- W obszarze przycisków lobby End → Góra → Enter otwiera Zasady z osobnym potwierdzeniem i bez zmiany kraju. Cztery obszary Tab/Shift+Tab: Zakładki, Reguły, Ustawienia panelu, Powrót. Każdy zachowuje pozycję. Zakładki gry to Ogólne, Gra Wieloosobowa i Dodatkowe; Enter otwiera wskazaną zakładkę.
- Góra/Dół/Home/End czytają reguły i bieżące warianty bez zmiany gry. Enter/Spacja na regule czyta opis. Lewa/Prawa wybiera kierunek pojedynczej zmiany; pierwszy Enter zapowiada obecną wartość i kierunek, drugi w15s wysyła pełne zdarzenie właściwej strzałki. Nową wartość czytamy dopiero po potwierdzeniu modelu i GUI. Zasłonięta lub nieaktywna kontrolka odmawia; automatyczne przewijanie nie jest przygotowane.
- Ustawienia panelu czytają Ironman, osiągnięcia, wybrany zestaw/listę zestawów oraz podpisy resetu, zapisu i usuwania. Nazwy zestawów pozostają prywatne. Spacja powtarza odczyt, Lewa/Prawa nie zmienia tych pozycji.
- Enter na Ironmanie zapowiada zmianę trybu; drugi Enter w15s ją potwierdza. Enter na przywróceniu domyślnych zasad zapowiada reset wszystkich reguł; drugi Enter w15s go potwierdza. Obie akcje wymagają świeżego wyniku, a reset rzeczywistych domyślnych wartości gry. Osiągnięcia pozostają odczytowe: wynikają z bieżących zasad, bez osobnego przełącznika.
- Termin potwierdzenia Ustawień panelu zaczyna się przy zapowiedzi i nie odnawia się po odmowie. Przyjęty komunikat NVDA zachowuje lokalny zamiar do tego terminu, jeśli fokus, generacja, pozycja i pin pozostają zgodne. Drugi Enter nadal wymaga świeżego stanu. Gdy zamiar wygasł lub zmieniła się kontrolka, ten Enter tylko anuluje z komunikatem; dopiero kolejny może rozpocząć nowe potwierdzenie. Odebrany podczas aktualizacji interfejsu Enter panelu daje odmowę i nie wykonuje się później. [Zakres poprawki](zasady-panel-enter-20261019.md); instalacja w STATUS.
- Enter na pozycji zapisu otwiera rzeczywiste okno Zestawy zasad. [Odczytowa nawigacja okna](zasady-zestawy-odczyt-20261019.md) ma obszary Informacje, Katalog i Powrót, przełączane Tabem/Shift+Tabem. Strzałki i Home/End przeglądają katalog lokalnie; Enter na Informacjach/Katalogu powtarza odczyt. Escape z dowolnego obszaru lub Enter na Powrocie używa rzeczywistego przycisku zamknięcia; wynik wymaga potwierdzenia powrotu do Ustawień panelu. Nie zamyka równocześnie Zasad. Wybór/zastosowanie zestawu, edycja nazwy, zapis, nadpisanie i usuwanie nie są jeszcze podłączone. Kod DLL6C7C przeszedł kompilację i testy; próba NVDA oraz aktualna instalacja są opisane w STATUS.
- Escape przy zamiarze zmiany anuluje go; kolejny Escape lub Enter na Powrót zamyka Zasady z potwierdzeniem. Fokus wraca na Zasady gry w przyciskach lobby; listy krajów nie otwieramy w tle. Po ręcznym zamknięciu okien gry podczas pauzy oddanie nawigacji wymaga świeżego potwierdzenia zamkniętego rodzica.
- Przy chwilowej aktualizacji GUI czysty odczyt strzałki/Home/End/Tab lub Entera/Spacji opisu może poczekać do końca pierwotnych300 ms. Bez świeżego odczytu nie zmienia pozycji ani nie przerywa mowy komunikatem. Nowy klawisz zastępuje oczekujący odczyt; pauza, utrata fokusu/źródła lub termin go anulują. Sama zajęta klatka bez klawisza zachowuje wybrany kierunek i pin potwierdzenia z pierwotnym terminem15s; następny Enter nadal wymaga pełnej świeżej reguły. Enter potwierdzenia odebrany podczas BUSY jest anulowany z komunikatem, bez przejścia do opisu i bez późniejszego wykonania. Zmiana wartości, otwarcie zakładki i odrzucona akcja powrotu nie są automatycznie ponawiane.
- [AD9C: pojedynczy Escape Zasad](tooltipy-escape-zasady-20261020.md) może zachować zamiar wyłącznie na dokończenie czystego przygotowania do300ms od tego klawisza. Dotyczy BUSY przed rozpoznaniem i podczas kontroli końcowej. Po świeżym READY wysyła jedną akcję; nowy klawisz, zmiana celu/modelu, fokus, pauza lub termin anulują zamiar. Odmowa requestu lub aktora jest końcowa. Escape przy aktywnym potwierdzeniu nadal tylko je anuluje. Stan próby NVDA podaje STATUS.
- Po błędzie Ustawień panelu Tab nadal prowadzi do Powrotu i działa Escape. Alt+T Zasad nie jest jeszcze przygotowane. Odrzucony lub spóźniony wynik nie staje się potwierdzeniem działania.

Rytm kontroli Zasad podczas krótkiego BUSY może być skrócony do10ms przez
pierwotne300ms jednej serii. Nie odnawia to zgody na przyjmowanie klawiszy
ani potwierdzenia. Po odmowie Entera warstwa może w tym samym obiegu
sprawdzić gotowość okna; odrzucony Enter nie jest ponawiany.

W osobnym oknie Zestawów przygotowano dokończenie nieukończonego odczytu
po BUSY, także przed obsłużeniem Escape lub Enter na Powrocie. Obowiązuje
pierwotny limit300ms, ten sam właściciel, źródło, pozycja i generacja pauzy.
Nowy klawisz zastępuje oczekujący odczyt; utrata fokusu lub źródła, pauza
i termin go anulują. Dopiero pełny świeży odczyt może wysłać jedno żądanie;
odmowa żądania albo natywnego przycisku nie jest ponawiana. Nie zmienia to
wyżej opisanej obsługi Escape samych Zasad. [Pomiar i ograniczenia](zasady-zestawy-powrot-20261020.md).

Przy otwieraniu Zestawów Enter na pozycji zapisu ma osobny etap sprawdzenia
gotowości. Chwilowy BUSY może dokończyć wyłącznie czysty odczyt przed pierwszym
żądaniem, do końca pierwotnych 300 ms. Dotyczy także aktualizacji głównego
okna Zasad. Zachowane nazwa pozycji i adresy nie są zgodą na działanie:
pełne bieżące źródło, kontrolka i jej aktywność nadal wymagają potwierdzenia.
Nowy klawisz anuluje oczekiwanie i pozostaje do obsłużenia; fokus, pauza,
zmiana modelu lub termin również je anulują. Po wysłaniu jednego żądania
albo odmowie akcji ten Enter nie jest ponawiany. [Kontrakt i sprawdzenia](zestawy-admission-20261020.md).

Ponowne świadome otwarcie Listy krajów usuwa stary filtr, odczytuje źródło
od nowa i ogłasza „Usunięto poprzedni filtr geograficzny”. Sam Tab między
obszarami lobby zachowuje gotowy filtr. Odmowa nie otwiera listy ponownie.

Źródła bieżącego przygotowania: [płaska lista, sortowanie i filtry](plaska-lista-krajow-20261018.md),
[aktywne ustawienia Zasad](zasady-aktywne-ustawienia-kontrakty-20261018.md),
[okno i granice zestawów](zasady-presety-kontrakty-20261018.md),
[pozostałe kontrolki lobby i granica Obserwatora](audyt-kontrolek-lobby-sp-i-zasad-20261018.md),
[pierwszy klawisz Zasad](zasady-gry-pierwszy-klawisz-busy-20261018.md).
Wcześniejsze etapy: [odczyt wszystkich zakładek i panelu](zasady-gry-wszystkie-zakladki-i-panel-20261015.md),
[odczyt i zmiana reguły](zasady-gry-odczyt-i-zmiana-20261014.md),
[lista/drzewo](lista-i-drzewo-krajow-20261003.md),
[geografia](drzewo-krajow-geografia-20261003.md), [wybór](wybor-kraju-z-drzewa-20261004.md),
[cztery obszary](mapa-cztery-obszary-20261004.md), [lazy nazwy](lazy-nazwy-lokalizacja-20261004.md),
[nazwy/grupy](odmowa-drzewa-nazwy-kontynentow-20261004.md),
[odmowa cache](odmowa-drzewa-po-wyborze-20261004.md), [powrót](powrot-z-mapy-menu-20261003.md),
[wspólne formaty](wspolna-weryfikacja-zawartosci-20261004.md).

## Mody i DLC — odczyt i edycja

- Cztery obszary Tab/Shift+Tab: Zestaw, DLC, Mody, Przyciski panelu; osobna pozycja każdego. Góra/Dół/Home/End czytają bieżący obszar.
- Enter nagłówka przełącza rzeczywiste rozwinięcie. Prawa rozwija, kolejna Prawa wybiera pierwszy wpis. Lewa z wpisu wraca do nagłówka, kolejna zwija. Brak akcji przy samym Tab lub zmianie pozycji.
- Pełna nazwa i stan włączone/wyłączone albo w/poza zestawem. Enter/Spacja na wpisie przełącza go; ACK wymaga świeżej zmiany stanu tego samego ID/klucza w tym samym zestawie. Przy modzie zmienia się typ/adres prezentacji między LocalMod i ModsPlaysetEntry. Disabled pozostaje odmową.
- Na polecenie użytkownika 6 października obszar Mody zawiera dwie listy pod wspólnym rozwinięciem: Wybrane mody, potem Dostępne mody. Wybrane w rzeczywistej kolejności wczytywania, z numerem miejsca; dostępne poza zestawem. Góra/Dół przechodzą między nagłówkami i wpisami obu list. Prawa na nagłówku listy wchodzi na jej pierwszy wpis; Lewa z wpisu wraca do nagłówka listy, następna do wspólnego nagłówka Mody. Enter/Spacja usuwa wybrany lub dodaje dostępny mod, po potwierdzeniu wybór podąża za nim do drugiej listy. Kolejność nie jest zmieniana samą nawigacją. Zmiana kolejności nie została jeszcze zlecona ani udostępniona.
- W Zestawie Home → Enter otwiera standardową listę Windows. End → Góra → Enter edytor nazwy nowego zestawu, Enter zapisuje pole, Escape anuluje edytor. End → Enter uruchamia Utwórz zestaw: osobna akcja, bez automatycznego tworzenia po zapisie pola. Nazwy pozostają prywatne.
- Przyciski panelu: Home → Enter uruchamia rzeczywisty Zapisz zestawy. Komunikat „Zapis zlecony grze” nie jest potwierdzeniem zapisu na dysku. Zapisz nie uruchamia Zastosuj. Osobnego ostrzeżenia gry nie zatwierdzać automatycznie.
- Na zlecenie6 października Zastosuj: Home → Dół w przyciskach panelu, Enter zapowiada zapis, możliwe pobranie modów i przeładowanie zasobów; drugi Enter w15s wykonuje akcję. Zmiana pozycji/obszaru, fokusu, pauzy, modelu lub draftu anuluje potwierdzenie. Nie ponawiać automatycznie. Wynik wymaga świeżego menu, końca ładowania i zgodnego aktywnego zestawu; samo wywołanie nie jest sukcesem. Oczekiwanie do180s. Rozpoznane ostrzeżenie ma odrębną listę i kontrolowane OK zgodnie z sekcją Mody i DLC powyżej; nierozpoznany wariant zwalnia wejście dla zwykłego Escape gry. [Zakres](mody-dlc-zastosuj-20261006.md), ocena NVDA w STATUS.
- Ostatni przycisk i Escape zamykają cały panel istniejącą zweryfikowaną drogą także z rozwiniętymi nagłówkami; ACK także świeże menu. Rozpoznać również rzeczywiste zamknięcie poza naszą warstwą. Nie zapisywać i nie stosować zmian przy zamknięciu.
- Na doprecyzowanie pytania6 października wdrożono8775: wcześniej potwierdzone nowe menu podczas Zastosuj jest dostępne odczytowo Góra/Dół/Home/End. Zapowiedź „Menu przejściowe. Oczekuję na zakończenie Zastosuj”; rzeczywisty komunikat zasobów tylko przy ACTIVE. Enter objaśnia oczekiwanie. Gotowe menu po zakończeniu ładowania przywraca zwykłą aktywację; zgodność składu zestawu jest sprawdzana osobno i jej odmowa ma własny komunikat. Użytkownik7 października potwierdził widok przejściowy w97A9; zakres końcowej próby i ograniczenia w STATUS.
- Użytkownik 6 października 2026 potwierdził w EB4A obszary, informacje o stanie, rozwijanie/zwijanie i wyjście do działającego menu. Nie powtarzać tej udanej próby bez nowej potrzeby; edycja i zapis nie były sprawdzane.
- W B281 użytkownik potwierdził utworzenie i wybór nowego zestawu oraz przełączanie DLC. W Core4C42/PID48796 potwierdził obie listy modów, dodawanie/usuwanie i odczyt kolejności wczytywania bez blokady nawigacji oraz komunikat Zapisz. Osobny odczyt pliku potwierdził utrwalenie nowego zestawu i zmienionego stanu DLC. Nie próbowano Zastosuj ani ponownego startu dla odtworzenia konfiguracji.

- CoreB540/PID39896: po jednym Zastosuj rdzeń potwierdził przeładowanie, zgodny aktywny zestaw i świeże menu. Użytkownik po późniejszym zakończeniu potwierdził odczyt menu strzałkami. Oczekiwanie na zasoby jest stanem przejściowym; nie ponawiać akcji podczas niego. Potwierdzenie rdzenia nastąpiło po138,407s, bez ustalenia udziału samego ładowania lub fokusu. Osobne ostrzeżenie i pobieranie modów nie były sprawdzane.

Źródła: [odczyt panelu](mody-dlc-odczyt-20261006.md), [edycja, pomiary i potwierdzona próba NVDA](mody-dlc-edycja-20261006.md), [Zastosuj i powrót menu](mody-dlc-zastosuj-20261006.md).


## Tester sprzętu DB67 — poprawka 12 listopada 2026

Zainstalowany CoreD72F przywraca komunikat i OK testera. Góra/Home wraca
do komunikatu, Dół/End wybiera OK, Enter na OK go aktywuje. W tym exact
wariancie (pusty wewnętrzny callback) nasz Escape aktywuje ten sam OK;
nie polega na natywnym Cancel. Po zaniku dialogu i świeżym menu: „Tester
zamknięty. Powrót do menu potwierdzony”. Ctrl+Shift+F12 nadal pauzuje
i zwalnia klawisze. [Kontrakt i granica odbioru](tester-db67-20261112.md).
Odczyt/binding potwierdzono sondą; odsłuch i aktywacja nowej DLL pozostają
do osobnej próby użytkownika.

Po zgłoszeniu odmowy OK: Core55BC poprawia warstwy zasłonięcia bez zmiany
klawiszy. Użytkownik potwierdził mowę D72F. Pozostała wyłącznie próba
zamknięcia nową DLL; nie trzeba powtarzać udanego odczytu komunikatu.

Później12 listopada użytkownik potwierdził zamknięcie testera w55BC,
bez określenia klawisza. [CoreBBFD](tworcy-odmowa-db67-20261112.md) poprawia
odmowę preflightu Twórców bez zmiany klawiszy: Enter na Twórcach, potem
Enter na Wstecz; oczekiwane „Twórcy otwarci” i „Powrót do menu potwierdzony”.
Skutek obu akcji wBBFD pozostaje do próby. Pełny dokument nadal poza portem.

## Twórcy i odczyty menu DB67 — Core2307

[Zakres i dowody](tworcy-menu-odczyt-db67-20261112.md), stan próby w STATUS.
Ten etap przywraca pełny dokument: Góra/Dół czytają wiersze, Home wraca
na początek, End wybiera Wstecz. Enter na Wstecz i osobny Escape korzystają
z tej samej istniejącej akcji; oczekiwane „Powrót do menu potwierdzony”.
Po otwarciu „Twórcy otwarci” wraz z pierwszym wierszem. Przyciski szybkości
przewijania pozostają wycofane. Odmowa nie publikuje zachowanego dokumentu.

Menu odczytuje też Kontynuuj ze stanem dostępności, publiczny status konta
i jego bieżące przyciski, Mody i DLC, wersję i sumę kontrolną. Dane konta
wyłącznie w prywatnej mowie NVDA. Enter na wersji/sumie kopiuje świeżą wartość,
z potwierdzeniem „Skopiowano do schowka”. Pozostałe natywne aktywacje menu
oprócz Twórców są nadal wyłączone; dotyczy to również Kontynuuj, profilu
oraz otwierania całego panelu Modów i DLC. Ich odczyt nie wykonuje działań.
Klawisze NVDA/systemu i Ctrl+Shift+F12 pozostają wolne. Odsłuch Core2307
i fizyczny Enter/Escape wymagają próby, nie dziedziczą odbioru C0DB.
