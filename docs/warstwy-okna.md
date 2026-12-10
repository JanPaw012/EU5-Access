# Główne warstwy i okna EU5 — wynik prototypu 0.5.4

Próba F9 została wykonana. Dalszy pomiar faktycznego stanu okien opisuje [widoczność okien 0.5.5](widocznosc-okien.md); nie trzeba ponownie wykonywać F9.

## Wynik próby z 27 września 2026

Źródło: `build/reports/20260927-142039-520-scene-tree.json`, PID 28980, znany SHA-256. Skan znalazł 2712 obiektów i wszystkie ponownie odczytał. Licznik dzieci +0x104 był jedyną hipotezą zgodną w 96 wzajemnie potwierdzonych rodzinach. Wybrany przez menu `_root_` zawiera 2315 węzłów; odczyt nie odrzucił relacji. `Complete=true` w raporcie znaczy ukończenie zakresu technicznego, nie potwierdzenie widoczności ekranu.

Korzeń ma 23 bezpośrednie dzieci. `mainmenu_panel` jest pod `_layer_`; `_tools_dialog_` jest ich rodzeństwem pod `_root_` i ma zero dzieci. Gałąź `mainmenu_panel` zawiera teksty „Nowa gra”, „Wczytaj grę”, „Ustawienia”, „Wyjdź” i „Kontynuuj”. `settings_button` ma dziecko tekstowe „Ustawienia”, a `exit_button` — „Wyjdź”. Potwierdza to strukturę i odczyt treści bez OCR, lecz nie widoczność ani działanie przycisków.

W tym samym drzewie występuje 17 węzłów `CPdxGuiWindow`. Dziewięć leży bezpośrednio pod `windows_layer`, m.in. `login_window`, `jomini_settings_window`, `jomini_settings_popup`, `achievements_window` i `mainmenu_load_window`. Ich strukturalne podłączenie przy menu pokazuje, że nie wolno odczytywać wszystkich takich okien jako bieżącego ekranu. Pozostałe 397 kandydatów skanu nie należało do wybranego korzenia; inne korzenie lub procesy nie zostały zbadane. `jomini_message` nie pojawia się w przyjętej gałęzi tej sesji, co nie wyklucza go gdzie indziej.

Nie trzeba powtarzać F9. W tym etapie tylko przeanalizowano raport i zaktualizowano dokumentację; bez zmiany funkcji lub nowych testów kodu. Następna praca: ustalić pole lub warunek faktycznej widoczności/zasłonięcia, zaczynając od różnicy między menu i gotowymi oknami `windows_layer`.

## Próba z menu

Zamknij poprzedni prototyp i uruchom `Uruchom-prototyp.cmd`. Tytuł powinien zawierać **EU5 Access 0.5.4**. Jeżeli EU5 jest uruchomione i jesteś przy menu, przejdź Alt+Tab do prototypu i naciśnij **F9**. Nie trzeba otwierać testera sprzętu ani wykonywać F6–F8. Prototyp nie klika i nie wysyła klawiszy do gry. Odczyt może potrwać do trzech minut.

Oczekiwany komunikat zaczyna się od „Drzewo głównej warstwy: … podłączonych węzłów, … okien GUI, … mainmenu_panel”. Podaj nazwę raportu `scene-tree.json`. Gdyby nie udało się wybrać korzenia albo potwierdzić licznika dzieci w tej sesji, podaj komunikat i nazwę raportu; nie trzeba zgadywać przyczyny. Ostrzeżenie „wynik niepełny” może wynikać ze zmiany obiektów w trakcie skanu lub ograniczeń pomiaru.

W obszarze **Warstwy i okna** strzałki przeglądają korzeń, jego bezpośrednie dzieci, `mainmenu_panel`, kontenery dialogów i okna GUI. Enter otwiera szczegóły ze ścieżką od korzenia, liczbą dzieci i przykładowymi tekstami potomków; Escape wraca do listy. To przeglądarka wyników, bez aktywacji elementów gry. W raportach zapisano całe przyjęte drzewo, choć lista pokazuje tylko istotne węzły.

## Metoda i ograniczenia

- Najpierw sprawdza sesję, plik EXE i relację rodzic +0xF0 / lista dzieci +0xF8. W każdej nowej próbie ponownie kalibruje licznik: wymaga dokładnie jednej hipotezy **u32 +0x104**, zgodnej na co najmniej 8 rodzinach, 3 liczebnościach i 3 klasach rodzica. Sam raport F8 z innej sesji nie jest podstawą decyzji.
- Wybiera `_root_` z łańcucha rodziców `mainmenu_panel`; wymaga jednego takiego korzenia. Pełne listy dzieci są odczytywane według +0x104 dwukrotnie. Sprawdza brak duplikatów, tablice klas obiektów i wzajemne wskaźniki rodzica. Po przejściu ponownie odczytuje nagłówki korzenia, jego bezpośrednich dzieci i `mainmenu_panel`.
- Rozpoczyna przejście od całego `_root_`, ponieważ wcześniejszy raport wykazał `_tools_dialog_` jako rodzeństwo warstwy menu. Raport wskazuje podłączone `CPdxGuiWindow`, `mainmenu_panel`, kontenery dialogów, ścieżki i wybrane teksty. Nie stwierdza, które okno jest na wierzchu.
- Odrzuca zmienny lub nieczytelny węzeł, niezgodną listę dzieci i cykl. Porównuje też liczbę z pola +0x104 z liczbą kandydatów o danym rodzicu w skanie; różnica oznacza niepełność. Limity: 256 dzieci na węzeł, 3500 węzłów, głębokość 64, 30 sekund i 15000 odczytów po skanie. Migawka nie jest atomowa.
- Obecność w podłączonym drzewie nie dowodzi widoczności, braku zasłonięcia, modalności, aktywności ani fokusu. Inne korzenie i osobne procesy pozostają poza zakresem. Brak jakiegoś okna na liście nie dowodzi jego nieobecności; przy braku potwierdzonej gałęzi menu odczyt nie jest uznany za wynik menu.
- Raport pozostaje lokalny w `build/reports/` i nie zawiera surowych bloków pamięci gry. Starsze wersje EXE pozostają dostępne.

## Weryfikacja przed próbą EU5

Kompilacja x64 bez ostrzeżeń i 110 testów technicznych zakończyły się powodzeniem (`build/reports/self-test-v054.json`). Nowe testy obejmują wybór korzenia przez menu, rodzeństwo dialogu i warstwy menu, pełne listy, licznik zero przy zachowanym wskaźniku, brak dziecka w skanie, zbyt krótki licznik, dwa możliwe korzenie, zmienne pole licznika, zapis JSON i anulowanie. Użyto danych syntetycznych oraz istniejącego testu pamięci własnego procesu. Nie uruchamiano gry i nie zmieniano jej instalacji ani konfiguracji. Odczyt 0.5.4 na EU5 oraz wygoda z NVDA pozostają niepotwierdzone.

Historyczny plan przed próbą F9 został zrealizowany; wynik jest na początku dokumentu. Bieżący następny krok jest w [STATUS.md](../STATUS.md).
