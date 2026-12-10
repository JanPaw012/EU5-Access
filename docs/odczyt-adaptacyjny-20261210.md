# Adaptacyjny odczyt frontendu EU5

Core 06C2 zainstalowano na EXE 5427, Steam build 27086590.
Zawiera dwie ścieżki startu. Dokładna tożsamość 5D52 dopuszcza
wcześniejszą obsługę. Inny EXE przechodzi rozpoznawanie wspólnego
profilu odczytu wewnątrz DLL.

1. Czytnik identyfikuje sekcje własnego obrazu AMD64 i wyznacza
   główne tablice metod z nazw RTTI, deskryptorów, hierarchii
   i adresu kodu w pierwszym wpisie tablicy. Brak lub niejednoznaczność
   podstawowej klasy zamyka ścieżkę startu. Czytnik używa nazw
   ról do porównań z bieżącymi tablicami.
2. Czytnik znajduje kandydatów na rejestr kontekstów w kodzie
   bieżącego obrazu. Sprawdza granice funkcji, odwołanie do
   zapisywalnego obszaru, limit 16, krok rekordu oraz ślady
   publikacji wskaźnika i zajętości. Na 5427 statyka dała
   trzy adresy. Bieżące dwa konteksty, własne korzenie i korzenie
   tooltipów muszą wskazać jeden rejestr.
3. Ten sam kolektor ocenia korzenie, warstwy, własność, widoczność,
   aktywne okno i publiczne źródło etykiety. Przy kolejnym odczycie
   odświeża strukturę i ponawia odczyt zależności w sesji. Zmiana
   fokusu lub niejednoznaczna powierzchnia wyłącza przechwytywanie
   klawiszy. Kolektor nie czyta prywatnych pozycji menu w trybie
   adaptacyjnym.

Adaptacja obejmuje przeniesienie rejestru i tablic metod przy
zgodnej strukturze i znaczeniu danych. Układ pól jest weryfikowany
przy odczycie przez tożsamość typów, relacje obiektów, wymiar i stan
warstw oraz zgodność rozpoznanych publicznych podpisów. Zmiana
układu, która zrywa te warunki, może wymagać nowego kontraktu.
Klawiatura i dostępność akcji mają warunki niezależne od rozpoznania
widżetu. Adaptacyjna ścieżka używa strzałek w pionie, Home i End
oraz Tab i Shift+Tab w rozpoznanych panelach. Natywne akcje
czytnika można dopuścić po osobnym potwierdzeniu ABI i skutku.

Kompilacja z `-Werror` zaliczyła 135 kontroli Core i 42 menu.
Test statyczny mapuje EXE bez jego uruchamiania. Sprawdza położenie
typów na 5427 i kandydatów na rejestr. Próbka korzeni sprawdza
akceptację aktualnego właściciela, pominięcie pustego slotu
i odmowę przy cudzym właścicielu korzenia. Instalacja zachowała
kopię 0AA6. Pomiar w aktywnym EU5 i odsłuch NVDA są osobnymi
etapami odbioru.

[Budowa 06C2](../build/reports/core-adaptive-read-build-20261210.json) ·
[Instalacja i kopia](../build/reports/core-adaptive-read-install-20261210.json) ·
[Porównanie buildów](../build/reports/gui-update-27086590-20261210.json).

## Odczyt po angielsku

Core 3F6C dopuszcza angielskie podpisy na adaptacyjnej ścieżce
odczytu. Źródłem tytułów, przycisków, zakładek i treści pozostają
powiązane widżety GUI. Czytnik porównuje dziewięć publicznych ról
menu z kluczami lokalizacji bieżącej instalacji. Wszystkie
odczytane podpisy muszą wskazać jeden język. Tester zachowuje
sprawdzenie całego szablonu i zestawu tytuł, wstęp oraz podpis
przycisku. Odczyt Twórców i nagłówków Ustawień oraz Osiągnięć
rozpoznaje potwierdzony wariant podpisu. Komunikaty czytnika
o wybranej pozycji i obszarze korzystają z rozpoznanego języka.

Przy zamkniętej grze zmieniono `System.language` z `l_polish` na
`l_english`. Porównanie pliku po zapisie potwierdziło identyczną
pozostałą zawartość. Sesja 20356 z Core 7E7E pokazała angielski
tester i menu. Gra przy starcie usunęła z ustawień jawny wpis języka.

Sonda w tej sesji rozpoznała jeden z trzech kandydatów rejestru,
dwa korzenie i dziewięć angielskich podpisów. Odczyt menu odrzucała
wspólna bramka pustych dialogów, która sprawdzała typ z 5D52.
Po przekazaniu bieżącego typu z profilu ta sama sonda potwierdziła
tryb menu. Poprawkę stosuje także czytnik Twórców. Test lokalny
obejmuje pusty i niepusty dialog oraz angielskie warianty `Ok` i `OK`.
Kompilacja z `-Werror` zaliczyła 146 kontroli Core i 42 menu.
Instalator zweryfikował EXE 5427 i zachował kopię 7E7E.
Odsłuch NVDA na zainstalowanym 3F6C pozostaje do potwierdzenia.

[Budowa 3F6C](../build/reports/core-adaptive-english-dialog-build-20261210.json) ·
[Instalacja i kopia](../build/reports/core-adaptive-english-dialog-install-20261210.json).
