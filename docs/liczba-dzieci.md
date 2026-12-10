# Diagnostyka długości tablicy dzieci 0.5.3 — 27 września 2026

## Wynik próby

Sprawdzono raport `build/reports/20260927-140553-178-child-count.json` z sesji PID 32000 i znanego SHA-256 EXE. Jedna hipoteza spełniła wszystkie warunki: **32-bitowa liczba dzieci przy +0x104**, zgodna w 96 wzajemnie potwierdzonych rodzinach o 13 różnych liczebnościach i 11 klasach rodzica. Inne sprawdzane offsety lub układy nie osiągnęły takiej zgodności. To potwierdzenie silnej korelacji strukturalnej, nadal wymagające ponownej walidacji przy użyciu pola do podejmowania decyzji.

Wszystkie cztery kontenery `_tools_dialog_` miały stabilną wartość **0 przy +0x104** i zero kandydatów dzieci w skanie. Trzy miały zerowy wskaźnik tablicy +0xF8. Czwarty miał niezerowy wskaźnik +0xF8 oraz wartość 1 przy +0x100 mimo liczby dzieci 0; ta obserwacja pasuje do zachowanej alokacji, ale format pojemności nie został potwierdzony. Żadnemu z tych pól nie nadano znaczenia widoczności.

Skan znalazł 2716 obiektów, z których 2713 ponownie odczytano; trzy zmieniły się lub były nieczytelne. Cztery kontenery były stabilne w dwóch odczytach. Wniosek o logicznej pustce badanych kontenerów jest silniejszy niż wcześniejszy sam brak kandydatów dzieci, ale nie wyklucza innego dialogu poza tymi kontenerami. Sesja PID 32000 różni się od wcześniejszej pary A/B PID 42900; adresów nie porównujemy między sesjami.

Próba F8 zakończona. Nie trzeba jej teraz powtarzać. W tym etapie tylko zanalizowano raport i zaktualizowano dokumentację; bez zmiany programu i bez nowej funkcji do testowania. Następny krok: odczyt podłączonych okien w głównej warstwie interfejsu z ponowną walidacją pola +0x104.

## Próba

Zamknij poprzedni prototyp i uruchom `Uruchom-prototyp.cmd`. Tytuł okna ma zawierać **EU5 Access 0.5.3**. Gdy EU5 działa w bieżącej instalacji i jesteś przy menu, przejdź Alt+Tab do prototypu i naciśnij **F8**. Testera sprzętu nie trzeba otwierać. Nie naciskaj F6 ani F7 do tej próby. Odczyt może potrwać do trzech minut i nie wysyła klawiszy do gry.

Oczekiwany komunikat zaczyna się od „Diagnostyka liczby dzieci: …”. Podaj nazwę zapisanego raportu `child-count.json`; nie musisz czytać wszystkich wartości. Jeżeli pojawi się odmowa z powodu wersji EXE, relacji rodzic–dzieci lub braku gry, podaj komunikat i nazwę raportu błędu. Wynik „niepełny” jest oczekiwany, ponieważ to diagnostyka hipotez.

W obszarze **Liczba dzieci — diagnostyka** strzałki przeglądają hipotezy i cztery kontenery `_tools_dialog_`; Enter otwiera szczegóły, Escape wraca do listy. Szczegóły kontenera zawierają liczbę kandydatów dzieci w skanie, wartości kilku pól i interpretację każdego pola, które przeszło walidację na rodzinach. Wśród kontenerów szukaj adresu `0x59EEE7C9000` tylko wtedy, gdy PID i sesja gry nadal są te same co w poprzednich raportach; po restarcie adres nie jest identyfikatorem dialogu.

## Metoda

- Skanuje wyłącznie pamięć do odczytu procesu EU5 o znanym SHA-256. Potwierdza nagłówek uruchomionego EXE, tablice klas GUI i heurystyczną relację rodzica +0xF0 z tablicą dzieci +0xF8.
- Z wybieranych do 96 rodzin bierze te, w których 1–128 dzieci ma wzajemnie zgodne wskaźniki: lista pod +0xF8 odpowiada dokładnie kandydatom z pola rodzica. Dwa odczyty nagłówka i listy muszą być stabilne. Rodziny niestabilne lub niezgodne są odrzucane.
- Bada bez przyjmowania formatu z góry 32-bitowe liczniki od +0x100 do +0x180 co 4 bajty, a na wyrównanych offsetach również liczniki 64-bitowe i wskaźnik końca (`begin + 8 × liczba dzieci`). Hipoteza musi zgadzać się we wszystkich przyjętych rodzinach, przy co najmniej 8 rodzinach, 3 różnych liczbach dzieci i 3 klasach rodzica. Szczególnie sprawdzane jest +0x104, bo w CK3-access licznik znajdował się 12 bajtów za wskaźnikiem tablicy; to wskazówka badawcza, nie dowód dla EU5.
- Następnie ponownie odczytuje kontenery `_tools_dialog_`. Pokazuje surowe 32-bitowe wartości +0x100, +0x104, +0x108 i +0x110 oraz interpretacje tylko tych hipotez, które przeszły walidację rodzin. Dla dodatniej liczby próbuje odczytać całą tablicę, bez duplikatów, i ponownie sprawdza tablice klas oraz rodziców dzieci. Dla zera nie ma niezależnej listy wskaźników do odczytania.
- Samo dopasowanie liczby do dzieci znalezionych w skanie nie dowodzi, że skan znalazł wszystkie obiekty. Zgodny licznik zera wspiera hipotezę pustej tablicy tego kontenera; nie potwierdza braku innych dialogów, widoczności ani dostępności menu. Jeśli kilka hipotez pozostanie zgodnych, raport ich nie rozstrzyga.
- Limity diagnostyki po skanie: 20 sekund i 5000 odczytów; anulowanie działa. Nie zapisuje całych bloków pamięci ani plików gry. Raport zawiera tylko potrzebne pola i wyniki walidacji.

## Weryfikacja przed próbą EU5

Kompilacja x64 bez ostrzeżeń i 98 testów technicznych zaliczone (`build/reports/self-test-v053.json`). Nowe testy obejmują różne liczby dzieci i klasy rodziców, niestabilne pole, błędną relację, układ wskaźnika końca, zero, niezgodność dodatniego licznika oraz anulowanie. Użyto danych syntetycznych i odczytu pamięci własnego procesu. Nie uruchamiano EU5 ani nie zmieniano jego instalacji. Zachowano starsze pliki EXE.

Powyższa instrukcja opisuje ukończoną próbę F8. Wynik i dalszy krok zapisano na początku dokumentu.
