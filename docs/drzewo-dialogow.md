# Odczyt drzewa dialogów 0.5.2 — 27 września 2026

## Najnowszy wynik: para A/B przyjęta

Źródła sprawdzone 27 września 2026: `build/reports/20260927-003610-058-visibility-before.json` i `build/reports/20260927-003742-252-visibility-after.json`. Ta sama sesja PID 42900; zgodne powiązanie raportów, start procesu, moduł i SHA-256.

W A przyjęto 27 węzłów, w tym tytuł testera, pełne ostrzeżenie i tekst „OK”, którego rodzicem jest `CPdxGuiUberButton`. Wszystkie te teksty mają ścieżkę w badanej gałęzi. W B przyjęto tylko kontener `0x59EEE7C9000`, o zachowanej tablicy klasy i rodzicu. 26 potomków nie odnaleziono ponownie, nowych węzłów brak. Skan całej pamięci wykazał 2897 kandydatów w A i 2871 w B; w obu stanach wszystkie ponownie odczytano.

To potwierdza użyteczność wyboru kontenera przez łańcuch testera i częściowy odczyt jego struktury. Wspiera hipotezę usunięcia obiektów po zamknięciu. Nie dowodzi pustej tablicy dzieci: gdy skan nie znajduje kandydatów z danym rodzicem, kod nie odczytuje liczby dzieci z kontenera (format długości jest nieznany). Nie dowodzi też braku innego okna, widoczności menu ani możliwości aktywacji „OK”.

Na razie nie powtarzamy próby. Następna praca dotyczy diagnostyki formatu długości tablicy dzieci i walidacji na wielu rodzinach. Poniższe instrukcje opisują ukończoną próbę i historię wersji, nie nowe zadanie użytkownika. W analizie zmieniono tylko dokumentację.

Aktualizacja 0.5.2: próba 0.5.1 wykazała cztery kontenery `_tools_dialog_`. Nowa wersja wybiera ten powiązany łańcuchem rodziców z tytułem testera, następnie weryfikuje relacje dzieci. W B trzyma się tożsamości korzenia A. Brak lub zmiana korzenia nie powoduje zastąpienia go innym o tej samej nazwie. Teraz wykonaj tylko F6 i przekaż raport; pozostaw tester otwarty, bez F7.

Po nieudanym F6 wersji 0.5 przygotowano poprawkę. Teraz wykonaj tylko F6 przy otwartym testerze i przekaż nazwę raportu. W razie niepowodzenia wynik zachowa szczegóły odrzucenia i poinformuje „Nie przygotowano stanu A do porównania… Zapisano diagnostykę”. Pozostaw tester otwarty; nie wykonuj F7. Poniższa pełna procedura A/B wymaga udanego F6.

## Próba użytkownika

1. Zamknij poprzedni prototyp, otwórz `Uruchom-prototyp.cmd`. Tytuł: **EU5 Access 0.5.2**. Potrzebny nowy stan A.
2. Przy otwartym testerze sprzętu przejdź Alt+Tab do prototypu i naciśnij **F6**. Poczekaj na „Zapisano stan A i częściowe drzewo dialogów”. W razie błędu pozostaw dialog otwarty i przekaż komunikat.
3. Wróć do gry i zamknij tester tylko znanym, pewnym sposobem. Jeśli nie masz takiego sposobu, poprzestań na F6. Nie musisz wzrokowo potwierdzać, jakie okno pojawiło się potem.
4. Bez restartowania gry ani prototypu wróć do prototypu i naciśnij **F7**. Teraz także F7 skanuje pamięć; każdy odczyt może potrwać do trzech minut.
5. Oczekuj „Porównano drzewa dialogów A i B…”. Przekaż nazwę zapisanego raportu `visibility-after.json` lub komunikat błędu. Raport A również pozostaw w folderze.

Automatycznie wybierany obszar **Drzewo dialogów** zawiera teksty i nazwy oraz wpisy „Nowo odczytany” i „Nie odnaleziono ponownie”. Strzałki przeglądają listę, Enter przechodzi do szczegółów, Escape wraca do listy. Tab przechodzi między kontrolkami przeglądarki; Ctrl+Tab zmienia obszar. Żaden z tych klawiszy nie aktywuje przycisku gry. Pełne teksty są w szczegółach.

Ostrzeżenie „wynik niepełny” jest w tej wersji oczekiwane także przy poprawnym odczycie drzewa: długość tablicy dzieci nie została jeszcze ustalona. Zerowa liczba wyników nie potwierdza braku otwartego dialogu.

## Metoda i granice

- A i B wykonują świeży skan kandydatów GUI z tablicami klas znanymi z PE. Weryfikowane są nagłówki uruchomionego obrazu, hash obsługiwanej wersji, PID, czas startu i adres modułu. B musi należeć do sesji A.
- W obu stanach heurystyczna walidacja rodziców musi wskazać +0xF0. Dla znanego EXE używamy hipotezy wskaźnika dzieci +0xF8. W A wymagany jeden kontener osiągalny łańcuchem rodziców od tytułu testera; inne kontenery o tej samej nazwie nie przeszkadzają. Potem weryfikowane są relacje w kierunku dzieci. W B wymagany kontener A o zgodnych adresie, tablicy klasy, rodzicu i nazwie. Ponowne użycie adresu z identycznymi polami pozostaje możliwe i niewykrywalne tą metodą.
- Kandydaci na dzieci wynikają z rodziców w świeżym skanie. Odczytany dwukrotnie prefiks tablicy rodzica musi zawierać dokładnie ten zbiór bez duplikatów. Długość prefiksu wynika z liczby znalezionych kandydatów, nie z potwierdzonego pola długości wektora. Dlatego jest to częściowe drzewo wzajemnie zgodnych relacji, nie gwarancja wszystkich dzieci.
- Obiekty są ponownie czytane dwukrotnie; w 0.5.1 wymagane identyczne używane pola: tablica klasy, rodzic, wskaźnik dzieci, 16 bajtów pola nazwy i (dla Textbox) tekstu. Sprawdzane są też klasa i rodzic względem skanu oraz powtarzalność treści ciągów. Po przejściu drzewa następuje kolejna kontrola tych pól, treści ciągów i prefiksów dzieci; odrzucony przodek eliminuje potomków. Migawka nie jest atomowa, zmiany pomiędzy odczytami nadal mogą pozostać niewykryte. Wcześniejsza identyczność całych bloków 0x400 mogła odrzucać obiekty z powodu niepowiązanych zmian; nie potwierdzono, czy spowodowała zgłoszony błąd.
- Limity przejścia: 512 obiektów, głębokość 32, 256 dzieci na rodzinę, 15 sekund i 10000 odczytów. Cykl, niezgodność, niestabilność lub limit powodują pominięcie gałęzi albo odrzucenie niedokończonego drzewa. Cały skan ma dotychczasowe ograniczenia 60 s / 16 GiB i możliwość anulowania.
- Raport zapisuje adres, tablicę klasy, rodzica, nazwę i tekst; nie zapisuje surowych bloków pamięci. Klasa B pochodzi z nowego skanu. Porównanie A/B uwzględnia adres, klasę, rodzica, nazwę i tekst. Zmiana treści tego samego obiektu może dać wpis nowy i nieodnaleziony. Ponowne użycie adresu z identycznymi polami może być niewykrywalne.
- „Nowo odczytany” nie dowodzi utworzenia ani wyświetlenia; „Nie odnaleziono ponownie” nie dowodzi usunięcia. Nie ustalono geometrii, modalności, zasłonięcia, aktywności ani fokusu. Dialogi poza `_tools_dialog_` nie są objęte tym drzewem. Nie wolno wnioskować, że menu jest dostępne, gdy kontener jest pusty.

## Weryfikacja

0.5.2: kompilacja i 82 testy zaliczone (`build/reports/self-test-v052.json`), w tym osiem nowych testów dla wielu kontenerów, wyboru przez rodziców testera, niejednoznaczności, cyklu, zmienionej tożsamości, braku korzenia i zapisu JSON. Raport użytkownika `20260927-003141-323-visibility-before.json` potwierdza cztery nazwy i przerwanie przed badaniem dzieci. Nie potwierdza jeszcze powodzenia poprawki 0.5.2; nie uruchamiano gry podczas prac.

Poprawka 0.5.1: kompilacja bez ostrzeżeń i 74 testy zaliczone (`build/reports/self-test-v051.json`). Sześć nowych sprawdzeń dotyczy ignorowania zmian nieużywanych pól przy zachowaniu kontroli struktury, przejścia drzewa przy takich zmianach, zapisu diagnostyki nieudanego A oraz wymogu tytułu testera w drzewie przed odblokowaniem F7. Próba użytkownika 0.5 zakończyła się odrzuceniem A; raport błędu utracił wcześniejsze uwagi. Konkretna przyczyna pozostaje nieznana. Nie wykonywano próby 0.5.1 na EU5.

Kompilacja x64 z ostrzeżeniami jako błędami i 68 testów zaliczone (`build/reports/self-test-v05.json`). Dziesięć nowych sprawdzeń obejmuje wzajemną relację i tekst, niepełność wyniku, błędną tablicę dzieci, zmienioną klasę i rodzica, utratę przodka, porównanie braku/nowego elementu, serializację i anulowanie. Testy używają danych syntetycznych; zestaw obejmuje też odczyt własnego procesu. Nie uruchamiano EU5 ani nie zmieniano instalacji lub konfiguracji. Nie potwierdzono jeszcze działania 0.5 na grze ani wygody z NVDA.

Następny krok: jedna para A/B wersją 0.5 i analiza, czy tytuł testera należy do odczytanego drzewa A oraz jakie teksty i relacje pozostają lub pojawiają się w B.
