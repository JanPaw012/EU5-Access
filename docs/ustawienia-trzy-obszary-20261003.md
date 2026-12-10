# Ustawienia: trzy obszary, 3 października 2026

Użytkownik zlecił obsługę panelu z trzema obszarami Tab/Shift+Tab: zakładki, konkretne ustawienia i przyciski zapisu. Badanie i implementacja dotyczą zgodnego EXE SHA256 C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF w `C:\Program Files (x86)\Steam\steamapps\common\Europa Universalis V`. To nie jest deklaracja innych wersji lub języków.

## Pochodzenie i obserwacje

W nadal działającej sesji PID1568/creation134354520002745593 użytkownik otworzył Ustawienia i przełączał kategorie dotychczasową metodą OCR, bez zmiany wartości. Sondy były krótkie, tylko odczytowe, bez wywołań gry, konfiguracji lub prywatnych pól konta. Odczytano publiczne definicje GUI i przeprowadzono celowaną Ghidrę 12.1.4 zgodnego EXE w istniejącym projekcie TEMP, bez kopiowania gry ani pełnej autoanalizy.

- Siedem rzeczywistych zakładek: Grafika, Mapa, Gra, Sterowanie, Ustawienia sterowania, Interfejs, Dźwięk. Model Window1491/650F480, interface650ED88; Page1490/650FFD0. Selected pointer60 i flag40 muszą wskazać dokładnie jedną stronę należącą do wektora68. Group1489 i Entry1532 wiążą rzeczywiste kontrolki z CPdxSetting.
- Dźwięk: produkcyjny odczyt7zakładek,19wierszy (4grupy+15ustawień),2footerbuttons. Aktualne typowane wartości i zakresy, zależnie wyłączona intensywność muzyki; obie listy wyboru mają6lokalizowanych opcji. Grafika:41wierszy; Ustawienia sterowania:grupa+3złożone zestawy przypisań, nie3indywidualne skróty. Każdy pomiar potwierdził wszystkie7bindingów zakładek,2footerbindingi i surface.
- Odrzuć ma Restore2BA55E0, Zapisz/Zamknij SaveAndClose2BA56A0. Zakładki OnClick2BA5430. Wiązania sprawdzają dokładną compiledexpression, jedną zależność modelu i fizyczne dziedziczenie typedcontextu. Tag0/1 nie odczytuje nieaktywnej unii getter+28. Dynamiczne/mieszane/dodatkowe akcje odrzucane.
- Pierwszy loader odrzucał pustego potomka tekstowego footer1/2. Rzeczywisty podpis jest w0/2; poprawka potwierdzona produkcyjnie. Lista rozdzielczości wymagała usunięcia rzeczywistego stylu U+0015 `X; ` ... U+0015 `!`; zachowano ścisłe klucze/cache/model. Końcowy odczyt potwierdził14wariantów, bez zmiany rozdzielczości.
- Próba odwrotna po użytkowym zamknięciu Ustawień: to samo window213a9cb5400, model213a9f9ca20, low20flags4018 zamiast4000; model pozostaje, ale okno jest ukryte, a świeże menu rozpoznane. Sama obecność modelu/tekstu nie wystarcza. Raport `build/reports/settings-closed-1568-20261003.txt`.

Raporty źródłowe: `build/reports/settings-gui-contract-20261003.md`, `settings-static-contract-20261003.md`, `settings-state-cache-contract-20261003.md`, `settings-fresh-formatter-contract-20261003.md` i powiązane z nimi instrukcje/Ghidra. Odczyty produkcyjne: `settings-bindings-choices-audio-1568-20261003.txt`, `settings-production-graphics-1568-20261003.txt`, `settings-production-bindings-page-1568-20261003.txt`, `settings-resolution-final-1568-20261003.txt`.

## Obsługa i potwierdzenie

Tab/Shift+Tab cyklicznie przechodzą między trzema obszarami. Każdy zachowuje własną pozycję. Góra/Dół i Home/End zmieniają wyłącznie wybór dostępności w bieżącym obszarze. Enter w zakładkach uruchamia rzeczywisty OnClick; wynik wymaga świeżej wybranej strony. Nawigacja obejmuje logiczne wiersze poza viewportem, bez zgadywania współrzędnych i bez natywnego Tab/Enter EU5.

Lewa/Prawa zmieniają suwak o rzeczywisty krok modelu w jego min/max; Enter otwiera standardowy edytor liczbowy Windows. Spacja lub Enter przełącza zwykły checkbox. Enter na wspieranej liście wyboru otwiera standardową listę Windows z lokalizowanego cache, sprawdzoną przeciw kluczom i właścicielowi setting. Edytory i settery działają na przechwyconym wątku HWND wewnątrz DLL. Zapis edytora ma osobny świeży commit; Escape w edytorze anuluje. Kontrole fokusu, pauzy, generacji, strony/wiersza, enabled/ShouldShow/IsBlocked i modalności ponawiane przed setterem. Brak automatycznego retry.

Bool36C9AC0, int74E4B0, float74E6A0 i zweryfikowane enum+80=36CDBE0 wykonują operację1, zamiast surowych zapisów pamięci. Wynik wymaga dokładnej zgodności typowanego pending z żądaną wartością; przy natychmiastowym zastosowaniu także current. B0 jest bajtem:0natychmiast,1przy zapisie,2po restarcie. Scalarformatter7938B0 na HWND korzysta z rzeczywistego szablonu setting130 i świeżego float; jego własny PdxString wynik zwalniany gameallocator5B09350. Nie zgadywać skali %/ms. Stamp wyniku ma ścisłą tożsamość/wartość i5sważności; kontroler ponawia odczyt przed mową. Przy braku formattera czeka na aktualny podpis GUI, a przy tej samej zaokrąglonej prezentacji odczytuje potwierdzoną surową wartość/range.

Odrzuć wykonuje native Restore; HasChanged2B9C950 na HWND potwierdza po callbacku zgodność pending/current/saved dla całego grafu. Przed mową ponownie sprawdza się ten sam graf i wszystkie rozpoznane warianty scalar/enum także niewybranych stron. Nietypowe warianty pokrywa ograniczona czasowo obserwacja zbiorcza, nie ich indywidualny reader. SaveAndClose wykonuje natywne Apply i Hide; komunikat końcowy wymaga ukrycia tego samego okna i rozpoznanego menu. Nie wykonano osobnego dowodu zawartości pliku konfiguracji.

Escape w samych Ustawieniach wyłącznie objaśnia przyciski. Krzyżyk może otwierać osobny modal Save/Discard/Cancel; nie uruchamiamy automatycznego zapisu ani tego nieobsługiwanego widoku. Odrzuć przywraca wartości, ale nie zamyka panelu; potem Zapisz/Zamknij kończy widok.

## Testy, instalacja i granice

Jeden wspólny przebieg: content106, keyboard313, binding/value165, transport169 PASS oraz Core-Werror. Testy syntetyczne nie uruchamiały EU5, NVDA, setterów ani konfiguracji. Późniejsze doprecyzowanie komunikatów niespieranych typów: ponowny content106PASS i buildCore, bez ponawiania niezmienionych pozostałych testów. Nie powtarzano proxy/startupu/pełnego skanu.

Po potwierdzeniu użytkownika zamknięta gra została ponownie sprawdzona przez updater, podobnie EXE i manifest4. Zainstalowano wyłącznie Core **E0FC2432F33487E623D07876337662A07D8B426E9AD693560DE8FD7DEDA0014B**. Kopia poprzedniego sprawdzonego Core10E i manifestu: `build/inprocess-backups/20261003-013240-993/`. Proxy2s/60s narrow, NVDAController i licencja bez zmian. Zwykła dostępność nadal wewnątrz procesu, bez OCR/news/stałego pomocnika.

Pierwszy zakres aktywnej edycji: scalar float/int, zwykły bool i20dowiedzionych enumVT. String/callback, wektory, złożony preset, colorblind i przypisania skrótów pozostają jawnie odczytowe: nazwa i dostępny publiczny podpis z informacją o braku edycji, bez deklaracji pełnej struktury lub wartości złożonej kontrolki. Toolbar zapisu/wczytania profilu przypisań i jego modal nie są jeszcze częścią obsługi. Nie deklarować pełnej dostępności wszystkich kontrolek; inne kategorie i dodatkowe okna wymagają prób. Ocena użytkownika obejmuje poniższą sesję Dźwięku. Przechwytywanie klawiszy dotyczy gotowego, rozpoznanego widoku przy fokusie EU5; pauza, utrata fokusu, nieprawidłowy snapshot i własny edytor oddają klawisze zgodnie z istniejącymi bramkami.

## Udana próba użytkownika

Po świeżej jednorazowej zgodzie terminalowej bez prefix_rule uruchomiono PID46388/creation134354577208500984 o23:35:20.850 UTC2października (01:35 lokalnie3października). Bez pomocnika lub capture. Użytkownik potwierdził kolejno:

- „Odczyt obszarów i opcji dźwięku działa” — Tab/Shift+Tab, wybór Dźwięku Enterem i odczyt opcji.
- „Zmiany, komunikaty i przywrócenie działają” — zmiana suwaka Lewą, odczyt nowej wartości, Odrzuć i powrót pierwotnej głośności.
- „edytor liczbowy działa” — standardowy edytor liczby i jego zapis. Instrukcja próby proponowała0,8; odpowiedź nie potwierdzała osobno dokładnej zapowiedzi80%.
- „Odczyt zmienia stan i potwierdza wartość” — Spacja na checkboxie dźwięku gry wieloosobowej.
- „Lista działa, odczyt potwierdza profil” — standardowa lista Profil dźwięku i odczyt wybranej wartości.
- „Wszystko zadziałało” — końcowe Odrzuć, następnie End→Enter na Zamknij, potwierdzenia i powrót działających strzałek menu.

Własny końcowy log: `build/reports/social-profile-activation-46388-20261002-235047.txt`; odpowiadający mu odczyt menu: `social-profile-menu-discovery-46388-20261002-235047.txt`. Prefiks nazwy pliku pochodzi ze starszego narzędzia, lecz treść dotyczy tej próby Ustawień. Raporty nie zawierają danych konta. Nie było pełnego skanu w zapisanych logach.

Wszystkie callbacki wykonano na40860, zgodnym z przechwyconym wątkiem HWND. Edycje ID73 kończyły się result10, a tab/Restore/SaveClose result7. Suwak token6–8:16–31ms; tab dispatch47–110ms. Edytory token10/13/14 pokazują odpowiednio11016/11000/2140ms, ponieważ czas obejmuje otwarty edytor i decyzję użytkownika; nie jest to sam czas transportu. Zapis edytora zachowuje odrębną świeżą kontrolę przed setterem. Statyczna analiza i testy pokrywają formatter oraz awaryjny odczyt wartości; nie wywoływano każdej gałęzi awaryjnej w próbie użytkownika.

Końcowy Restore token15 o23:49:59.963 UTC miał wiek62ms/result7. SaveClose token16 o23:50:05.191 UTC miał wiek219ms, native dispatch47ms, expired_reason0/result7. Znacznik `settings_save_close_menu_recognized` o05.277 potwierdził ukrycie tego samego panelu i rozpoznane menu **86ms później**. Wywołanie formattera i typowane potwierdzenie wartości wynikają z ukończonej ścieżki edycji; odsłuch wartości potwierdził użytkownik. Nie zapisano osobnego obrazu ani treści wyniku formattera w logu.

Przed końcowym SaveClose użytkownik wykonał Odrzuć, przywracając wartości sprzed próby. Nie badano trwałego zapisu zmienionej konfiguracji na dysku ani ustawień wymagających restartu. Nie jest to potwierdzenie wszystkich kategorii, typów lub języków.

Etap trzech obszarów i podstawowych kontrolek zakończony; EU5 pozostaje uruchomiona. Kod i DLL po próbie niezmienione, końcowa dokumentacja bez dodatkowych testów, instalacji lub startów. Jeden następny krok: ustalić rzeczywisty model i kontrolowaną edycję złożonego presetu Grafiki. Każdy kolejny start przez asystenta nadal wymaga świeżej jednorazowej zgody terminalowej bez prefix_rule.
