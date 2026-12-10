# Korzeń GUI przy otwartym testerze sprzętu — próba z 30 września 2026

## Zakres i źródła

Próba dotyczy uruchomionego EU5, PID `46168`, utworzonego według sondy o `FILETIME UTC 134352010623021270`. Badany `eu5.exe` miał SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`; RVA odnoszą się tylko do tej wersji. Diagnostyka była czasowo ograniczonym **odczytem** procesu. Nie zmieniono DLL, plików gry ani sposobu nawigacji. Wnioski statyczne o tablicy kontekstów i predykatach ładowania są opisane w [poprzednim badaniu](konteksty-gui-eu5-20260930.md).

Sonda zapisała 236 próbek od `2026-09-30 00:18:17.137` do `00:20:16.867 UTC`, co około 500 ms. Pliki źródłowe pomiaru:

- [Kontenery dialogowe i ich bezpośrednie dzieci](../build/reports/eu5-gui-dialogs-46168-134352010623021270-226472078.tsv)
- [Tablica kontekstów i nagłówki korzeni](../build/reports/eu5-gui-contexts-46168-134352010623021270-226472078.tsv)
- [Ścieżki `_root_ → _layer_ → mainmenu_panel`](../build/reports/eu5-gui-paths-46168-134352010623021270-226472078.tsv)
- [Stan używany przez bindingi ładowania](../build/reports/eu5-static-root-46168-134352010623021270-226472078.tsv)

Sonda czytała tablicę 16 kontekstów pod `module+0x75DE0A8`. W każdym rozpoznanym kontekście sprawdzała korzeń z `[context+0xD8]`, jego nazwę `_root_`, oczekiwaną vtable, rodzica, liczbę dzieci i wzajemne wskaźniki w ograniczonym przejściu po drzewie. Wartość `flag=01` w slocie oznacza obsadzony wpis tablicy, nie aktywny lub widoczny ekran. Samo podłączenie okna do drzewa nie dowodzi jego widoczności.

## Odczyt struktury przed i po Escape

| Obszar | Przy otwartym testerze | Po Escape | Zakres wniosku |
| --- | --- | --- | --- |
| Slot 0, korzeń `0x2D3B2260C00` | Podłączony kontener `_tools_dialog_` `0x2D3B2261800` miał jedno bezpośrednie dziecko w 207 próbkach, od `00:18:17.137` do `00:20:02.116 UTC`. Dziecko `0x2D34B331200` miało rodzica równego kontenerowi i vtable `module+0x6565C10`. | Ten sam korzeń i kontener miały zero dzieci w 29 próbkach, od `00:20:02.619` do `00:20:16.867 UTC`. | Zmiana liczby podłączonych okien nastąpiła między dwiema próbkami oddzielonymi około 0,5 s. Struktura pasuje do zamknięcia dialogu, lecz sonda nie odczytała jego tytułu ani tekstu. |
| Slot 1, korzeń `0x2D429C34500` | Slotu nie było w pierwszych 14 próbkach. Od `00:18:24.291 UTC` jego korzeń miał najpierw 4, później 23 dzieci. Własny `_tools_dialog_` `0x2D429C37800` miał zero dzieci. | Ten kontener pozostał pusty do końca pomiaru: 222 próbki od pojawienia się slotu. | Nie wolno utożsamiać każdego `_tools_dialog_` z bieżącym testerem ani zakładać, że pierwszy lub ostatni korzeń jest właściwy. |
| Panel menu | W slocie 0 sonda znalazła `mainmenu_panel` przez wzajemną relację `_root_ → _layer_ → mainmenu_panel`. | Ta sama ścieżka wystąpiła również później. Łącznie zapisano ją w 59 odrębnych sondach ścieżek. | Obecność panelu w drzewie podczas testera nie oznacza, że przyciski menu są odsłonięte lub gotowe do nawigacji. |

**Niezależna relacja użytkownika:** przed Escape na ekranie nadal był otwarty tester sprzętu. Po naciśnięciu Escape w EU5 tester zniknął; NVDA przywróciła listę menu i strzałki działały. To potwierdzenie przejścia widocznego ekranu i zachowania dostępności pochodzi od użytkownika, nie z TSV. Razem ze zmianą dziecka slotu 0 mocno wspiera przypisanie tego podłączonego okna do testera w tej sesji, ale nie zastępuje odczytu jego tożsamości z własnych pól GUI.

## Stan ładowania w tej samej sesji

Wszystkie próbki globalnego deskryptora wskazały dokładny widok `MainMenu`. Bajt stanu `+0x161` miał wartość `01` w 123 próbkach do `00:19:19.465 UTC` (`IsGamePreloading=TRUE`, `IsGamePreloadingComplete=FALSE` według predykatów tej wersji), a `02` w 113 próbkach od `00:19:19.969 UTC` (`FALSE`, `TRUE`). Dziecko kontenera dialogowego slotu 0 pozostało do `00:20:02.116 UTC`, więc stan `02` pojawił się około 42 s przed zaobserwowanym odłączeniem dialogu. Nie zarejestrowano w tej próbie niezależnego obrazu paska ładowania; wartości bindingów nie są same w sobie dowodem jego pikselowej widoczności. Pokazują natomiast, że stan gotowości ładowania i samo zamknięcie testera są odrębnymi zdarzeniami.

## Wniosek i ograniczenia

Tablica kontekstów prowadziła do korzenia zawierającego kontener dialogu podczas otwartego testera. W tym jednym PID podłączone okno było w slocie 0; po potwierdzonym przez użytkownika Escape zniknęło z tego samego kontenera, a menu i nawigacja NVDA wróciły. To wspiera wąskie odkrywanie wszystkich rozpoznanych korzeni oraz ich `_tools_dialog_` bez pełnego skanu pamięci. Nie uzasadnia stałego wyboru slotu 0, klasyfikacji widoczności lub aktywności przycisku `OK`, ani aktywacji Enterem.

Sonda nie odczytała tytułu ani treści dziecka, nie sprawdziła stanów zasłonięcia i fokusu, a pomiar obejmuje tylko jedną sesję i jedną wersję EXE. Nie zmierzono czasu pojawienia się listy NVDA względem oryginalnego menu; jej powrót potwierdził użytkownik bez znacznika czasu. Obecność `mainmenu_panel` już przy otwartym testerze wyklucza użycie samego panelu jako sygnału gotowości dostępnej listy.

**Jeden następny krok:** w kolejnej uzgodnionej próbie porównać tablicę kontekstów i obecny klasyfikator paska z niezależnie potwierdzonym widocznym ładowaniem. Dopiero potem ocenić odwracalną ścieżkę odkrywania przez wszystkie zweryfikowane korzenie, z dotychczasowym pełnym skanem jako zabezpieczeniem przy braku lub niejednoznaczności.
