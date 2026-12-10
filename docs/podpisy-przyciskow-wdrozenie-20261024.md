# Publiczny podpis przycisku: menu i Twórcy

24 października2026; stan uzupełniony28 października. Raport właścicielski wdrożenia zaakceptowanego planu:
dziewięć prostych przycisków menu (ID1–9) i zewnętrzny Wstecz Twórców.
Kontynuuj/ID0 zachowuje osobny dotychczasowy wariant. Stan instalacji i odbioru
podaje [STATUS](../STATUS.md). Plan zakończony: Core BE00 zainstalowany;
użytkownik potwierdził menu i Twórców, odczyt NVDA, Home/End, Wstecz
oraz Escape. Pomiary bazowe dotyczą poprzedniego Core542F;
końcowy odbiór użytkownika jest opisany osobno.

## Źródła i kontrakt

Punkty wyjścia: [próba dziesięciu przycisków](proba-ck3-menu-dziesiec-20261024.md),
[setter i dedykowane dziecko](proba-ck3-menu-offline-20261024.md#przekazanie-podpisu-przycisku-do-dziecka),
[lokalizacja](menu-lokalizacja-podpisu-20261024.md) i [Twórcy](odczyt-tworcy-20261002.md).
Metoda pracy: [deklaracja i porównanie GUI](metoda-kontraktow.md).

Zależności K-EXE/K-GUI/K-TEXT; K-LOCALE wyjaśnia zastosowany tekst,
nie wprowadza cache tłumaczeń. K-ACTION/K-HWND nadal wymagane przez
odbiorców aktywujących menu/Wstecz. K-TOOLTIP i powroty innych okien
zachowują własne warunki, mimo wspólnego read_menu.

Zakres odczytu: zatwierdzony przycisk VT631BF20, jego +908 wskazuje
Textbox VT630BC60, wzajemne członkostwo rodzic/dziecko i wspólny kontekst,
zachowany łańcuch do właściciela. Menu ma jedno bezpośrednie dziecko;
Wstecz Twórców dwa: wewnętrzny back_button i Textbox. Wewnętrzny przycisk
ma +908=0. Kolejność ról Twórców nie wynika bezwarunkowo z rozwiniętego GUI.

Podpis pochodzi z zastosowanego PdxString Textbox+3C8. Nie wywołujemy
kompilatora lokalizacji, settera ani fabryki. Pamięć gry jest pożyczona;
czytnik kopiuje do własnego ograniczonego bufora, nigdy jej nie zwalnia.
Nie dotyczy to prywatnych edytorów ani dowolnego potomka przycisku.
Wspólny binder dowodzi tożsamości, a nie widoczności lub aktywności.

## Pomiar bazowy przy 542F — próba61

Świeżo sprawdzona instalacja Steam EU5, wersja pliku1.0, build24187685,
EXE SHA256 C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF.
Manifest czterech własnych plików zgodny. Po jednorazowej zgodzie startowej
uruchomiono obecną DLL542F: PID41764, creation134372814339826505.
[Potwierdzenie załadowania](../build/reports/public-caption-baseline-start-20261024-61.json).
Nie wykonano instalacji ani akcji gry przez sondę.

[Sonda](../native/public_button_caption_probe.c) została zbudowana przed zmianą
kodu produkcyjnego; [manifest kompilacji](../build/reports/public-caption-probe-build-20261024.json)
zachowuje hash binarki i źródeł. Odczyt ograniczony do15s/96MiB/3mln RPM,
bez pełnego skanu pamięci, hooka, inputu, native calls i eksportu payloadów.
Uruchomienie poprzez [wrapper](../tools/Read-EU5PublicCaption.ps1) sprawdza
PID/creation, EXE, manifest własnych plików i hash sondy.

| Próbka | Wynik | Koszt całej sondy |
| --- | --- | --- |
| [Menu](../build/reports/public-caption-menu-41764-134372814339826505-20261024.txt) | 9/9 +908 zgodne z wcześniej rozpoznanym Textbox; direct child1, wspólny kontekst, dwie zgodne próbki. | 109ms,6073 odczyty,109350B |
| [Twórcy otwarci](../build/reports/public-caption-credits-open-41764-134372814339826505-20261024.txt) | Zewnętrzny +908 zgodny, dzieci2; wewnętrzny +908=0; view6020, visible_snapshot1. | 109ms,7390 odczytów,148604B |
| [Twórcy zamknięci](../build/reports/public-caption-credits-closed-41764-134372814339826505-20261024.txt) | Te same view/button/inner/text, view6038, visible_snapshot0. Tekst zachowany pomimo zamknięcia. | 110ms,7386 odczytów,148076B |

Wszystkie przebiegi zakończyły się końcową kontrolą korzeni i żywotności
tej samej sesji. Użytkownik potwierdził gotowe menu, otwarcie Twórców i powrót
Escape; to próba bazowej wersji, nie odbiór nowej implementacji.
Czasy obejmują odkrywanie kontekstu i kontrole sondy; nie są benchmarkiem
samego bindera ani dowodem przyspieszenia DLL.

Po pomiarach użytkownik potwierdził zwykłe zamknięcie gry. Gra nie jest
potrzebna do przygotowania i testów offline. Wynik późniejszej instalacji
oraz pozostały zakres odbioru nowego Core opisano niżej.

## Wspólne narzędzie offline

[Inspect-EU5GuiContract.py](../tools/Inspect-EU5GuiContract.py) przyjmuje jawne
`--game-root`, `--sample`, `--profile menu|credits` i `--output`.
Opcjonalne `--caption-evidence` dla Twórców wskazuje osobny historyczny odczyt
podpisu; nie skleja sesji w jeden pomiar. Wspólne funkcje są w
[eu5_gui_contracts.py](../tools/eu5_gui_contracts.py). Kod0 oznacza zakończoną
analizę z opisanymi ograniczeniami, kod2 odmowę lub różnice.

[Menu](../build/reports/gui-contract-menu-20261024.json):10/10 zewnętrznych
przycisków,9/9 prostych poddrzew,9/9 podpisów. Kontynuuj pozostaje niepełny.
[Twórcy](../build/reports/gui-contract-credits-20261024.json): jawny wariant
trzech widgetów zgodny3/3. Surowe rozwinięcie ma dzieci Textbox/button,
a archiwum button/Textbox: koszt3 i2 optymalne przypisania. Raport zachowuje
tę różnicę, zanim zastosuje wąski wariant ról. Osobna fabryka podpisu jest
możliwym wyjaśnieniem kolejności tworzenia, nie zmierzonym jej przebiegiem.

Scene-tree nie zawiera tekstu tego podpisu Twórców:0 dopasowanych,1 brak danych.
Osobny historyczny odczyt PID5640 jest zgodny z CREDITS_BACK; nie daje nowego
dowodu stanu lub +908. Ten ostatni pochodzi dopiero z próby61 powyżej.

[Testy narzędzia](../build/reports/gui-contract-offline-tests-20261024.json):11/11 PASS.
Obejmują parser/using/nadpisanie, brak definicji, nieznaną klasę, powtórzenia,
limity i niejednoznaczność, pochodzenie próbek, prywatność oraz jawną różnicę
kolejności Twórców. Sandbox zablokował pliki TEMP pięciu fixtures;
ten sam test dokończono po zgodzie poza sandboxem. Narzędzie nie uruchamia
gry ani nie czyta procesu. Czasy menu0,647s i Twórcy0,561s są punktem
odniesienia tych przebiegów offline, nie porównaniem szybkości z poprzednią metodą.

## Implementacja i sprawdzenia

[public_button_caption.inc](../native/public_button_caption.inc) udostępnia
wspólne wiązanie i odczyt dla dwóch adapterów. Wynik zachowuje przycisk,
Textbox, właściciela, kontekst i łańcuch rodziców. Sprawdza +908, dokładne
typy, wzajemne członkostwo i tożsamość przed i po dwóch odczytach tekstu.
Korzysta z istniejącego dekodera PdxString, sprawdza UTF-8 i limit63 jednostek
UTF-16. Odmowy mają osobne kategorie; błąd zeruje wynik zamiast publikować
częściowy bufor. Porównanie wiązań obejmuje pola i użyty łańcuch, bez paddingu
struktur C. Nie ma wyboru pierwszego napotkanego Textbox.

Adapter menu w [eu5access_inprocess.c](../native/eu5access_inprocess.c)
wiąże nazwane ID1–9 w tym samym mainmenu_panel. Anonimowe Osiągnięcia
wymagają dokładnej dolnej grupy czterech przycisków. Każdy prosty przycisk
ma dokładnie jedno dziecko podpisu. Wymagane pozostają ID1,7,9;
brak pozycji opcjonalnej nie wymusza kompletu dziesięciu. Kontynuuj zachowuje
dotychczasowy wariant. `read_menu()` zachowuje interfejs, ID, kolejność
i dotychczasowe bramki stanu; teksty zatwierdza dopiero po pełnym odczycie.

Adapter [credits_back.inc](../native/credits_back.inc) wymaga zewnętrznego
przycisku, wewnętrznego back_button bez własnego +908 i właściwego Textbox.
Rzeczywisty podpis służy prezentacji, żądaniu aktywacji i sprawdzeniu przed
zdarzeniem. Zmiana tekstu lub tożsamości unieważnia żądanie. Zachowano
kontrole stanu, modalności, fokusu, pickera, wątku i potwierdzenie powrotu.
Dokument Twórców jest osobnym czytnikiem; przyciski przewijania nie wracają
do nawigacji. Odmiana językowa podpisu w fixtures nie dowodzi obsługi całego
EU5 w innym języku.

Nawigacja odczytuje zachowane i ponownie sprawdzane obiekty; nie dodano
pełnego skanowania drzewa przy strzałce, lokalizatora ani cache tłumaczeń.
Parser i dopasowanie kosztowe pozostają narzędziami offline. Atrybucja
guimap/CK3 Access autorstwa aradix85 i licencja MIT są zachowane w module
narzędzia wraz z kontrolą pochodzenia przejętego podzbioru.

[Budowa i wyniki](../build/reports/public-captions-artifact-BE0049835C46-20261024.json)
z24 października: Zig0.14.1, Core z `-Wall -Wextra -Werror`,4259 sprawdzeń PASS:

| Zestaw | Sprawdzenia |
| --- | ---: |
| Publiczny podpis | 43 |
| Nawigacja, w tym korzenie i odzyskiwanie kontekstu | 1474 |
| Żądania aktywacji | 2014 |
| Konto menu | 83 |
| Źródło tooltipu ustawień | 645 |

Zakres obejmuje odmienny podpis, inline/heap i uszkodzony PdxString,
niepoprawny lub zmieniony +908, rodzica/kontekst, duplikaty i dodatkowe
dzieci, zmianę tekstu, pozycje opcjonalne, Kontynuuj i zasłonięte menu.
Fixture podpisu wykazał0 odczytów prywatnych pól. Odmowy sprawdzono także
pod kątem niepublikowania tekstu. Są to testy syntetyczne; nie odbiór NVDA.
Manifest zachowuje hashe źródeł, kompilatora, binarek i logów.
Kontrola26 października nie wykazała zmiany źródeł względem tej budowy.
Końcowy przegląd28 października ponownie potwierdził zgodność420 źródeł
z manifestem budowy i archiwum Core BE00. EXE w bieżącej instalacji ma
wersję1.0 i zgodny hash; cztery własne pliki odpowiadają manifestowi,
a kopia do wycofania nadal ma hash542F. Nie zmieniano kodu ani nie ponawiano
budowy i udanych testów.

Zapisany czas tej budowy i testów to109,9s. Raporty offline i sonda powyżej
dają osobne punkty odniesienia kosztu odczytów. Nie zmierzono całego czasu
przygotowania nowego okna ani porównania pracy przed/po; nie deklarujemy
przyspieszenia DLL lub prac nad kolejnymi oknami.

## Instalacja i odbiór użytkownika

24 października o04:24 zainstalowano Core
`BE0049835C467D8A63CA9BF15ED24DB7DBE52D44EFB1590A779F475E02B19E08`
z [archiwum artefaktu](../build/EU5AccessCore.public-captions-BE0049835C46.dll).
[Update-InProcessCore.ps1](../Update-InProcessCore.ps1) sprawdził zamkniętą
grę, zgodny EXE i manifest czterech własnych plików. Zachowano poprzedni Core
`542F33BEA9505FE965B58D03BB0C8324C656756EB74A56B9A359F821B9525C9B`
oraz jego manifest w
[kopii do wycofania](../build/inprocess-backups/20261024-042410-778/).
26 października hash zainstalowanego BE00 i kopii542F ponownie się zgadzał.
28 października odczytany hash zainstalowanego Core nadal odpowiadał BE00
i bieżącemu manifestowi. Nie jest to pomiar załadowanego modułu sesji próby.

Jednorazowa zgoda terminalowa na start próby62 została odrzucona;
launcher nie uruchomił gry i nie zapisał markera ani raportu startu.
Nie jest to wykryta regresja. Każdy późniejszy start przez asystenta wymaga
nowej osobnej zgody.

28 października użytkownik zgłosił w tym czacie: „Nawigacja po menu,
twórcach, użycie przycisku "Wstecz" i Escape w tym panelu zadziałało
poprawnie.” Zapisujemy pomyślny odbiór tych czterech elementów obsługi
w kontekście próby NVDA. Nie ma potrzeby powtarzać udanej próby.

Tego samego dnia użytkownik dodatkowo potwierdził poprawny odczyt treści
przez NVDA, Home prowadzący do początku dokumentu i End do końcowego
przycisku Wstecz. Odpowiedź pochodzi z tej samej udanej próby; nie wymagano
jej powtarzania. To zamyka brakujący punkt odbioru z planu.

Nie wykonano sondy `-Candidate`, nie zapisano PID/creation ani stanu
załadowanego modułu tej sesji. Końcowe potwierdzenie pochodzi od użytkownika;
nie dopisujemy do niego pomiarów pamięci ani logu przyjęcia API. Baseline61,
fixtures, kontrola instalacji i odbiór użytkownika pozostają osobnymi dowodami.

Etap obsługi menu/Twórców jest odebrany w zakresie planu. Klawisze
pozostają dotychczasowe: strzałki nawigują, End wybiera Wstecz,
Enter go aktywuje, Escape wraca z panelu. Gra nie jest już potrzebna do
tego etapu; można zamknąć ją zwykłym sposobem. Kolejny profil lub adapter
wymaga własnego kontraktu według zapisanej procedury. Osobnym następnym
zadaniem pozostaje przygotowanie pomiaru blokady tooltipu po wyborze kraju,
opisanego w STATUS.

## Zamknięcie zaakceptowanego planu —28 października

| Część planu | Wynik i dowód |
| --- | --- |
| Metodologia i narzędzia | Wspólna procedura, CLI z profilami menu/Twórców, raporty struktury/tekstu/luk, zachowane eksperymenty i licencja. AGENTS, mapa kontraktów i API wskazują ten raport. |
| Wspólny kontrakt | Pomiar bazowy61:9 przycisków, zewnętrzny i wewnętrzny Wstecz, +908 i próba odwrotna zamknięcia. |
| Implementacja DLL | Oba adaptery używają wspólnego czytnika; identyfikacja dziewięciu podpisów i Wstecz bez polskiego literału, z zachowanymi bramkami i osobnym Kontynuuj. |
| Sprawdzenia | Offline11/11, DLL4259 PASS i Core z `-Werror`; źródła zgodne z przetestowanym artefaktem. |
| Instalacja i NVDA | BE00 zainstalowany, kopia542F zachowana; użytkownik potwierdził menu, Twórców, tekst, Home/End, Wstecz i Escape. |

Nie pozostały prace wymagane do tego wdrożenia. Pełna wielojęzyczność,
warunkowy podpis Kontynuuj i kolejne okna pozostają poza zakresem planu.
Nie zmierzono przyspieszenia ani pełnego czasu przygotowania kolejnego okna;
zapisane koszty sondy, analiz offline oraz budowy stanowią punkt odniesienia.
Końcowe zmiany dotyczyły dokumentacji i kontroli zgodności artefaktów;
nie dodają funkcji ani kolejnej próby użytkownika.

Późniejsze [porównanie kosztu menu i przegląd dalszych adapterów](menu-koszt-odczytu-i-dalsze-adaptery-20261028.md)
z28 października zachowuje osobny zakres: produkcyjne funkcje na fixture
własnego procesu. Wykazało większy koszt ponownego odczytu BE00;
nie zmienia powyższego potwierdzenia poprawności obsługi.
