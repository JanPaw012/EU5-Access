# Zamykanie testera sprzętu na 5D52

Analiza dla EU5 1.4.9, Steam build 26655995, EXE z SHA256
`5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE`.
Punktem wyjścia jest [odsłuch potwierdzony przez użytkownika](port-odczytu-5d52-20261202.md)
w Core CCDC i [kontrakt z DB67](tester-db67-20261112.md).

## Powiązanie OK

Próba z adresem samego deskryptora RTTI odpadła na etapie wyszukania
klucza wiersza. Bieżące metadane wskazują klucz SAny pod `F5A7EE0`.
Układ mapy, typ rekordu i powiązanie z widocznym OK przechodzą wspólny
czytnik. Numer typu rejestracji pochodzi z `FC4E174`, zapisywanego i
odczytywanego przez rejestrację zakotwiczoną przez `ToolDialogButton`.
W zmierzonym procesie obie wartości wyniosły 1785. Callback ma tablicę
`CFF3FC8` klasy lambda z `CDialogDataCtx::SetButtons`, a slot +10 wskazuje
`9F1D180`. Świeży odczyt potwierdza właściciela równego bieżącemu Window
i pusty callback wewnętrzny.

Pomiar wykonano przy otwartym testerze w procesie 36676 z Core CCDC.
Sonda po poprawieniu klucza potwierdziła rekord, kontekst wejścia, stan
przycisku oraz materiały Window, OK i jego podpisu. Odczyty ograniczono do
publicznych pól i metadanych. Raport ma `game_calls=0` i
`action_ready=false`. [Odmowa z deskryptorem](../build/compat-5d52-reader/20261202-195347-3231548.json)
· [Pomiar po poprawce](../build/compat-5d52-reader/20261202-195708-1288684.json).

## Warunki wywołania i potwierdzenie

Ghidra potwierdziła przepływ z callbacku do właściciela oraz granice
gałęzi pickera, materiału Window i podpisu. Instrukcje i RTTI bieżącego
EXE potwierdzają również backend CPdxKeyboardSdl, cele resolvera SDL
i blokadę `FBF5E90` czytaną przez ścieżki wejścia. Konwersja współrzędnych
ekranowych na lokalne jest pod `9105D30`. W pierwszej liście celów Ghidry
oznaczono sąsiedni `9105DF0` tą samą nazwą. Instrukcje wykazują, że
`9105DF0` składa pozycję w przeciwnym kierunku, a właściwy `9105D30`
odejmuje pozycję światową i dzieli przez skalę przed zwróceniem bufora.
[Pokwitowanie Ghidry](../build/reports/compat-ghidra-compat-5d52-20261202-194853-cbd6abacc58546b8a8203d454ce8c7b5.json)
· [profil RVAs](../native/compat_5d52_tester_profile.h).

Enter wybiera OK po ustawieniu na nim nawigacji przez Dół lub End.
Escape żąda tego samego OK z obu pozycji testera. Żądanie ma termin i
wymaga tego samego aktywnego HWND. Na wątku okna sprawdzane są ponownie
powiązanie, fokus i capture, stan przycisku i gotowość wejścia. Dwa
korzenie podpowiedzi muszą dać pusty wynik, a picker okna musi wskazać
związany przycisk OK. Dopiero wtedy adapter wywołuje callback. Sukces
wymaga dwóch kolejnych obserwacji zamkniętego testera oraz dostępnego
menu z zamkniętymi Twórcami. Odmowa lub upływ terminu kończy żądanie.

[Kontroler](../native/db67_tester_control.inc) · [Kolejność sprawdzeń i wywołania](../native/db67_tester_dispatch.inc)
· [Punkt wejścia 5D52](../native/core_5d52_read_stage.c).

## Stan wdrożenia

Zainstalowano Core `A142AC6E074A` przy zamkniętej grze. Kompilacja
`-Werror` i 34 kontrole syntetyczne przeszły. Kopia CCDC i manifestu
pozostały w katalogu podanym przez instalator. Próba Enter, Escape
i odbiór NVDA są osobnymi pomiarami.
[Budowa](../build/reports/core-5d52-tester-build-20261202.json)
· [Instalacja](../build/reports/core-5d52-tester-install-20261202.json).
Pierwszy start z A142 potwierdził załadowanie Core i klienta NVDA w
procesie 34940. [Pokwitowanie startu](../build/reports/core-5d52-tester-start-20261202-03.json).

## Odmowa Enter i Escape w A142

Użytkownik zgłosił, że oba klawisze pozostawiają tester otwarty. Odczyt
liczników z pamięci własnej DLL wykazał żądanie nr 1, aktywny hook HWND
i fazę 3. Kontrola stanu przed pickerem przeszła, odmowa wystąpiła przy
przygotowaniu prostokąta. Callback nie został wykonany. Nie wykryto
wyjątku natywnego. Blokada po odmowie zatrzymała następne żądania.
RVA liczników pochodzą z rekordów S_LDATA32 PDB własnego Core A142.
[Odczyt wyniku](../build/reports/tester-5d52-outcome-20261202-201611-450809.json).

Profil A142 wskazywał `9105FB0` jako konwersję prostokąta lokalnego
na ekran. Instrukcje tej funkcji odejmują pozycję i dzielą przez skalę,
czyli wykonują konwersję ekranu na układ lokalny. Właściwe `9105EF0`
oblicza pozycję ekranową i mnoży wymiary przez skalę. Konwersja punktu
z ekranu na układ lokalny pozostaje pod `9105D30`. W poprawce rozdzielono
etap wymiaru, wywołania geometrii i odrzucenia wyniku w liczniku odmowy.

Celowana Ghidra potwierdziła kierunek wszystkich trzech funkcji. W tej
samej sesji model odczytowy geometrii otwartego testera dał poprawny
prostokąt dla `9105EF0` i odtworzył ujemną pozycję dla wariantu odwrotnego.
Trzy ścieżki pickera przeszły kontrolę metadanych. Sonda nie wywołała
pickera ani callbacku gry. Potwierdzeniem zdarzenia pozostaje osobna próba
po wymianie DLL i dwa kolejne odczyty menu.
[Ghidra](../build/reports/compat-ghidra-compat-5d52-20261202-201846-e8c6faa90a54490a846eda163886e952.json)
· [Geometria w grze](../build/compat-5d52-reader/20261202-202011-3014644.json).

Core `4EA3520FFE29` przeszedł 38 kontroli z `-Werror`. Fixture obejmuje
prostokąt poprawny, ujemny wynik odpowiadający odwróceniu kierunku,
zerowy wymiar i NaN. Odróżniono awarię przygotowania żądania od odmowy
na wątku okna oraz zachowano numer fazy w logu końcowym.
[Budowa poprawki](../build/reports/core-5d52-tester-rect-build-20261202.json).
Core 4EA3 zainstalowano przy zamkniętej grze po sprawdzeniu zgodności
EXE i czterech własnych plików. Instalator zachował kopię A142 i manifest.
[Instalacja poprawki](../build/reports/core-5d52-tester-rect-install-20261202.json).
Core 4EA3 i klient NVDA zostały załadowane w procesie 6232.
[Start do próby](../build/reports/core-5d52-tester-rect-start-20261202-04.json).

Użytkownik potwierdził zamknięcie testera przez Escape i odczyt menu
przez NVDA. W logu tej sesji `phase=4 called=1 returned=1 fault=0 terminal=1`
oznacza wykonany callback i dwa odczyty potwierdzające powrót do menu.
Sonda po zamknięciu potwierdziła stan menu, brak testera i zamknięte
powierzchnie Twórców. [ACK i pomiar menu](../build/compat-5d52-reader/20261202-202308-3099845.json).

## Dodatkowe pozycje menu

Deklaracje 5D52 nadal zawierają `continue_button`, `mods_gui_button`
i `account_test` pod frontendem. Sonda menu sprawdza widoczną gałąź
Kontynuuj, przycisk Mody i DLC, wariant konta oraz odczyt publicznej wersji
i sumy kontrolnej. Raportuje tylko wynik kontroli. Ścieżka badawcza
omija wartości GUI konta i zapisów. Pomiar przy otwartym menu potwierdził
widoczne warianty Kontynuuj, Mody i DLC i konta oraz odczyt wersji i sumy
kontrolnej. Odczyt dodatkowych pozycji w DLL korzysta z istniejącego
czytnika, zapamiętuje zweryfikowane odnośniki na czas tego menu i ponownie
sprawdza je przy nawigacji. Wartości są kierowane wyłącznie do mowy.
Potwierdzenie otwierania Twórców, Wstecz i panelu Mody i DLC ma odrębne
kontrakty aktywacji.

Zainstalowano Core `AFFA0CD98658` po 43 kontrolach Core i 42 kontrolach
czytnika menu z `-Werror`. Zachowano działający Core 4EA3 do wycofania.
[Budowa AFFA](../build/reports/core-5d52-menu-values-build-20261202.json)
· [Instalacja AFFA](../build/reports/core-5d52-menu-values-install-20261202.json).
Proces 36956 załadował AFFA i klienta NVDA do próby Enter i odczytu
uzupełnionej listy. [Start do próby](../build/reports/core-5d52-menu-values-start-20261202-05.json).
Użytkownik potwierdził zamknięcie przez Enter na OK i odczyt w NVDA
pozycji Kontynuuj, wersji i sumy kontrolnej. Log AFFA potwierdził callback
i powrót menu z `phase=4 called=1 returned=1 fault=0 terminal=1`.
Mody i DLC oraz profil
są dodane do listy, a ich metadane potwierdzono sondą. Odsłuch tych
dwóch pozycji pozostaje do osobnej oceny przy dalszej pracy nad menu.
