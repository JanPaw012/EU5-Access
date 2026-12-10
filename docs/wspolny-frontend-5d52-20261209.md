# Wspólne rozpoznawanie okien przed kampanią

9 grudnia 2026. Celem jest wspólna obsługa okien dostępnych przed
ładowaniem kampanii. Kolejne próbki służą sprawdzeniu reguł wyboru okna,
pochodzenia tekstu i rodzin kontrolek. Punktem odniesienia jest działający
[Core CDD7](wspolna-nawigacja-5d52-20261208.md).

## Wspólny odczyt korzeni i warstw

[Sonda powierzchni](../native/compat_5d52_frontend_surfaces.inc) sprawdza
obsadzone sloty korzeni 5D52, relacje rodzic–dziecko i kontekst. Odczytuje
bezpośrednie potomstwo warstw okien, dialogów narzędziowych, frontendu,
ładowania i potwierdzeń. Porównuje flagi i alpha przodków, dodatnie
wymiary oraz obecność obiektu na liście priorytetowej. Niepuste listy
konkurencyjne lub brak dopasowania wpisu do warstwy odbierają dowód
pojedynczego kandydata priorytetowego. Wynik nadal wymaga potwierdzenia
badanego stanu i zakresu odpowiedniego dla nawigacji.

Sonda przechodzi drzewo wybranych kandydatów tą samą regułą przycisków.
Odczytuje wyłącznie metadane. [Porównanie](../tools/Compare-EU5FrontendSurveys.py)
łączy identyfikatory nazw z katalogiem instalacji i śledzi zmiany
obiektów wyłącznie w obrębie jednej sesji. Tryb `--independent` podaje
wyniki osobnych sesji bez wnioskowania o przejściu między stanami.

## Wyniki na 5D52

- Dwie próbki runtime zawierają 21 i 23 wiersze z dwóch korzeni.
  Dają wskazówki o podłączeniu 15 nazw z 46 deklaracji kandydatów menu.
  Katalog zawiera powtórzone deklaracje. Osiągalność okien pozostaje
  osobnym pomiarem.
- W próbce z testerem trzy obiekty miały stan kandydata: tester,
  menu pod nim i `mainmenu_load_window`. Tylko tester należał do listy
  priorytetowej. W osobnej sesji menu i kontener ładowania nadal miały
  stan kandydata, a tylko menu miało dodatnie wymiary. Same flagi dałyby
  fałszywe wskazanie aktywnego okna.
- W menu kolektor znalazł 11 poddrzew według kształtu przycisku. CDD7 ma
  potwierdzone dziewięć zwykłych publicznych pozycji oraz osobne odczyty
  dodatkowych pozycji. Dwa dodatkowe obiekty wymagają ustalenia źródła
  podpisu i stanu. [Wynik porównania](../build/reports/frontend-surface-survey-5d52-20261209.json).

## Wspólna reguła dla przycisków złożonych

[Kolektor](../native/public_button_scan.h) rozpoznaje także zewnętrzny
przycisk z jednym Textboxem oraz wewnętrznym przyciskiem bez podpisu.
Wymaga bezpośredniego powiązania z Textboxem i zwraca jedną pozycję.
[Sprawdzenie offline](../tools/Test-EU5PublicButtonScan.ps1) na archiwalnym
drzewie Twórców, testerze i dwóch grupach menu dało 250 kontroli PASS.
Archiwum Twórców dowodzi kształtu poddrzewa, a wskaźnik podpisu był
odtworzony w fixture. Po otwarciu Twórców w aktualnym EXE sonda znalazła
jedną pozycję złożoną ze zgodnym obiektem i rzeczywistym źródłem podpisu.
[Pomiar](tworcy-aktywacja-5d52-20261202.md#otwarcie-i-powrót-myszą--9-grudnia).

## Nagłówek i zakładki w oknach nad menu

Ustawienia i Osiągnięcia mają dodatnie wymiary, leżą w `windows_layer`
i pozostawiają menu w `_layer_`. Obie deklaracje rozwijają
`window_header_alt` oraz `header_main_tabs`. Próbka Ustawień zawiera
73 węzły nagłówka i paska zakładek. Próbka Osiągnięć ma 28.
[Zestawienie warstw](../build/reports/frontend-overlays-comparison-5d52-20261209.json).

[Wspólny czytnik](../native/compat_5d52_overlay_chrome.inc) zaczyna od
jednego okna z dodatnimi wymiarami nad podłączonym, widocznym menu.
Odrzuca priorytetową lub konkurencyjną powierzchnię. Wchodzi w dwie
potwierdzone gałęzie wspólnego szablonu. W zakładce wybiera Textbox
z widocznego wnętrza przycisku. Dopuszcza przycisk bezpośrednio w pasku
oraz wariant w pojedynczym HBoxie. Tekst sprawdza ponownie z relacjami
i stanem w ograniczonym odczycie RDS. Wyjątki w bieżącym profilu
dotyczą publicznych deklaracji, polskich tytułów i oczekiwanej liczby
widocznych zakładek. Ciało okna pozostaje poza zasięgiem czytnika.

Zainstalowany 9 grudnia Core 2706 wykorzystuje ten odczyt dla Home,
End i strzałek. Zmiana pozycji przegląda podpisy. Otwarcia, zamknięcia,
zmiany zakładki i treść stron pozostają osobnymi zadaniami.
Budowa dała 69 kontroli Core i 42 czytnika menu z `-Werror`.
Start potwierdził obecność Core i klienta NVDA. Użytkownik potwierdził
odsłuch „Ustawienia”, „Grafika” i „Dźwięk” po Home, strzałce w dół
i End. W Osiągnięciach te same klawisze odczytały „Osiągnięcia”,
„Pokaż wszystkie osiągnięcia” i „Pokaż zdobyte osiągnięcia”.
[Budowa](../build/reports/core-5d52-overlay-navigation-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-overlay-navigation-install-20261209.json) ·
[Start](../build/reports/core-5d52-overlay-navigation-start-20261209.json).

Sonda w tej samej sesji potwierdziła siedem zakładek Ustawień i dwie
zakładki Osiągnięć. W osobnej próbce opóźniony tester sprzętu zasłonił
Osiągnięcia. Wykryto kandydata priorytetowego i odczytano zero zakładek.
Po zamknięciu testera i odsłonięciu okna sonda ponownie odczytała obie.
Sondy zapisują liczniki i metadane. [Ustawienia](../build/reports/frontend-overlay-2706-settings-open-20261209.json) ·
[Osiągnięcia pod testerem](../build/reports/frontend-overlay-2706-achievements-open-20261209.json) ·
[Osiągnięcia po zamknięciu testera](../build/reports/frontend-overlay-2706-achievements-uncovered-20261209.json).

## Ekran zastępujący menu

W tej samej sesji mysz otworzyła „Wczytaj grę” i widok rekomendowanych
krajów oraz potwierdziła powroty przyciskami „Wstecz”. Nie wybrano
zapisu ani kraju. Na 5D52 jedyną dodatnią prezentację w `_layer_`
przejmuje odpowiednio `mainmenu_load` lub `mainmenu_single_player`.
W obu pomiarach `mainmenu_load_window` w `windows_layer` ma zerowe
wymiary. [Wczytaj grę](../build/reports/frontend-overlay-2706-load-screen-20261209.json) ·
[Rekomendacje](../build/reports/frontend-overlay-2706-recommended-20261209.json).

Powitanie po „Nowa gra” jest zagnieżdżone. Próbka warstw nadal pokazuje
`mainmenu_panel` jako jedyną dodatnią prezentację i sygnalizuje
konkurencyjne wejście. Obserwacja po otwarciu oraz kliknięciu rzeczywistego
„Zamknij” potwierdziła pojawienie się i zniknięcie powitania w obrębie
menu. Zagnieżdżone okno wymaga weryfikacji poddrzewa. Wczytywanie
i rekomendacje posłużyły do próby jednej reguły odczytu widoków
zastępujących menu. [Powitanie](../build/reports/frontend-overlay-2706-new-game-20261209.json) ·
[Wcześniejszy kontrakt Nowej gry](nowa-gra-20261003.md#powitanie).

## Treść i osobne obszary nawigacji w Core 712B

9 grudnia jeden [czytnik treści](../native/compat_5d52_frontend_content.inc)
zebrał pozycje z czterech powierzchni. Profil 5D52 wiąże publiczne źródła
z określoną rodziną widżetów. Przy strzałce czytnik odtwarza listę
kotwic z wąskich kontenerów i pobiera tekst wybranej pozycji. Odczyt
powtarza zależności w RDS i potwierdza tę samą odsłoniętą powierzchnię
tuż przed mową. Niejednoznaczność źródła daje odmowę.

- **Ustawienia.** Tab i Shift+Tab przełączają zakładki, opcje aktywnej
  strony i dwa przyciski panelu. Obszary zachowują pozycję w obrębie
  tej samej listy. W opcjach czytane są nagłówki grup i podpisy
  `setting_title`. W znanych wariantach listy rozwijanej i suwaka
  dochodzi tekst wartości wyświetlanej przez grę. Pozostałe wartości
  wymagają własnego kontraktu źródła. Przełączanie zakładek i akcje
  przycisków pozostają poza tym etapem.
- **Osiągnięcia.** Tab i Shift+Tab przechodzą między zakładkami a treścią.
  Treść obejmuje nagłówki grup, liczniki i podpisy z opisami w rozwiniętych
  grupach aktualnego filtra. Zmiana filtra przez grę zmienia źródłową listę.
- **Wczytaj grę.** Wspólny wybór sprawdza widoczną prezentację, ukryte
  menu i brak konkurencji. Odczyt obejmuje nagłówek, liczbę grup w
  rzeczywistym kontenerze listy i podpis „Wstecz”. Nie pobiera nazw
  zapisów.
- **Rekomendowane kraje.** Ten sam wybór zastępczej powierzchni umożliwia
  odczyt nagłówka, sześciu nazw wraz ze stylami gry i podpisu „Wstecz”.
  Pozycje są odczytowe.

Góra, dół, Home i End poruszają się w bieżącym obszarze lub w liście
ekranu zastępczego. Ctrl+Shift+F12 pozostaje pauzą fizycznej nawigacji.
Wąskie wiązania odczytu obejmują tytuły i wartości publicznych
kontrolek. Pola edycji i profil sterowania pozostają poza nimi.

Sonda w sesji z 2706 ustaliła 42 pozycje opcji Grafiki, 19 opcji
Dźwięku, 92 pozycje wszystkich osiągnięć w zmierzonym stanie
rozwinięcia oraz pięć nagłówków po wybraniu filtra zdobytych.
Potwierdziła dwa podpisy stopki i przykładową wartość na każdej
z obu stron Ustawień. Wczytywanie dało trzy pozycje, rekomendacje
osiem. Sonda sprawdzała tekst reprezentatywnych pozycji, a raporty
zawierają liczniki i metadane. [Grafika](../build/compat-5d52-reader/20261209-001656-3177415.json) ·
[Dźwięk](../build/reports/frontend-content-read-audio-values-20261209.json) ·
[Wszystkie osiągnięcia](../build/reports/frontend-content-read-achievements-20261209.json) ·
[Filtr zdobytych](../build/reports/frontend-content-read-achievements-filtered-20261209.json) ·
[Wczytywanie](../build/reports/frontend-content-read-load-20261209.json) ·
[Rekomendacje](../build/compat-5d52-reader/20261209-001412-4373862.json).

Budowa 712B przeszła 81 kontroli rdzenia i 42 czytnika menu z `-Werror`.
Instalator sprawdził zamknięcie gry, EXE, cztery własne pliki i zachował
kopię 2706. Start potwierdził obecność nowego Core i klienta NVDA.
[Budowa](../build/reports/core-5d52-frontend-content-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-frontend-content-install-20261209.json) ·
[Start](../build/reports/core-5d52-frontend-content-start-20261209.json).

## Stan pól wyboru, karty i zamknięcie Ustawień

Użytkownik potwierdził odczyt treści Ustawień w 712B. Zgłosił brak
stanu pól wyboru, przełączania kart i zamknięcia. 9 grudnia Core 4451
dodał trzy związane mechanizmy.

- Stan checkboxa pochodzi z bieżącego pola `+930` w rozpoznanej klasie
  `CPdxGuiCheckButton` i jest odczytywany z powtórzeniem RDS. Celowana
  Ghidra i instrukcje potwierdziły użycie tego pola przy publikowaniu
  i zmianie wartości. Próbka Grafiki i obserwacja ekranu potwierdziły
  stan zaznaczony i niezaznaczony. [Pola i model](../build/compat-5d52-reader/20261209-004423-7511663.json) ·
  [Ghidra](../build/reports/compat-ghidra-compat-5d52-20261209-003925-143a6722f4ae40c8b61e56bb3bb8c784.json).
- Enter na nazwie karty korzysta z jej rzeczywistego przycisku.
  Wyrażenie ma odbiorcę typu 1598 i potwierdzony wrapper. Wiązanie
  sprawdza właściciela siedmiu kart, unikalną wybraną kartę i niezależny
  stan jej modelu po akcji. Mysz zmieniła aktywną kartę z Grafiki
  na Dźwięk w tej samej sesji. [Próba wiązań](../build/compat-5d52-reader/20261209-004701-7332981.json).
- W obszarze przycisków End wskazuje „Zamknij panel” przy czystym stanie
  i Enter wywołuje rzeczywisty krzyżyk. Odczyt wymaga podpisu „Zamknij”
  oraz wyłączonego „Odrzuć”. Użycie myszy w tym stanie potwierdziło
  powrót do menu bez pojawienia się okna potwierdzenia. W DLL ACK
  sprawdza ukrycie tego samego panelu i powrót rozpoznanego menu.

Obie akcje korzystają z istniejącego aktora na właściwym HWND,
z pełnym zdarzeniem naciśnięcia i zwolnienia, kontrolą fokusu,
bieżącego źródła i trafienia gry. Sonda potwierdziła odbiorców
oraz strukturę zadań. Próba fizyczna i wysłuchanie komunikatów
pozostają osobnym pomiarem. Budowa dała 87 kontroli Core i 42 menu
z `-Werror`. Instalator zachował kopię 712B.
[Budowa](../build/reports/core-5d52-settings-keys-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-settings-keys-install-20261209.json) ·
[Start](../build/reports/core-5d52-settings-keys-start-20261209.json).

Użytkownik potwierdził stan „Synchronizacja pionowa”. W tej próbie
obie akcje Enter wygasły przed naciśnięciem przycisku. Komunikat
`target_changed` ukrywał odmowę wspólnego preflightu, który dopuszczał
tylko dwa identyfikatory Twórców. Po dopuszczeniu dokładnych operacji
Ustawień sonda rozróżniła materiał karty `CPdxGuiGfxTypeTogglePushButton`,
używający tej samej potwierdzonej metody trafienia i pola maski,
oraz obserwatora krzyżyka `CWwiseEventDescription`. Przyjęto ich
dokładne tożsamości w 5D52. Pozostałe warunki fokusu, materiału,
maski i natywnego trafienia obowiązują przed zdarzeniem.
[Diagnoza](../build/compat-5d52-reader/20261209-005443-9844055.json) ·
[Ponowny pomiar](../build/compat-5d52-reader/20261209-005606-7173503.json).

Poprawiony Core 80E3 przeszedł 87 kontroli Core i 42 menu. Instalator
zachował kopię 4451. Jednorazowy start wczytał nowy Core i klienta NVDA.
[Budowa](../build/reports/core-5d52-settings-keys-fix-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-settings-keys-fix-install-20261209.json) ·
[Start](../build/reports/core-5d52-settings-keys-fix-start-20261209.json).

W 80E3 użytkownik zamknął Ustawienia Enterem. Core zapisał fazę
zwolnienia przycisku i ACK GUI. Enter na Dźwięku zatrzymał się przed
naciśnięciem na kontroli trafienia. Odczytowa rekonstrukcja punktu
odtworzyła odmowę na `CPdxGuiScrollBar` w obrębie zakładek. Dokładna
tabela wirtualna 5D52 używa tej samej metody sprawdzania trafienia co
inne mierzone widżety geometryczne. Po dodaniu klasy wspólna sonda
potwierdziła tę samą trasę odczytu. Nadal obowiązuje natywne sprawdzenie
rzeczywistego trafionego elementu na HWND.
[Dwa wyniki fizyczne](../build/reports/settings-keys-80e3-physical-20261209.json) ·
[Odmowa sondy](../build/compat-5d52-reader/20261209-010119-6458408.json) ·
[Ponowny pomiar](../build/compat-5d52-reader/20261209-010151-4317620.json).

Core 2776 przeszedł 88 kontroli Core i 42 menu. Kopia 80E3 jest
dostępna do wycofania.
[Budowa](../build/reports/core-5d52-settings-point-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-settings-point-install-20261209.json).

## Próbna edycja i akcje frontendu

Core 8569 na 5D52 korzysta ze wspólnego aktora HWND. Rozpoznana pozycja,
aktualny odbiorca, stan, przodkowie, fokus i wynik natywnego trafienia
mają osobne bramki. Enter na akcjach zapisu oraz odrzucenia wymaga
drugiego Entera na tym samym celu w ciągu 15 sekund. Zmiana pozycji,
okna, fokusu lub pauzy unieważnia to potwierdzenie.

- Pole wyboru. Fabryka `8F408E0` przypina jeden callback do wektora `+308`.
  Rejestrator `A13F90` zapisuje odbiorcę w rekordzie i domknięciu.
  Akcja `8F40890` odwraca stan widżetu i przekazuje zdarzenie 1 do modelu
  `CPdxBoolSetting`. Spacja korzysta z pełnego naciśnięcia i zwolnienia.
  Nowy stan wymaga zgodności widżetu `+930` i wartości oczekującej modelu
  `+100/+108` dla tego samego pola.
- Stopka zmienionych Ustawień. „Odrzuć” używa zarządzanego callbacka
  `8F375D0`, a „Zapisz” pojedynczego callbacka zdarzenia `8F37BC0`.
  Odrzucenie oznacza widoczny ten sam panel i jego czystą stopkę. Zapis
  wymaga powrotu do menu i nowszego znacznika zapisu `pdx_settings.json`.
  Core pobiera wyłącznie atrybuty pliku. Zawartość ustawień i zapis
  konkretnej wartości pozostają do sprawdzenia podczas odbioru.
- Osiągnięcia. Dwa filtry mają wyrażenia `9C5B560` i `9C5B5E0`.
  Stan 0 lub 2 pochodzi z modelu `+80`, a skutek wymaga świeżej listy
  przypisanej do tego samego okna. „Zamknij panel” jest ostatnią
  pozycją treści i korzysta z wyrażenia `9C5BFB0`.
- Widoki zastępujące menu. Enter na „Wstecz” sprawdza wyrażenie i typ
  odbiorcy właściwego rzeczywistemu widokowi. Są to kolejno `6B18A10`
  dla wczytywania oraz `6B28860` dla rekomendacji. Powrót wymaga
  menu głównego jako jedynego widocznego celu w sprawdzanych warstwach.

Wyniki 9 grudnia obejmują statykę i lokalne fixture, 102 kontrole Core
oraz 42 menu. Klawiatura, bramki i odsłuch działania nowych kontrolek są
do sprawdzenia w EU5. Suwaki, listy rozwijane, rozwijanie grup osiągnięć,
kontrolki listy zapisów i wybór rekomendowanego kraju nadal wymagają
wiązań. Kwarantanna przypisań i profilu sterowania obowiązuje.

[Budowa 8569](../build/reports/core-5d52-settings-edit-build-20261209.json) ·
[Ghidra, pole wyboru](../build/reports/compat-ghidra-compat-5d52-20261209-012242-5947016650414462b96b05fed7ccdb0c.json) ·
[Ghidra, wyrażenia stopki](../build/reports/compat-ghidra-compat-5d52-20261209-011329-27ed2c1530124b9782dbb06af9c534d8.json) ·
[Ghidra, zapis i odrzucenie](../build/reports/compat-ghidra-compat-5d52-20261209-011653-935bec5d42ba47959782b1e7e3908749.json).

## Wspólny kolektor i edycja wartości

Core ECD7 buduje listę z aktywnego drzewa widżetów. Wspólne
przejście sprawdza właściciela, odwrotne łącza dzieci, widoczność,
duplikaty i budżet. Reguły rozpoznają grupę opcji, rozwijaną grupę,
listę zapisów, kartę kraju i rzeczywisty przycisk Wstecz. Wewnętrzne
pozycje szablonu służą rozpoznaniu powtarzalnego złożonego widżetu.
Granice dopuszczonych powierzchni chronią prywatne treści. Po odbudowie
listy pozycja zachowuje tożsamość widżetu, jeżeli nadal jest dostępny.

- Ustawienia. Lewa/Prawa wybierają sąsiednią wartość zwykłego
  suwaka float lub standardowego selektora. Aktor weryfikuje tożsamość
  widżetu, jego powiązanie z modelem, zakres, fokus i trafienie w
  odpowiednią kontrolkę. Natywne metody `9CBFA0` i `C53550`
  otrzymują zdarzenie 1 jak w wiązaniach gry. Potwierdzenie wymaga
  żądanej wartości w modelu i widżecie. Spacja dla checkboxa używa
  znacznika typu bool `ECF1238`. `ED3F6B8` oznacza pusty wariant.
- Osiągnięcia. Enter na grupie korzysta z jej callbacka
  `9C5B010`. Kolektor odświeża potomków, a aktor potwierdza świeży
  stan zwinięcia. Filtry i zamknięcie korzystają z wcześniejszych akcji.
- Wczytaj grę. Enter na wieloelementowej grupie sprawdza
  `PlaythroughItem.Select` `7C0D4F0`, stan modelu `+8C` i widoczną
  listę potomków. Filtr wersji sprawdza `6B193B0` i zmianę pola
  `+89`. Odczyt używa numerów widocznych wierszy. Rzeczywiste ładowanie
  i usuwanie zapisu to osobne działania poza zakresem próby.
- Rekomendowane kraje. Enter na karcie dopuszcza
  `SelectScenario(Scenario.Self)` `6B27B10` po dopasowaniu obu
  modeli. Potwierdzenie sprawdza pole wyboru `+70` i wskaźnik
  scenariusza `+78`. Rozpoczęcie kampanii ma osobne działanie.

Lokalne kontrole obejmują 111 przypadków Core i 42 czytnika menu.
Fixture kolektora przestawia grupę pod dodatkowy kontener i sprawdza
pominięcie obcego podpisu. Nowe wiązania wymagają wspólnej próby
EU5 i NVDA, także na niepustej liście zapisów. Suwaki innych typów
i specjalne selektory wymagają własnego kontraktu klasy.

[Budowa ECD7](../build/reports/core-5d52-unified-frontend-build-20261209.json) ·
[Kolektor widżetów](../native/compat_5d52_widget_content.inc) ·
[Wiązania wspólnych akcji](../native/compat_5d52_widget_actions.inc) ·
[Ghidra, modele i powiązania](../build/reports/compat-ghidra-compat-5d52-20261209-014341-690bd738a85e4262970ff177343a9aca.json) ·
[Ghidra, zmiana wartości i trafienie](../build/reports/compat-ghidra-compat-5d52-20261209-020317-58f580f3aab54b88bd8ebf1a3814782b.json).

Core ECD7 zainstalowano 9 grudnia po sprawdzeniu zamkniętej gry,
EXE 5D52 i czterech własnych plików. Zachowano kopię Core 2776 i
poprzedni manifest. Porównano sumę zainstalowanej DLL z raportem
budowy. EU5 jest zamknięta, a próba NVDA pozostaje do wykonania.
[Raport instalacji i ścieżka kopii](../build/reports/core-5d52-unified-frontend-install-20261209.json).

## Poprawka menu i Twórców

W sesji ECD7 sonda potwierdziła dokument i widok Twórców przy ukrytym
`mainmenu_panel`. Core wcześniej traktował ukrycie panelu jako
wystarczający powód, by zakończyć rozpoznawanie na ścieżce widoków
zastępujących menu. Ponieważ Twórcy mają własny kontrakt, ta ścieżka
pomijała odczyt dokumentu i nie udostępniała Wstecz. Po przywróceniu menu
rzeczywistym przyciskiem Wstecz sonda odczytała ponownie powiązania
widocznych elementów.

Core 0A1C wznawia zwykłe rozpoznawanie, gdy ukryte menu nie prowadzi
do znanego widoku zastępczego. Obie części Twórców dopuszczają ich
odczyt mimo ukrytego menu. Odczyt menu wykorzystuje odczytane w tym
samym przebiegu podpisy, także gdy dodatkowe wiązanie celu akcji
odmawia. Przycisk otwierający panel nadal wymaga dokładnego celu.

W próbie 5D52 zaobserwowano trzy publiczne akcje menu z odbiorcą 983.
`6B1C4C0` otwiera Ustawienia, `6B1C560` Osiągnięcia, a
`6B1CCB0` Wczytaj grę. Core sprawdza klasę odbiorcy, akcję
natywną, aktualny fokus i trafienie. Potwierdzenie wymaga świeżego
rozpoznania właściwego okna lub listy. „Nowa gra” ma dwie deklaracje
akcji i odrębne wiązanie; ta zmiana jej nie podłącza.

Kompilacja z `-Werror` dała 121 kontroli Core i 42 menu. Core 0A1C
zainstalowano na 5D52 po zwykłym zamknięciu gry, z kopią ECD7.
W próbie NVDA użytkownik potwierdził odczyt i zamknięcie Twórców oraz
otwarcie, odczyt i przełączanie zakładek Ustawień. Zgłosił brak zmian
wartości oraz niedostępne przyciski stopki Ustawień.
[Pomiar ukrycia menu](../build/compat-5d52-reader/20261209-021820-6573267.json) ·
[Wiązania menu](../build/compat-5d52-reader/20261209-021947-5169978.json) ·
[Budowa](../build/reports/core-5d52-menu-repair-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-menu-repair-install-20261209.json).

## Poprawka odczytu i edycji Ustawień

- Etykieta `Button` pochodzi z własnego, widocznego `Textbox` z tekstem
  zastosowanym w widżecie. Wewnętrzny wskaźnik może wskazywać pustą
  etykietę. Kolektor zapisuje przycisk osobno od źródła tekstu.
  Pozycja „Zamknij” czystej stopki uruchamia potwierdzony krzyżyk.
- W sesji 27616 pola wyboru Grafiki miały dwa rekordy `+308` o kroku
  `0x48`. Thunk `5BB5050` pierwszego rekordu kieruje do metody `5B2FD70`
  tego samego pola. Metoda wraca przed zmianą stanu, gdy `+931=0`.
  Dopiero drugi rekord z `8F40890` i odbiorcą `CPdxBoolSetting` wylicza
  zmianę w modelu. Pełne zdarzenie gry wymaga zgodności obu powiązań.
- `DropdownHit` `5C1DF40` przy `+320=0` wywołuje zwykły prostokątny
  test dla własnego panelu `CD3DBB8` z `+318`. Walidacja sprawdza
  klasę, metodę, pochodzenie i geometrię poddrzewa. Świeże natywne
  trafienie pozostaje warunkiem zmiany wartości. Do list z metodą
  `C53550` dopuszczono dwa zaobserwowane typy odbiorców z tym samym
  układem opcji. Typ z innym setterem nadal wymaga własnego kontraktu.

Sonda Grafiki potwierdziła podpisy obu przycisków stopki, wiązanie
zamknięcia oraz ścieżki do pola wyboru, listy i suwaka. Sonda wykonuje
odczyt i sprawdza, czy da się bezpiecznie wywołać test trafienia. Wynik
akcji i odczyt NVDA wymagają próby klawiaturą. Core 0AA6 przeszedł 122
lokalne kontrole i 42 kontrole menu, a poprzedni Core 0A1C zachowano w kopii.

[Sonda Grafiki](../build/compat-5d52-reader/20261209-024202-2645504.json) ·
[Ghidra, pole wyboru i selektor](../build/reports/compat-ghidra-compat-5d52-20261209-023645-4def2f3a7845450693864cb1e53dba95.json) ·
[Budowa](../build/reports/core-5d52-settings-repair-build-20261209.json) ·
[Instalacja](../build/reports/core-5d52-settings-repair-install-20261209.json).
