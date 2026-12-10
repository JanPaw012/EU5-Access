# EU5: skorelowany pomiar ładowania, testera i odsłoniętego menu — 30 września 2026

## Zakres i źródła

Pomiar dotyczył `eu5.exe` o długości 142 660 216 B, FileVersion 1.0 i SHA-256 `C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF`, sprawdzonych przed próbą. Po jednej osobnej zgodzie terminalowej uruchomiono EU5 przez Steam jako PID `44656`. Własna DLL działała wewnątrz gry; tymczasowe narzędzia diagnostyczne tylko odczytywały stan. Nie użyto ich jako części zwykłej dostępności.

- [Klatki co około sekundę i ich czasy](../build/reports/eu5-frames-44656-134352059658864027-20260930-013928-126/frames.tsv): 172 zapisane obrazy, sześć pominiętych próbek przy innym oknie na pierwszym planie. Te JPEG obejmują tylko lewy górny fizyczny wycinek 1600×1000, ale mieszczą tester i pasek ładowania.
- [Odczyt pięciu obiektów paska](../build/reports/eu5-gui-loading-44656-134352059658864027-231343609.tsv) i [odczyt kontenerów dialogów](../build/reports/eu5-gui-dialogs-44656-134352059658864027-231343609.tsv): poprawiona sonda zewnętrzna miała 355 próbek co około 0,5 s. Nagłówek raportu zastrzega, że to wzorce strukturalne, a nie samodzielny pomiar widoczności.
- [Pełny obraz klienta EU5 3200×2000](../build/reports/eu5-whole-window-44656-134352059658864027-20260930-014713-079.png) i [niezależny zrzut ekranu](../build/reports/eu5-whole-window-44656-134352059658864027-20260930-014713-079.screen.png) z `01:47:13 UTC`, po zakończeniu ładowania i zamknięciu testera. Obrazy pokazują ten sam układ; mała biała nakładka przy górnej krawędzi występuje tylko w zrzucie ekranu, dlatego do inwentaryzacji użyto czystego obrazu okna.
- Wewnętrzny `%LOCALAPPDATA%\EU5Access\menu-discovery-44656.txt` zapisuje chwile odkrycia testera i powrotu menu. To ślad techniczny; odsłuch użytkownika opisano osobno.

## Zależność obrazu od sondy

| Zdarzenie | Obraz, granica UTC | Odczyt struktury UTC | Ocena |
| --- | --- | --- | --- |
| Przejście z ekranu startowego do menu i paska | Ostatni ekran startowy: klatka `033` o `01:40:01.612`; pierwsze menu z paskiem: `034` o `01:40:02.666`. | `ACTIVE` od `01:40:02.881`. | Zgodność w granicy próbkowania. Klatka `035` ma na chwilę pusty prostokąt paska, więc nie zakładamy, że napis był czytelny w każdej klatce. |
| Tester sprzętu | Widoczny pierwszy raz w `035` o `01:40:03.679`, ostatni raz w `043` o `01:40:11.812`; niewidoczny w `044` o `01:40:12.814`. | Jedno dziecko `_tools_dialog_` od `01:40:02.881` do `01:40:12.180`, zero od `01:40:12.690`. | Odwrotna zmiana drzewa i klatek wiąże to okno z testerem; sama obecność dziecka nie wystarczałaby do ustalenia widoczności. |
| Gotowość zasobów | Napis „Wczytywanie…” widoczny jeszcze w `076` o `01:40:45.114`; od `077` o `01:40:46.121` widać „Zasoby gry…”. | `READY` od `01:40:45.939`. | Zbieżność z przejściem obrazu. |
| Zniknięcie paska | Pasek jeszcze w `081` o `01:40:50.167`; brak od `082` o `01:40:51.173`. | `ABSENT` od `01:40:50.992`. | Zbieżność w granicy około jednej sekundy. |

Poprawka porównywania pięciu dokładnych nazw obiektów w zewnętrznej sondzie została tym samym sprawdzona w żywym procesie. Sonda zgłosiła `UNKNOWN` przed osiągnięciem panelu, a potem `ACTIVE`, `READY`, `ABSENT` w kolejności zgodnej z klatkami. To nie dowodzi niezawodności dla wszystkich wariantów EU5; jej odczyt tekstu nadal korzysta z ustalonego dla tej wersji układu pól. Panel i podłączone obiekty mogą istnieć przed widocznym menu. W rdzeniu nadal potrzebne są osobne bramki dla testera, paska i odsłoniętego menu.

## Zachowanie rdzenia i sporadyczny brak listy

W PID `44656` pierwszy pełny skan rdzenia zaczął się o `01:39:41.902 UTC` i nie znalazł gotowego menu. Drugi zaczął się o `01:39:54.898`, potwierdził tester o `01:40:10.862` po około 16 s i znalazł wtedy tylko dziewięć z dziesięciu przycisków. Po zamknięciu testera rdzeń zapisał `tester_context_lost` o `01:40:12.390` i `tester_cache_menu_confirmed` o `01:40:12.493`, już z dziesięcioma przyciskami, dziesięcioma etykietami i znaną dokładną parą `settings+0xD8=0x00004018`, `achievements+0xD8=0x00024018`. Było to około 38,5 s przed wizualnym zniknięciem paska, bez kolejnego pełnego skanu. Użytkownik **potwierdził słuchowo**, że lista i strzałki działają na czystym menu; po zamknięciu testera usłyszał też automatycznie „Wczytywanie zasobów gry w toku”, bez ręcznego przechodzenia do tej pozycji. Nie mierzyliśmy dokładnego początku wypowiedzi ani chwilowego stanu każdego przycisku.

W dwóch wcześniejszych uruchomieniach tej samej DLL lista nie wróciła mimo potwierdzonego testera i pełnego odkrycia dziesięciu przycisków. W logach PID `43088` pozostała dokładna para `0x00004018/0x81A24018`, a w PID `47272` para `0xFF004018/0x00024018`. Użytkownik niezależnie potwierdził przez OCR **czyste menu bez ładowania lub nakładki oraz brak listy przez kilkadziesiąt sekund** w obu przypadkach. Przyczyną odmowy było `menu_context_blocked` na tych dwóch wcześniej nieznanych parach, a nie brak podpisów. Udana próba PID `44656` użyła znanej pary i dlatego nie sprawdza poprawki dla tamtych dwóch.

Do odczytowego `read_menu` dodano wyłącznie te dwie dokładne pary. Nie zastosowano maski bitowej ani reguły ogólnej widoczności; testy negatywne odrzucają warianty z innymi dolnymi słowami i mieszaną parę. Jeden `build-inprocess.ps1 -SelfTest` zaliczył siedem eksportów i 424 sprawdzenia syntetyczne. Po zamknięciu EU5 zainstalowano tylko własną `EU5AccessCore.dll` SHA-256 `FB1FD3D3867E8926BB60DA642775078B23C5047165462277872245440A29BC2E`, zgodną z buildem i manifestem. Poprzedni rdzeń i manifest zachowano w [kopii do wycofania](../build/inprocess-backups/20260930-035309-674/). Nowa DLL **nie była jeszcze sprawdzona w uruchomionej grze ani odsłuchowo**. Enter pozostaje bez aktywacji.

## Pozostałe elementy menu widoczne na pełnym obrazie

Pełny obraz potwierdza wizualnie, poza dziesięcioma głównymi przyciskami, wersją i sumą kontrolną: status **„Nie zalogowano się”**; dwa obramowane, wyglądające na przyciski elementy **„Stwórz konto”** i **„Zaloguj się”**; dwie małe niepodpisane ikony w panelu konta; trzy dolne kafle z obramowanymi wezwaniami **„VIEW ROADMAP”**, **„LEARN MORE”** i **„AVAILABLE NOW”**; oraz trzy niepodpisane ikony na prawym brzegu. „THE GRAND VOYAGE DISCORD Q&A” jest tytułem środkowego kafla, a nie osobno potwierdzonym przyciskiem „Discord”. Starszy odczyt struktury znalazł podpisane obiekty „Stwórz konto” i „Zaloguj się”, lecz obecny obraz sam nie łączy pikseli z konkretnymi kontrolkami GUI i nie dowodzi ich aktywności. Kafle i ikony nie zostały dodane do listy NVDA ani aktywacji.

Przyczyną wcześniejszego kadrowania była wirtualizacja DPI w procesie przechwytu: Windows podawał 1600×1000 jednostek logicznych dla fizycznego ekranu 3200×2000. Jednorazowe [narzędzie pełnego okna](../tools/Capture-EU5WholeWindow.ps1) ustawia świadomość DPI w swoim wątku przed pobraniem geometrii, zapisuje `PrintWindow` i — gdy EU5 jest na pierwszym planie — niezależne `CopyFromScreen`. Nie pozostawia procesu w tle. Starsze JPEG pozostają prawidłowym zapisem lewego górnego fragmentu, lecz nie podstawą do oceny całego menu.

## Jeden następny krok

Przy następnym osobno dozwolonym uruchomieniu sprawdzić, czy nowa DLL przywraca listę po zamknięciu testera i zapisuje dokładną parę kontekstu, szczególnie jeśli ponownie wystąpi `0x00004018/0x81A24018` albo `0xFF004018/0x00024018`. Nie uruchamiać gry automatycznie; samo rozpoznanie faz paska nie uzasadnia jeszcze pominięcia pozostałych bramek widoczności.
