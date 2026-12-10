# Widoczność okien menu — pomiar 0.5.5

Aktualna wersja do następnej próby to **0.5.6** z [osobnym odczytem +0xD8](odczyt-d8.md). Poniżej zachowano metodę i historię pomiaru 0.5.5.

## Aktualny wynik — 27 września 2026

Pełna, potwierdzona przez użytkownika sekwencja menu → Ustawienia → menu została przeanalizowana w [wyniku serii A/B/C](wynik-widocznosci-20260927.md). Okno `jomini_settings_window` miało odwracalną zmianę +0xD8 (`0x18 → 0x00 → 0x18`); automatyczna lista zawierała zero hipotez, ponieważ filtr nie przyjmuje dwubitowej zmiany i w raportach brak tego offsetu dla jednej kontroli. Jest to kandydat pola stanu okna, nie rozpoznana flaga widoczności. Obecnie nie ma nowej funkcji ani kolejnego klawisza do sprawdzenia. Poniższa instrukcja opisuje działanie zachowanego prototypu 0.5.5 i wcześniejszy przebieg pomiaru.

## Wcześniejszy wynik stanu A — 27 września 2026

Zapisany raport `build/reports/20260927-144731-185-window-visibility-A.json` został sprawdzony lokalnie. Ma `Complete=true`, użyteczny snapshot A, znany SHA-256 EXE i pełne drzewo 2315 węzłów bez odrzuceń. Użytkownik niezależnie potwierdził przez OCR/Viewpoint, że podczas F10 na ekranie było menu główne bez otwartych Ustawień. To potwierdzenie dotyczy stanu A, a nie rozpoznania pola widoczności w pamięci.

Pięć obiektów zachowało stabilną tożsamość. `jomini_settings_window`, `login_window` i `achievements_window` mają tę samą tablicę klasy, wspólnego rodzica i rozmiar odczytu 0x300; `mainmenu_panel` i `windows_layer` odczytano do 0x400. Trzy okna mają 597 wspólnych pozycji kandydatów skalarów. Stan A nadaje się do porównania z B w tej samej sesji. W chwili analizy gra PID 24280 i prototyp 0.5.5 nadal działały. Nie wykonano nowego odczytu procesu ani testu NVDA; przeanalizowano tylko zapisany raport.

W tej wcześniejszej sesji planowano potem F11 przy otwartych Ustawieniach. Następne naciśnięcie F10 zastąpiło jednak punkt odniesienia stanem już otwartego okna, więc tamta seria nie była pełnym testem menu → Ustawienia → menu. Nowsza poprawna seria jest opisana wyżej.

## Co wiadomo przed pomiarem

Raport `build/reports/20260927-142039-520-scene-tree.json` z 27 września 2026 potwierdza pełne połączenie `mainmenu_panel` z `_root_` oraz dziewięć okien `CPdxGuiWindow` pod `windows_layer`. Wśród nich są `jomini_settings_window`, `login_window` i `achievements_window`. Raport zapisuje nazwy, klasy, rodziców i liczby dzieci, lecz **nie zapisuje pól widoczności**. Nie można z niego odróżnić okna wyświetlonego od gotowego, ale ukrytego.

W definicji `game/main_menu/gui/frontend_mainview.gui` tej instalacji `mainmenu_panel` ma `visible_at_creation = no` (wiersz 389), a `settings_button` wywołuje `[FrontEndMainView.OnSettings]` (wiersze 772–778). Definicje GUI zawierają też warunki `visible` oraz alpha. Są to informacje o możliwościach interfejsu, a nie odczyt bieżącego stanu. Nie znaleziono pewnego skrótu klawiaturowego otwierającego i zamykającego Ustawienia z menu.

CK3-access stosuje pomiar odwracalnej zmiany tego samego okna: zamknięte → otwarte → zamknięte (`.reference/CK3-access/tools/ck3/derive.py`, wiersze 722–799). Offsety CK3, m.in. +0xD0 i +0x108, oraz jego bit ukrycia nie są dowodami dla EU5. Poprzedni pomiar EU5 F6/F7 obserwował tester sprzętu, którego potomkowie znikali po zamknięciu. Dodatkowo filtr `Visibility.Stable` mógł pominąć 32-bitową wartość float jako „podobną do wskaźnika”. Dlatego jego zero zmian nie rozstrzyga pola widoczności.

## Próba A/B/C

Nowa diagnostyka ma porównać **te same prealokowane obiekty w jednej sesji**: A przy menu, B po pewnym otwarciu Ustawień, C po ich zamknięciu i powrocie do menu. Mierzy `jomini_settings_window`, `mainmenu_panel`, `windows_layer` oraz dwa okna kontrolne tej samej klasy co badane okno: `login_window` i `achievements_window`. Każdy odczyt ma sprawdzać PID, start procesu, bazę modułu, hash EXE, nazwę, rodzica i tablicę klasy. Raporty zapisują jedynie wybrane, stabilne wartości skalarne z ograniczonego zakresu obiektu, a nie surowe bloki pamięci.

F10 wykonuje nowy skan i kalibrację drzewa, wymaga technicznie pełnego wyniku oraz dwóch zgodnych odczytów pięciu obiektów. Rozmiar odczytu każdego obiektu jest ograniczony do 0x400 bajtów i nie przekracza adresu następnego znalezionego obiektu GUI; trzy okna tej samej klasy mają wspólny rozmiar. F11 i F12 wracają tylko do zapisanych adresów, dwukrotnie je sprawdzają w odstępie co najmniej 300 ms i odrzucają zmianę tożsamości. F10 może potrwać do trzech minut; F11/F12 zwykle powinny być krótsze. Wynik techniczny `Complete=true` oznacza ukończenie tych sprawdzeń, nie dowód aktualnego ekranu.

Kandydat pola powinien zmienić się w B i wrócić do wartości A w C, przy stałości porównywalnych okien kontrolnych. Nawet taki wynik pozostaje **hipotezą**: może odzwierciedlać animację, fokus, stan modalny lub inną zmianę. Wymaga powtórzenia i sprawdzenia niezależnego stanu okna. Samo alpha, podłączenie w drzewie lub obecność tekstu nie dowodzi widoczności, zasłonięcia ani gotowości do aktywacji.

Prototyp tylko odczytuje pamięć. Nie otwiera Ustawień, nie klika i nie wysyła klawiszy do gry. Przejście A→B→C wolno wykonać tylko wtedy, gdy użytkownik ma pewny sposób otwarcia i zamknięcia Ustawień. Jeśli go nie ma, nie zgadywać klawisza ani miejsca na ekranie. Odczyt A może wtedy służyć do sprawdzenia samej diagnostyki; B i C pozostają niewykonane.

Użytkownik wskazał, że może spróbować użyć OCR/Viewpoint do jednorazowego przejścia między stanami. To pomoc przy eksperymencie, a nie źródło docelowego odczytu menu; nazwy i stany w prototypie nadal mają pochodzić z pamięci bez OCR. Próby B i C zależą od pewności, że rzeczywiście otwarto i zamknięto Ustawienia.

## Instrukcja zachowanego prototypu 0.5.5

Po zamknięciu starszego prototypu uruchom `Uruchom-prototyp.cmd`. Tytuł powinien zawierać **EU5 Access 0.5.5**. Jeśli EU5 jest już uruchomione przy menu, przejdź Alt+Tab do prototypu i naciśnij **F10**. Odczyt A może potrwać do trzech minut. Oczekiwany komunikat ma potwierdzić zapis stanu A albo podać konkretną przyczynę jego odrzucenia. Przekaż nazwę raportu `window-visibility-A.json`; na tym etapie nie trzeba wykonywać F11.

Po analizie A, jeśli masz pewny sposób, otwórz Ustawienia w grze, nie zamykając ani nie restartując gry i prototypu. Wróć Alt+Tab do prototypu i naciśnij **F11**. Po zakończeniu, znanym sposobem zamknij Ustawienia i wróć do menu, następnie w prototypie naciśnij **F12**. Przekaż nazwy raportów B i C oraz to, jakie okno rzeczywiście udało się otworzyć. Nie musisz diagnozować pamięci ani przyczyny ewentualnego błędu.

W obszarze „Widoczność okien — diagnostyka A/B/C” strzałki przeglądają wyniki, Enter przechodzi do szczegółów, Escape wraca do listy. To wyłącznie przegląd raportu, bez aktywacji gry. Wyniki są lokalne w `build/reports/`.

Kompilacja x64 z ostrzeżeniami traktowanymi jako błędy oraz 126 testów technicznych przeszły pomyślnie (`build/reports/self-test-v055.json`). Testy obejmują syntetyczną sekwencję A/B/C, odrzucenie zmiany sesji, kontroli i tożsamości, filtrowanie znanych pól strukturalnych oraz zapis JSON. Podczas przygotowania nie uruchamiano EU5. Później użytkownik wykonał pełną serię A/B/C; jej analiza znajduje się na początku dokumentu. Ocena NVDA dla obsługi menu pozostaje niewykonana.
