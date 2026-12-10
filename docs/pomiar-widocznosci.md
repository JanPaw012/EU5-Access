# Pomiar widoczności 0.4 — 27 września 2026

Historia wersji 0.4. Aktualna próba: [odczyt drzewa dialogów 0.5](drzewo-dialogow.md).

## Test użytkownika

1. Zamknij poprzedni prototyp i uruchom `Uruchom-prototyp.cmd`. Tytuł powinien zawierać **EU5 Access 0.4**.
2. Pozostaw tester sprzętu otwarty w EU5. Przejdź Alt+Tab do prototypu i naciśnij **F6**. Poczekaj na „Zapisano stan A — przed zmianą”. Może potrwać do trzech minut. Jeśli jest błąd, nie przechodź do zamykania dialogu.
3. Wróć do gry i zamknij **tylko tester**, jeśli masz pewny, znany sposób. Nie zgaduj klawisza ani pozycji przycisku. Jeśli nie potrafisz tego zrobić, poprzestań na F6 i zgłoś to — raport A zostaje zapisany.
4. Nie zamykaj ani nie restartuj gry lub prototypu. Wróć Alt+Tab do prototypu i naciśnij **F7**.
5. Oczekiwany komunikat: „Porównano stan A i B: …”. Podaj nazwę raportu i informację, co faktycznie zmieniło się w grze: czy tester zniknął oraz czy pojawiło się inne okno. Nie trzeba kopiować wszystkich danych.

Skróty działają w oknie prototypu. F6 i F7 niczego nie klikają i nie wysyłają klawiszy do gry. Do tego pomiaru nie potrzeba F5, Ctrl+F5 ani Shift+F5. Można ponowić F7 bez nowego F6, aby sprawdzić powtarzalność stanu B. Ponowne F6 zastępuje punkt odniesienia; po nieudanym lub anulowanym F6 stary punkt nie jest używany.

Raporty A i B są w `build/reports/`, z końcówkami `visibility-before.json` i `visibility-after.json`. Stan B zawiera identyfikator stanu A. Prototyp trzyma aktywny punkt odniesienia w pamięci; ponowne uruchomienie prototypu wymaga nowego F6. Nie ma automatycznego ładowania starego punktu.

## Metoda

- F6 używa dotychczasowego skanu obiektów. Wymagany jest znany SHA-256 EXE oraz jednoznaczny kandydat relacji rodzic–dzieci. Tytuł „Tester sprzętu”/„Hardware checker” i jego przodkowie tworzą grupę badaną. Przodkowie nazw `settings_button`, `exit_button`, `mainmenu_panel` tworzą grupę kontrolną. Wspólni przodkowie są wyłączeni z grupy dialogu. Nie jest to rozpoznanie modalności ani całego okna testera.
- Nie można ustalić z pamięci, czy użytkownik wykonał F6 przed zamknięciem dialogu. Semantyka A/B wymaga jego obserwacji. Sam znaleziony tytuł może pochodzić z ukrytej kontrolki.
- Wybrane obiekty są odczytywane dwukrotnie w odstępie co najmniej 250 ms. Zapisuje się stabilne bajty +0x8..+0x197, pomijając słowa przypominające wskaźniki. To celowo ograniczony zakres pól, a nie pełny zrzut pamięci. Filtr wskaźników może pominąć też niektóre wartości liczbowe, w tym kandydatów na alpha; brak zmiany nie wyklucza mechanizmu widoczności.
- Snapshot zawiera adresy, tablice klas, nazwy, teksty, rodziców, rolę grupy i stabilne wartości. Może zawierać dane GUI; pozostaje lokalny, wyłączony z repozytorium. Nie zapisuje całych bloków obiektów.
- F7 nie skanuje całej pamięci: wraca do tych samych adresów. Sprawdza PID, czas startu procesu, adres modułu i hash EXE. Odrzuca porównanie różnych sesji, również ponownie użytego PID.
- Porównuje tylko obiekty ze zgodną tablicą klasy, nazwą, tekstem i rodzicem. Usunięte, zmienione i nieczytelne obiekty są zgłaszane jako nieporównywalne, a nie ukryte. Ponowne użycie adresu z identycznymi polami nadal może być niewykrywalne.
- Raport wypisuje zmiany stabilnych bajtów grupy dialogu, wartości A/B i XOR. Wyróżnia te, przy których przynajmniej dwie porównywalne kontrole nie zmieniły tego samego bajtu. To dowód korelacji z działaniem użytkownika, nie dowód funkcji pola. Identyczne offsety w różnych klasach nie muszą mieć identycznego znaczenia.
- Pełna walidacja wymaga ponowienia, próby odwrotnej i sprawdzenia wpływu animacji, fokusu oraz innych zmian okien. Nadal nie ustalono przycinania, zasłonięcia, kolejności rysowania ani flag wyłączenia przycisków. Nie filtruje się na tej podstawie listy menu i nie aktywuje kontrolek.

## Testy i ograniczenia

Kompilacja x64 z ostrzeżeniami jako błędami: powodzenie. 58 testów zaliczonych, w tym 12 nowych dotyczących stabilności próbek, pomijania wskaźników, odrzucenia zmiany procesu i obrazu, grup kontrolnych, zmiany tożsamości/usunięcia obiektu, serializacji migawek i F7 bez F6. Raport: `build/reports/self-test-v04.json`.

Podczas przygotowania nie wykonywano pary A/B na działającym EU5 ani testu nowych przycisków z NVDA. Nie uruchamiano gry i nie zmieniano jej konfiguracji. Pierwszy pomiar dotyczy testera sprzętu; brak rozpoznanego testera powoduje odmowę zapisu A, zamiast zgadywania innego dialogu.

## Analiza pierwszej pary — 27 września 2026

Źródła: `build/reports/20260927-000331-545-visibility-before.json` i `build/reports/20260927-000510-321-visibility-after.json`. Identyfikator A: `4d0ade8dc0b444c7804ef7a59475003f`, PID 48752. Przeanalizowano pliki bez odczytywania działającego procesu.

| Grupa z A | Wynik odczytu w B | Znaczenie |
| --- | --- | --- |
| Siedem obiektów testera, w tym tytuł i przodek `CPdxGuiWindow` | Adresy czytelne, ale wartości tablic klas inne, rodzice zerowi | Nie są porównywalnymi obiektami GUI; nie wolno oznaczyć ich jako ukryte. |
| Kontener `_tools_dialog_` | Zachowana tożsamość według porównywanych pól, zero zmian badanych stabilnych bajtów | Pozostał kontener, nie potwierdzony aktywny tester. |
| Dziewięć obiektów kontrolnych menu | Zachowana tożsamość według porównywanych pól | Obecność struktur menu nie potwierdza widoczności ani dostępności do aktywacji. |

Wynik „10 porównywalnych obiektów, 0 zmian” nie oznacza braku zmian interfejsu. Licznik zmian dotyczy wyłącznie grupy dialogu po odrzuceniu obiektów o zmienionej tożsamości. Z tej grupy pozostał jeden kontener. Pole `Type` w migawce B pochodzi z A; przy zmienionej tablicy klasy nie jest nowym rozpoznaniem klasy pod tym adresem.

Hipoteza robocza: obiekty testera zostały usunięte, a pamięć zwolniona lub ponownie wykorzystana. Sam raport nie potwierdza mechanizmu alokatora ani odłączenia obiektów od aktualnej tablicy dzieci. F7 wraca wyłącznie pod stare adresy i nie wykryje w ten sposób nowych dialogów.

Użytkownik przypuszcza, że po zamknięciu widoczne było menu główne, ale nie ma możliwości tego zweryfikować. Stan ekranu B pozostaje niepotwierdzony. Nie należy wymagać wzrokowego potwierdzenia do dalszej analizy technicznej.

Następny etap: odczyt aktualnych dzieci `_tools_dialog_` w obu stanach, sprawdzenie tablic klas i wzajemnych relacji rodzic–dziecko. Dopiero taka diagnostyka pozwoli badać odłączenie testera i pojawienie się innego okna. Nadal osobno trzeba ustalić widoczność, modalność i zasłonięcie. Identycznej próby wersją 0.4 na razie nie powtarzamy. W tym etapie zmieniono wyłącznie dokumentację; nie ma nowej funkcji do testowania.
