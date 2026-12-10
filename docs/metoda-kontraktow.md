# Badanie wspólnych mechanizmów i indeksowanie kontraktów

Przyjęte 18 października 2026. Procedura rozwija [AGENTS](../AGENTS.md);
nie rozszerza zlecenia, zgód ani zakresu działających funkcji.
[Mapa kontraktów](kontrakty-wspolne.md) pokazuje zależności,
[indeks API](api-index.md) prowadzi do kodu i raportów poszczególnych okien.

## Co nazywamy kontraktem

Kontrakt określa, jak odnaleźć i zweryfikować obiekt, pod jakimi warunkami
wolno go odczytać lub użyć, kto posiada pamięć i jak potwierdzić wynik.
Obejmuje także odmowę, przerwanie i powrót. Sam adres, nazwa RTTI,
podpis GUI lub prototyp funkcji nie stanowią kompletnego kontraktu.

Wspólny mechanizm ma ten sam uzasadniony zestaw warunków w określonej
rodzinie zastosowań. Podobne kontrolki mogą wymagać różnych modeli,
zdarzeń, wątków i potwierdzeń; wtedy zapisujemy osobne warianty.
Mapa dokumentuje również wspólne wymagania realizowane w kilku modułach.
Identyfikator kontraktu nie oznacza istnienia jednego wspólnego API w kodzie.

## Przebieg pracy nad jedną funkcją

1. Przeczytaj STATUS, odpowiedni wpis mapy zależności i sekcję indeksu API.
   Wybierz jeden sprawdzalny wynik, np. odczyt wartości albo otwarcie i powrót.
   Sprawdź istniejące dowody i późniejsze poprawki przed nowym badaniem.
2. Zapisz brakującą wiedzę: model, ścieżka GUI, stan, ABI, wątek, własność
   lub potwierdzenie skutku. Oddziel czysty odczyt od wywołania gry.
   Dla nowego okna najpierw rozpoznaj minimalne otwarcie i potwierdzony powrót.
3. Jeśli luka wymaga analizy kodu gry, wybierz konkretne funkcje zgodnego EXE
   w istniejącym projekcie Ghidry w TEMP. Powiąż definicję GUI, rejestrację,
   model i konsumenta; istotne wnioski sprawdź instrukcjami oraz pomiarem.
   Oznacz źródła osobno. Nie uruchamiaj pełnej autoanalizy na zapas,
   nie kopiuj gry ani zdekompilowanych ciał do dokumentacji projektu.
4. Opisz kontrakt i jego granice według pól poniżej. Niepewność pozostaje
   jawną luką; nie zastępuj jej dawnym adresem, tekstem lub zgadywaniem.
5. Sprawdź możliwość współdzielenia na odpowiednio różnym istniejącym
   przykładzie. Najpierw wykorzystaj jego wcześniejsze dowody. Nową próbę
   wykonuj tylko tam, gdzie rozstrzyga brakującą własność; dla stanu uwzględnij
   próbę odwrotną. Nie wymagaj każdego kraju lub kategorii. Jeden przykład
   potwierdza tylko własny zakres; bez drugiego nie ogłaszaj uogólnienia.
6. Wydziel wspólny kod dopiero po potwierdzeniu wspólnych warunków i w ramach
   zlecenia. Specyficzne bindery, modele i ACK pozostają wariantami. Samo
   podobieństwo implementacji nie uzasadnia rozbudowy infrastruktury.
7. Uzupełnij jeden raport właścicielski, krótki wpis indeksu API i właściwe
   zależności w mapie. Po etapie zapisz wynik i jeden następny krok w STATUS.
   Nowe trwałe reguły trafiają do AGENTS, zmiany obsługi do uzgodnień UI.

Zmiana samej dokumentacji wymaga przeglądu treści i odnośników, bez testów,
nowej dekompilacji lub uruchamiania gry. Przy zmianie kodu dobieraj minimalne
konieczne sprawdzenia według rzeczywiście dotkniętych zależności.

## Od deklaracji GUI do kontraktu DLL

Procedura przyjęta24 października2026 na podstawie badań CK3 Access i EU5.
Pierwszy zakres wdrożenia obejmuje dziewięć prostych przycisków menu oraz
Wstecz w Twórcach; [raport właścicielski](podpisy-przyciskow-wdrozenie-20261024.md)
określa kod, dowody i bieżące luki. Datowane eksperymenty pozostają źródłami,
a wspólne narzędzie i profile obsługują następne porównania.
Procedura offline jest niezależna od wyboru czytnika w DLL. Przygotowanie
profilu lub porównania nie zobowiązuje do zastępowania działającej ścieżki;
zmiana runtime wymaga własnego uzasadnienia i sprawdzeń.

1. **Deklaracja i pochodzenie.** Wskaż instalację i wersję EXE, jawny zestaw
   plików GUI, profil okna oraz istniejącą próbkę. Zapisz hashe narzędzia,
   źródeł i próbki. Sprawdź licencję oraz zależności przejmowanego parsera;
   nie uruchamiaj referencyjnego discovery ani skryptów bez przeglądu.
2. **Rozwinięcie.** Rozwiń dziedziczenie, `using`, `block` i nadpisania
   we wskazanym zestawie plików. Profil wyznacza kotwice, dopuszczone klasy,
   granice poddrzewa i publiczne pola. Nieznany szablon/typ, duplikat definicji
   lub niedomknięta deklaracja daje jawną odmowę. Nie oceniaj wyrażeń modelu.
3. **Porównanie z próbką.** Sprawdź pochodzenie, kompletność, rodziców,
   liczbę dzieci i źródło kolejności. Dawne adresy służą wyłącznie łączeniu
   rekordów. Dopasowanie według kosztów pokazuje braki, nadmiarowe elementy,
   powtórzenia i wszystkie optymalne przypisania; nie wybiera arbitralnie
   jednego. Zamiana identycznych klas i kształtów może pozostać niewykrywalna.
4. **Pochodzenie podpisu.** Powiąż deklarację lub klucz lokalizacji,
   dedykowany odbiornik tekstu oraz zastosowany tekst próbki. Zgodność zasobu
   jest dowodem dla danej próbki; nie potwierdza aktywnego języka lub warstw
   bieżącej sesji. Brak `text` na dziecku nie uprawnia do odziedziczenia tekstu
   rodzica w narzędziu. Nierozstrzygnięty wariant pozostaje luką.
5. **Brakujące pomiary.** Z istniejących kontraktów i statyki wyprowadź wąską
   sondę rozstrzygającą tożsamość, właściciela/kontekst, członkostwo,
   niezmienność odczytu i stan. Dla okna sprawdź także zamknięcie: zachowany
   tekst ukrytego obiektu nie dopuszcza odczytu lub akcji. Otwieranie i powrót
   wymagają własnych wcześniej rozpoznanych warunków.
6. **Kontrakt DLL.** Dopiero potwierdzone warunki przenieś do małego adaptera
   rodziny oraz wspólnego czytnika. DLL akceptuje jednoznaczny wariant,
   ponownie sprawdza zachowane obiekty i zwraca kompletny wynik albo odmowę.
   Nie przenosi dopasowania kosztowego, parsera GUI lub zależności Python do
   zwykłej obsługi. Nie zastępuje wskaźnika podpisu pierwszym Textbox.

Każdy raport rozdziela co najmniej pięć wyników:

| Wynik | Co rzeczywiście potwierdza |
| --- | --- |
| Zewnętrzny widget | Klasa i przypisanie badanego elementu w określonym otoczeniu. |
| Poddrzewo | Zakres dzieci, ich kolejność, wyłączenia i niejednoznaczności. |
| Tekst | Pochodzenie i zgodność podpisu; osobno klucz, zasób i zastosowana wartość. |
| Bieżący stan | Świeży runtime: tożsamość, widoczność, aktywność i pozostałe wymagania konkretnego odczytu. |
| Akcja | Świeże warunki wywołania oraz niezależny skutek i powrót; odsłuch NVDA osobno. |

Wynik częściowy nie jest pełnym pokryciem. Przykładem jest Kontynuuj:
zgodność zewnętrznego przycisku nie rozstrzyga warunkowego podpisu ani
poddrzewa z danymi zapisu. Dotychczasowa jego obsługa nie uogólnia prostego
wariantu menu. Dokument Twórców i podpis Wstecz również mają osobne zakresy.

Narzędzie zapisuje tylko dozwolone publiczne pola i metadane kontroli;
nie wypisuje wartości konta, edytorów lub zapisów. Przy przenoszeniu czytnika
zachowaj istniejące kontrole powierzchni, żądania i wykonania oraz prywatność.
Zmiana podpisu lub tożsamości przed akcją unieważnia żądanie. Na strzałce
stosuj ograniczony odczyt, bez pełnego skanowania drzewa lub cache dawnych
podpisów. Oszczędność pracy i koszt runtime oceniaj osobno; bez pomiaru nie
deklaruj przyspieszenia. Zachowaj zakres i czas pomiaru jako punkt odniesienia.
Rozdziel odkrywanie drzewa, wiązanie już odkrytych obiektów i ponowny odczyt.
Porównuj te same dane wejściowe, zakres dowodu i reprezentacje ciągu;
zapisuj czas, liczbę odczytów, bajty oraz odmowy. Pomiar fixture własnego
procesu nie jest czasem reakcji gry/NVDA. Przykład i narzędzie:
[koszt menu542F/BE00](menu-koszt-odczytu-i-dalsze-adaptery-20261028.md).
Przed usunięciem powtórzonej kontroli przypisz każdy jej warunek do
zachowanego dowodu. Zachowaj warunki dodatkowe i zgodność zachowanych
struktur używanych przez odbiorców. Przykład:
[menu93E3](menu-usuniecie-powtorzen-20261028.md) zachowuje D8 i pierwszą nazwę
panelu, których wspólny binder nie sprawdza; dwa snapshoty nie są powtórzeniem
przeznaczonym do usunięcia.

## Po aktualizacji EXE

Automatyzuj przygotowanie profilu, zaczynając od bieżącego pliku EXE i
jego SHA256. [Analiza mechanizmów CK3](ck3-zgodnosc-aktualizacje-20261111.md)
oddziela odporność na przeniesienie danych od zmiany ich znaczenia lub ABI.

1. Wygeneruj nowy [katalog i raport aktualizacji](katalog-i-aktualizacje-gui.md),
   wskazując zachowane katalog i raport RTTI. Kolejka kieruje do powtórnej
   weryfikacji także kontrakty na nowym EXE ze zgodnymi deklaracjami GUI.
   Do samego RTTI użyj `tools/derive_eu5_gui_types.py --exe <pełna-ścieżka-EXE> --report <raport.json>`.
   Narzędzie wyznacza16 ról menu/Twórców z exact RTTI i primary vtable;
   brak lub niejednoznaczność roli odrzuca cały zestaw. SHA256 przed/po
   i tożsamość pliku muszą być niezmienione. Raport jest kandydatem;
   pola, ABI, runtime i dopuszczenie DLL pozostają oddzielne.
2. Porównaj deklaracje GUI oraz profile starego/nowego EXE. Rozróżnij
   niezmienione zależności, przeniesione i potwierdzone, niejednoznaczne,
   brakujące oraz zmiany ABI/zachowania. Znaleziony nowy typ nie dowodzi
   offsetu pola, sensu flagi, podpisu metody lub gotowości jej wątku.
3. Wyprowadź brakujące pola z celowanej statyki i sprawdź je ograniczoną
   sondą publicznych ról. Przy badaniu widoczności wykonaj próbę odwrotną
   oraz niezależne potwierdzenie stanu. Nie używaj największego drzewa,
   najlepszego wyniku statystycznego lub zachowanego tekstu jako dowodu
   jednoznacznego bieżącego celu.
4. Dopuść konkretnych odbiorców dopiero po ich testach i pomiarach.
   Rozpoznane menu nie dopuszcza nieprzeniesionych kontrolerów, recovery,
   hooków ani cleanup. Natywne wywołanie wymaga osobnego kontraktu i ACK.

Cache/profil wiąż z SHA256 i zakresem dowodów; rozmiar i mtime są tylko
metadanymi pomocniczymi. Nie przenoś historycznych adresów obiektów między
sesjami. Odbiorcy korzystają z ponownej bieżącej walidacji, a odmowa nie
uruchamia automatycznej akcji ani starego adresu jako zastępstwa.
Python pozostaje narzędziem warsztatu; zwykła obsługa DLL go nie wymaga.
## Pola opisu kontraktu

Nie twórz osobnego pliku dla każdego adresu. Poniższe pola można umieścić
w istniejącym raporcie, a z indeksu wskazać jego sekcję.

| Pole | Co zapisać |
| --- | --- |
| Identyfikacja | Nazwa/stały identyfikator, data, raport właścicielski i nowsze poprawki. |
| Zakres | Rodzina okien i operacja; odczyt, wywołanie, publikacja lub powrót; wyłączenia. |
| Wersja i pochodzenie | Hash EXE, wersja własnego kodu/artefaktu dla dowodów; RTTI/GUI/Ghidra/instrukcje/runtime z datą. Historyczna sesja nie jest świeżym pinem. |
| Zależności | Identyfikatory z mapy, raporty wariantów oraz znani odbiorcy mechanizmu. |
| Odnalezienie i tożsamość | Korzeń, model, typ, pełna referencja/generacja, członkostwo, właściciel i długość życia adresów. |
| Warunki stanu | Widoczność, aktywność, przodkowie, modalność, zasłonięcie, fokus oraz faza/frame/TLS stosownie do operacji. |
| ABI i wątek | Dla wywołania: argumenty, reprezentacja wyniku, pełne zdarzenie/kontekst oraz sposób potwierdzenia właściwego wątku. Dla czystego odczytu zaznacz brak wywołań. |
| Pamięć i prywatność | Borrowed/owned, alokacja i cleanup, bufor rezydentny do zakończenia callbacka, co wolno logować. |
| Wynik | Świeży dowód odczytu lub skutku, chwila publikacji, osobno skutek działania i stan ekranu/powrotu. Dispatch i void nie są sukcesem. |
| Odmowa i przerwanie | Brak, BUSY, zmiana źródła, nieobsługiwany format, timeout; pierwotny termin, anulowanie, drain, brak automatycznego retry akcji. |
| Dowody | Osobno statyka, fixtures, pomiar runtime i ocena NVDA; dokładny potwierdzony zakres oraz brakujące próby. |
| Użycie | Implementacja, klawisze i komunikat przez odsyłacz do uzgodnień; ograniczenia i następny brak do rozstrzygnięcia. |

Nie powielaj wszystkich RVA w mapie i kilku raportach. Szczegóły wiązania
utrzymuj w raporcie właścicielskim; indeks ma umożliwić ich znalezienie.
Późniejsza poprawka wskazuje, które ustalenie zastępuje i co pozostaje ważne.

## Utrzymywanie zależności

W mapie kierunek „A wymaga B” oznacza: zmiana B wymaga oceny wpływu na A.
To zależność semantyczna, nie pełny graf dyrektyw include. Sprawdź również
rzeczywistych odbiorców w kodzie przed zmianą; mapa nie jest generowana
automatycznie i nie zastępuje tego przeglądu.

Przykład: zmiana RdsScope wymaga przeglądu wrapperów zakładek, liczników,
Zasad i źródła tooltipów. Nie wymaga ponowienia wszystkich udanych prób
NVDA; dobór sprawdzeń zależy od zmienionej gwarancji i istniejących dowodów.
Zmiana parsera tekstu wymaga też sprawdzenia konsumentów spoza tooltipów,
ponieważ opisy Zasad używają tego samego parsera.

Przy nowej wersji EXE oceniaj zależności od fundamentów do wariantów.
Odnalezienie nowego RTTI/RVA jest kandydatem do weryfikacji, nie dowodem
zachowania ABI, układu i skutków. Nie zmieniaj jedynie hasha dopuszczenia.
Nie istnieje tu automatyczne dostosowanie DLL do dowolnej aktualizacji gry.
