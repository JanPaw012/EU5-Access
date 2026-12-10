# Ponawianie korzeni podczas startu — próba 1 października 2026

## Zmiana i jej podstawa

Użytkownik polecił wykonać kolejną próbę poprawy szybkości dzięki ustalonym mechanizmom GUI. Odczytowo ponownie zweryfikowano instalację i SHA-256 EXE `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`. Nie wywołujemy funkcji silnika ani nie rejestrujemy callbacków; korzystamy z potwierdzonej drogi od tablicy kontekstów do nazwanych kontrolek.

Dotychczas szybka ścieżka wymagała dwóch kontekstów także dla testera. Tymczasem [zapisany pomiar PID 46168](tester-korzen-20260930.md) miał początkowo jeden korzeń przy otwartym testerze; drugi dołączył później. Brak dwóch korzeni od razu uruchamiał szeroki skan, blokujący kolejne próby szybkiego odczytu przez wiele sekund.

Nowa ścieżka dialogu dopuszcza jeden lub dwa **stabilnie odczytane** konteksty. Nadal wylicza wszystkie 16 slotów, wymaga znanych korzeni, wzajemnych relacji i kontenerów dialogowych oraz pełnej dotychczasowej walidacji testera. Odczyt z jednego kontekstu nie pozwala ogłosić menu. Nowy kontekst unieważnia zachowany snapshot przed mową/nawigacją. Menu nadal wymaga obu korzeni oraz wszystkich dotychczasowych bramek etykiet, okien, dialogów i flag.

Po rozpoczęciu odkrywania rdzeń przez najwyżej 10 s ponawia tylko wąskie próby korzeni co około 250–300 ms. W tym czasie nie wykonuje pełnego skanu ani szerokiej diagnostyki ładowania. Jeśli kontekstu nie potwierdzi, pozostaje dotychczasowy skan awaryjny i jego harmonogram. Udane rozpoznanie kończy okres ponawiania; po utracie kontekstu nowy okres pozwala poczekać na przejście GUI. Przy niedostępnej tablicy nowy limit może opóźnić awaryjny skan o 10 s — to świadomy koszt próby, wymagający oceny wyniku.

Nie zmieniono 15-sekundowego oczekiwania proxy. Zmniejszenie tego czasu jest osobnym eksperymentem, ponieważ wcześniejsze awarie startu nie miały wyjaśnionej przyczyny. Nie dodano aktywacji, OCR/paneli, modyfikacji flag ani zależności od procesu pomocniczego. Wczesne rozpoznanie testera może w tej próbie wynikać z jednego korzenia, a zysk po przejściu do menu z ponawiania wąskich odczytów.

## Testy i instalacja

Jeden `build-inprocess.ps1 -SelfTest`: 7 eksportów i systemowy VERSION API, 504 sprawdzenia nawigacji/kontekstu, 19 korzeni — PASS. Nowe sprawdzenia obejmują dopuszczenie stabilnego pojedynczego korzenia tylko dla dialogów, odmowę menu z pojedynczego korzenia, unieważnienie po dołączeniu drugiego oraz odmowę niepoprawnego slotu. Test nawigacji uruchamia rzeczywistą ścieżkę odkrywania bez upoważnienia do szerokiego skanu w procesie bez tabeli EU5: zwraca brak kontekstu, zeruje stary model i nie skanuje sterty.

Testy są techniczne, bez EU5/NVDA. Po sprawdzeniu braku procesu, EXE i manifestu wymieniono tylko własny rdzeń: SHA-256 `01840DEEE7E497573C0752CA00E17CDC3BA5EA18AB37068F2AEF99D632FA0902`. Instalacja została wykonana jeszcze 30 września o 23:58 czasu lokalnego; dokument przygotowano po północy. Kopia poprzedniej DLL i manifestu: `build/inprocess-backups/20260930-235810-899/` (wersja bez OCR/paneli). Proxy oraz dwa pozostałe własne pliki są niezmienione.

Do pojedynczej próby przygotowano `tools/Start-EU5RootRetryTrial.ps1`: kontroluje EXE/rdzeń, wymaga zamkniętej gry i istniejącego Steam, uruchamia ograniczony przechwyt oraz jeden start Steam. **Wywołanie przez asystenta wymaga świeżej jednorazowej zgody terminalowej bez prefiksu**; sam plik nie jest zgodą ani autostartem. Diagnostyczny `Capture-EU5Frames.ps1` otrzymał tę samą świadomość DPI co wcześniej sprawdzony przechwyt całego okna, aby zapisywać fizyczny obszar klienta. Oba skrypty przeszły odczyt składni, bez wykonania startu.

## Próba w EU5 i ocena użytkownika

Po świeżej jednorazowej zgodzie terminalowej, bez reguły prefiksowej, wystartował EU5 PID `35956` o `2026-09-30T22:03:43.0123454Z`, czyli 1 października o 00:03:43 czasu lokalnego. Odczytowy przechwyt trwał 120 s, zapisał 80 klatek pełnego obszaru klienta 3200×2000 w 119 próbkach i sam zakończył działanie. Próbki przy innym oknie na pierwszym planie zostały pominięte. Nie sterował grą. Materiały: [manifest klatek](../build/reports/eu5-frames-35956-134352794230123454-20260930-220343-153/frames.tsv) i [wynik przechwytu](../build/reports/root-retry-capture-20260930-220340-948.out.txt). Log pamięci: `%LOCALAPPDATA%\EU5Access\menu-discovery-35956.txt`.

| Obserwacja | Czas UTC 30 września | Znaczenie |
| --- | --- | --- |
| Klatka 006: ekran startowy, jeszcze bez testera | 22:03:49.281–49.350 | Poprzednia niezależna obserwacja obrazu. |
| Klatka 007: menu z testerem i aktywnym paskiem | 22:03:50.292–50.349 | Tester był już widoczny około 7,3 s po starcie procesu. |
| `root_retry_begin`, następnie `root_tester_confirmed` | 22:03:58.786 / 58.790 | Rozpoznanie testera przez dwa korzenie, bez pełnego skanu (`scanned_bytes=0`). |
| Klatka 016: tester nadal widoczny | 22:03:59.365–59.490 | Obraz potwierdza stan przed Escape. |
| `tester_context_lost` | 22:04:00.311 | Rdzeń odrzucił dotychczasowy dialog. |
| Klatka 017: menu bez testera, z paskiem ładowania | 22:04:00.368–00.488 | Niezależne potwierdzenie przejścia. |
| `root_menu_confirmed` | 22:04:00.417 | Około 106 ms po wykryciu utraty testera; bez pełnego skanu i z kompletem 10 etykiet. |

To czasy **rozpoznania przez rdzeń**, nie pomiar chwili dźwięku NVDA. Klatki z częstotliwością około 1 Hz ograniczają dokładność zdarzenia do przedziału; nie mierzą dokładnego czasu renderowania. Odczyt testera nastąpił około 8,4–9,5 s po jego pojawieniu się na obrazie. Stałe 15 s oczekiwania proxy tłumaczy dominującą część tego opóźnienia; rdzeń zaczął odkrywanie dopiero około 15,8 s po starcie procesu. Nie zmierzono oddzielnie pierwszego wywołania VERSION API ani kosztu kontroli EXE.

Log końcowej mowy zawiera listę 15 elementów z `Kontynuuj`, bez paneli i wyników OCR. Użytkownik oddzielnie potwierdził odsłuch testera, przywrócenie menu po Escape i działanie strzałek. Ocenił oczekiwanie jako być może krótsze, ale **nieznacząco**. Nie przeprowadzano ponownego testu Home/End; ich działanie pozostaje z wcześniejszych prób.

## Wniosek i ograniczenia

Nowy rdzeń działał w tej sesji bez szerokiego skanu i szybko rozpoznał przejście tester → menu. Jednak oba rozpoznania udały się w pierwszej próbie i przy dwóch korzeniach. **Ta sesja nie sprawdza ponawiania przez 10 s ani rozpoznania dialogu z jednego korzenia w grze; nie dowodzi, że właśnie te nowe zmiany skróciły czekanie.** Te gałęzie mają sprawdzenia syntetyczne oraz wcześniejszy pomiar występowania jednego korzenia. Nie ma kontrolowanego porównania A/B ani gwarancji działania przy wszystkich startach, językach i modalnych oknach.

Nie znaleziono w tym etapie gotowego callbacku aktualizacji dostępnego dla DLL, który sam zastąpiłby odkrywanie. Największa pozostała rezerwa dla pierwszego testera to wcześniejsze rozpoczęcie lekkiego odczytu zamiast bezwarunkowej pauzy 15 s. Jej skrócenie wymaga osobnej zmiany proxy i próby startu: zachowania forwardingu VERSION API, unikania pracy w DllMain, ograniczenia obciążenia podczas ładowania oraz utrzymania opóźnionego szerokiego skanu. Nie wykonano ani nie zatwierdzono takiej zmiany w bieżącej próbie.

Etap ponawiania zakończono. Przekazanie obejmuje również znane implementacje akcji, aby dalszą pracę nad aktywacją zacząć od odczytowego powiązania przycisku OK testera z jego modelem i callbackiem; same adresy funkcji nie pozwalają jeszcze bezpiecznie wykonać akcji. Góra/Dół i Home/End zachowują obsługę list, `Ctrl+Shift+F12` zwalnia klawisze dla ręcznego OCR, Enter nadal nie aktywuje.
