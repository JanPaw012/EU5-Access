# Most EU5 → NVDA: pierwszy odczyt bez OCR

Stan na 28 września 2026. Użytkownik wskazał, że natywne Tab i Enter nie zapewnią obsługi menu przez NVDA. Przyjmujemy zatem, że klawisze nawigacji ma obsłużyć warstwa dostępności, która odczyta stan gry i przekaże wynik do NVDA. Nie utożsamiamy odczytu nazwy przycisku z jego aktywacją.

## Wybór wyjścia mowy dla natywnej DLL — 28 września 2026

**Rekomendacja dla pierwszej działającej integracji: oficjalny NVDA Controller Client 2.0, wydany wraz z NVDA 2026.2.** [NV Access opisuje](https://github.com/nvaccess/nvda/blob/release-2026.2/extras/controllerClient/readme.md) go jako bibliotekę DLL wywoływaną z aplikacji C/C++, zdolną przekazać tekst do mowy lub brajla. [Archiwum wersji 2026.2](https://download.nvaccess.org/releases/2026.2/) zawiera osobny pakiet Controller Client. Nie jest to dodatek NVDA: stan menu, nawigacja i późniejsza aktywacja pozostają po stronie EU5 Access.

[Prism](https://github.com/ethindp/prism) ma sens, jeśli projekt będzie obsługiwał kilka czytników lub silników mowy. Jego [backend NVDA](https://raw.githubusercontent.com/ethindp/prism/master/source/backends/nvda.cpp) sam używa protokołu NVDA Controller do mowy, brajla i przerwania mowy; dla samego NVDA nie udostępnia nowego źródła stanu GUI. Prism wymaga ponadto włączenia większego stosu C++23 i zależności do obecnego małego modułu C. Wybór Controller Client usuwa tę pracę z pierwszego sprawdzalnego mostu.

W kodzie EU5 Access należy odseparować wyjście mowy za małym interfejsem, np. `speak(text, interrupt)` i `braille(text)`, aby późniejsza wymiana na Prism nie ruszała rozpoznawania GUI ani obsługi klawiszy. Pierwszy test powinien pobrać bieżącą, potwierdzoną nazwę jednego elementu z DLL i wypowiedzieć ją przez Controller Client, przy sprawdzeniu obecności NVDA i kodu wyniku. Nie wystarczy wypowiedzieć stałego tekstu. API nie tworzy kontrolek w drzewie dostępności Windows i nie przechwytuje wejścia EU5; te zadania wymagają osobnych etapów. Nie używać funkcji `isSpeaking`, dodanej dopiero w [NVDA 2026.3](https://github.com/nvaccess/nvda/blob/master/extras/controllerClient/readme.md).

**Stan implementacji:** pierwszy most korzysta z czytnika 0.6.4, poprawionej DLL v03 i loadera v04. Klient NVDA jest ładowany przez osobny program po otrzymaniu tekstu z DLL przez named pipe, więc pozostaje poza procesem gry. Próba DLL v02 w EU5 ujawniła pośredni zapis nazwy `settings_button`; poprawka v03 przeszła test syntetyczny. Rzeczywista mowa NVDA w EU5 nadal czeka na sprawdzenie. [Instrukcja i dokładny zakres](modul-dll.md).

## Dobór technologii

| Element | Ustalenie |
| --- | --- |
| Odczyt GUI | Obecny prototyp C# odczytuje `mainmenu_panel` i `windows_layer` z pamięci EU5 bez OCR. Raport 0.6.2 przy potwierdzonym menu zawiera „Nowa gra”, „Ustawienia”, „Wyjdź”. |
| BepInEx | [Oficjalny projekt](https://github.com/BepInEx/BepInEx) obejmuje Unity Mono, Unity IL2CPP i gry .NET. Bieżący `eu5.exe` jest natywnym PE x64 z pustym katalogiem nagłówka CLR; w instalacji nie znaleziono `UnityPlayer.dll`, `GameAssembly.dll` ani katalogu Mono. Wniosek: nie ma podstaw, by użyć gotowego BepInEx jako loadera EU5. Nie instalowano go. |
| Prism | [Prism](https://github.com/ethindp/prism) jest warstwą przekazującą mowę i komunikaty do czytników oraz silników mowy, z licencją MPL 2.0. Nie dostarcza drzewa GUI EU5 ani mechanizmu aktywacji przycisków. Po porównaniu z Controller Client pozostaje opcją na później, przy potrzebie innych czytników. |
| NVDA | Historyczny most 0.6.3 używał modułu aplikacji `eu5.py` oraz `ui.message`. Dla natywnej DLL obecnie wybrano [oficjalny Controller Client 2.0](https://github.com/nvaccess/nvda/blob/release-2026.2/extras/controllerClient/readme.md), bez rozwijania dodatku NVDA. |
| CK3-access | [Architektura CK3-access](https://github.com/aradix85/CK3-access/blob/3c8e6052c88f30d1712c845dd137304c5a48a6a7/ARCHITECTURE.md) używa własnej DLL/kanału do odczytu i wejścia oraz osobnego wyjścia do NVDA; Prism opisuje jako możliwą wymianę kanału mowy. Jest inspiracją, nie dowodem zgodności pól lub sposobu kliknięcia z EU5. Licencję MIT sprawdzono, kodu CK3 nie kopiowano do tego mostu. |

Most 0.6.3 zachowuje działający, zewnętrzny czytnik pamięci. Dodatek NVDA działa tylko, gdy aktywne jest `eu5.exe`: przechwytuje własny skrót, uruchamia czytnik w tle i odczytuje raport bez otwierania okna WinForms. Nie wstrzykuje DLL do EU5, nie zmienia plików gry i nie wysyła do niej wejścia. To **zamknięty eksperyment kanału odczytu**, a nie fundament docelowego interfejsu. Na wyraźne życzenie użytkownika nie rozwijamy w dodatku modelu GUI, nawigacji ani aktywacji.

## Prototyp 0.6.3

- `NVDA+Shift+F8` przy fokusie na EU5 uruchamia jeden odczyt `--menu-buttons`. Po kilkudziesięciu sekundach dodatek przedstawia wyłącznie trzy jednoznacznie rozpoznane teksty potomków `single_player_button`, `settings_button` i `exit_button`, jeżeli raport jest kompletny i kontekst okien odpowiada potwierdzonemu wzorcowi menu. Oczekiwany komunikat zaczyna się od „Z pamięci EU5 odczytano: Nowa gra, Ustawienia, Wyjdź”, a kończy zastrzeżeniem o nieustalonej widoczności i aktywności oraz nazwą raportu.
- Jeżeli Ustawienia lub Osiągnięcia mają znaną sygnaturę otwarcia, dodatek nie czyta nazw przycisków jako bieżącego menu. Przy brakujących danych również nie zgaduje. `NVDA+Shift+F9` powtarza ostatni komunikat bez ponownego skanu; przydaje się, gdy użytkownik wróci do gry po zakończeniu odczytu.
- Dodatek przekazuje komunikat do NVDA tylko, gdy EU5 nadal ma fokus. Jeśli użytkownik przełączy się do innej aplikacji w czasie skanu, wynik zostanie zachowany do powtórzenia po powrocie. NVDA pozostaje responsywne podczas skanu wykonywanego w wątku pomocniczym.
- Plik EXE: `build/EU5AccessProbe-v063.exe`; pakiet dodatku: `build/EU5AccessNVDA-v01.nvda-addon`. Domyślnie dodatek szuka EXE pod `Documents\Codex\EU5 Access\build` bieżącego użytkownika. Inna lokalizacja wymaga ustawienia zmiennej środowiskowej `EU5_ACCESS_PROBE` na pełną ścieżkę EXE przed uruchomieniem NVDA.

Pakiet przygotował asystent, a użytkownik przeprowadził próbę w działającym NVDA. Instalacji dodatku asystent nie wykonywał. Zwykły prototyp WinForms nadal działa jak poprzednio; jego Enter otwiera wyłącznie szczegóły raportu. Dodatek można usunąć w menedżerze dodatków NVDA, a poprzedni EXE 0.6.2 pozostaje w `build/`.

## Sprawdzenie i granice

Przy przygotowaniu 0.6.3 skompilowano program bez ostrzeżeń. Jeden przebieg dotychczasowego zestawu testów zaliczył 145 sprawdzeń na danych syntetycznych i pamięci własnego procesu (`build/reports/self-test-v063.json`). Funkcję wybierania komunikatu dodatku sprawdzono na zapisanych raportach z menu i z otwartymi Ustawieniami oraz na wyniku niepełnym: nazwy padają tylko w pierwszym przypadku. Sprawdzono, że pakiet zawiera `manifest.ini` i `appModules/eu5.py`. Asystent nie wykonał odczytu gry ani testu NVDA; późniejszą próbę przeprowadził użytkownik.

**Wynik użytkownika:** NVDA przekazało „Z pamięci EU5 odczytano: Nowa gra, Ustawienia, Wyjdź. Widoczność i aktywność przycisków nieustalone.” oraz nazwę `20260927-233335-198309-nvda-menu.json`. Sprawdzony lokalnie raport powstał 27 września 2026 o 23:33 UTC (28 września w Warszawie), ma `ProbeVersion=0.6.3`, `Complete=true`, `MenuButtons.Usable=true`, `WindowLayerStates.Usable=true`, `MenuWindowContext.Usable=true`, klasyfikację `known_windows_menu_signature` i `ButtonsPresented=true`. Zawiera 42 przyciski i dziewięć okien; trzy podane etykiety mają po jednym tekście potomnym. To potwierdza w tej próbie przekazanie wyniku odczytu pamięci przez NVDA, lecz nie potwierdza niezależnie bieżącego obrazu, widoczności i aktywności każdego przycisku, przejęcia strzałek ani wykonania akcji. Skan trwał 29,0 s; pełnego skanu nie można traktować jako odczytu wykonywanego przy każdym naciśnięciu strzałki.

Nadal nie znamy bieżącej widoczności i aktywności każdego przycisku, pełnej modalności i zasłonięcia ani bezpiecznej drogi wywołania `FrontEndMainView.OnSettings`.

## Kierunek po potwierdzeniu kanału

Logika odczytu, wyboru elementu i późniejszej aktywacji będzie należeć do **osobnego modułu EU5 Access**, nie do dodatku NVDA. Po pytaniu o opóźnienie pełnego skanu i decyzji użytkownika obrano wariant natywnej DLL działającej w procesie EU5. Zbudowana [wersja 0.1](modul-dll.md) odczytuje wąsko stany dwóch okien i przekazuje je do osobnego loadera. Nie przechwytuje jeszcze klawiszy ani nie odczytuje bieżącego menu. Podobny podział zadań występuje w [CK3-access](https://github.com/aradix85/CK3-access/blob/3c8e6052c88f30d1712c845dd137304c5a48a6a7/ARCHITECTURE.md), ale nie potwierdza zgodności metod lub offsetów z EU5. DLL jest ładowana w działającym procesie i nie nadpisuje plików instalacji.

[Prism](https://github.com/ethindp/prism) był pierwotnym kandydatem na wymienny kanał mowy w tym osobnym procesie. Po porównaniu z oficjalnym [NVDA Controller Client 2.0](https://github.com/nvaccess/nvda/blob/release-2026.2/extras/controllerClient/readme.md) wybrano Controller Client do pierwszego mostu dla NVDA 2026.2; Prism pozostaje opcją przy potrzebie innych czytników. Sam wybór kanału mowy nie rozwiązuje aktywacji `settings_button`.

**Jeden następny krok techniczny:** sprawdzić pierwszy odczyt DLL w EU5 przy niezależnie potwierdzonym menu, a potem przy ręcznie otwartych Ustawieniach. Dopiero po potwierdzeniu stabilnego, szybkiego odczytu przenieść do modułu obsługę nawigacji i dodać wyjście mowy. Nie przypisywać jeszcze Enterowi akcji; najpierw musi być potwierdzony stan docelowego przycisku i sposób wywołania z obserwowalnym skutkiem w `jomini_settings_window`.
