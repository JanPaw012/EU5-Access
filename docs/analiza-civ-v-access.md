# Civ-V-Access jako wzorzec dla EU5 Access

Stan analizy: 28 września 2026. Źródło: publiczny kod projektu [Civ-V-Access](https://github.com/rashadnaqeeb/Civ-V-Access). To porównanie architektury, bez pobierania lub uruchamiania cudzego kodu i bez testu EU5.

## Co potwierdza kod źródłowy

- [Proxy DLL](https://github.com/rashadnaqeeb/Civ-V-Access/blob/main/src/proxy/proxy.c) zastępuje bibliotekę Lua 5.1 Civ V, przekazuje wywołania do oryginalnej biblioteki i udostępnia w środowiskach Lua funkcje Tolk, klawiszy i innych usług. Payload interfejsu jest ładowany przez grę jako DLC. To integracja w procesie gry, a nie dodatek czytnika ekranu.
- [Warstwa głównego menu](https://raw.githubusercontent.com/rashadnaqeeb/Civ-V-Access/main/src/dlc/UI/FrontEnd/CivVAccess_MainMenuAccess.lua) przypisuje nazwane kontrolki do tekstów i rzeczywistych funkcji gry, np. `OptionsButton` do `OptionsClick()`. Menu dostępności utrzymuje więc związek między nazwą a semantyczną akcją, zamiast polegać na współrzędnych.
- [Instrukcja użytkownika](https://github.com/rashadnaqeeb/Civ-V-Access/blob/main/README.md) opisuje nawigację po elementach strzałkami, aktywację Enterem, zmianę suwaków lewo/prawo i nawigację po zakładkach. To użyteczny wzorzec oceny jakości obsługi, choć szczegółowe klawisze EU5 pozostają naszymi wymaganiami.
- [Kolejka zdarzeń](https://github.com/rashadnaqeeb/Civ-V-Access/blob/main/src/engine/CvGameCoreDLL_Expansion2/CivVAccessEventQueue.h) przekazuje część zdarzeń z wątku symulacji na wątek UI, aby uniknąć wywołań Lua z niewłaściwego wątku. To ostrzeżenie projektowe: przyszłe wywołania funkcji EU5 muszą respektować kontekst i wątek silnika.

## Znaczenie dla EU5

Przydatna jest **architektura**: moduł wewnątrz gry rozpoznaje bieżący kontekst, buduje listę dostępnych elementów, wiąże element z rzeczywistą akcją gry, obsługuje wejście, a osobny adapter przekazuje komunikat czytnikowi. Tolk w Civ V pełni rolę kanału mowy; dla pierwszego mostu EU5 → NVDA 2026.2 wybrano [oficjalny Controller Client](integracja-nvda.md), a Prism pozostaje opcją przy obsłudze innych czytników. Sam adapter mowy nie ustala stanu interfejsu.

Nie należy przenosić proxy `lua51_Win32.dll`, nazw funkcji Civ V, offsetów ani gotowych skryptów UI. Civ V ma w tym projekcie konkretne punkty integracji Lua/DLC i kod silnika. W EU5 nie potwierdzono jeszcze analogicznego punktu integracji ani funkcji aktywującej Ustawienia. DLL v02 przygotowano do odczytu jednej etykiety menu i dwóch stanów okien; nie przechwytuje klawiszy ani nie wywołuje akcji GUI. To nadal zasadnicza luka między prototypem a przykładem Civ-V-Access.

[Licencja repozytorium](https://github.com/rashadnaqeeb/Civ-V-Access/blob/main/LICENSE) to MIT. Ta analiza nie kopiuje kodu. Gdyby kiedyś używać fragmentów, trzeba zachować informacje licencyjne oraz osobno sprawdzić licencje zależności.

## Jeden następny krok

Most z **bieżącej, potwierdzonej nazwy jednego elementu menu EU5** z DLL przez Controller Client do NVDA przygotowano; następny krok to pojedyncza próba z EU5 i NVDA opisana w [module DLL](modul-dll.md). Dopiero po niej należy badać wejście klawiaturowe i bezpieczną semantyczną aktywację Ustawień. Nie używać stałego komunikatu jako dowodu odczytu bieżącego GUI.
