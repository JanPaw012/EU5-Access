# Próba wspólnej nawigacji testera i menu w 5D52

8 grudnia 2026. [Uzgodniony plan](https://chatgpt.com/space/page_8cc094286ab0819190463a03185036bf)
obejmuje odczyt dwóch okien z NVDA oraz jeden potwierdzony Enter na „OK”.
Pomysł składania listy z rodzin kontrolek pochodzi z [oceny GoMods](ocena-gomods-ck3-nawigacja-20261208.md).

## Zakres odczytu

[Kolektor](../native/public_button_scan.h) przechodzi drzewo w kolejności
dzieci. Dopuszcza przycisk z jednym liściem Textbox, gdy wskazanie
podpisu zgadza się z dzieckiem i dziecko potwierdza rodzica. Tożsamość
pozycji wynika z obiektu, nie z treści podpisu. Niekompletne drzewo,
cykl, powtórzenie obiektu albo sprzeczne powiązanie liścia daje odmowę
całej listy. Złożony przycisk stanowi granicę zejścia w drzewo.

[Adapter 5D52](../native/compat_5d52_public_buttons.inc) używa obecnych
kontraktów kontekstu i rodzaju węzła. Tester udostępnia zweryfikowane
okno. W menu korzeniami są dwa kontenery znanych publicznych grup.
Dotychczasowe kotwice wskazują ich rodziców, a pozycje i kolejność
pochodzą z własnego przejścia po grupach. Dodatkowe pozycje menu nadal
korzystają z ich dotychczasowych czytników. Prywatne dane formularzy
pozostają poza zakresem kolektora.

W [wariancie próbnym Core](../native/core_5d52_read_stage.c) zgodność
par obiekt i podpis z dotychczasowym czytnikiem jest bramką odczytu.
Lista ma ważność w granicach bieżącego okna i fokusu. Podpis wybranej
pozycji jest odczytywany ponownie po krótkim sprawdzeniu jej pary.
Enter wymaga tożsamości ostatnio odczytanego „OK” i świeżego, zgodnego
podpisu, po czym korzysta z istniejącego aktora testera i jego ACK.

## Sprawdzenia

- **Offline.** [Próba](../tools/Test-EU5PublicButtonScan.ps1) odnalazła 1
  pozycję w odtworzonym szablonie testera i 5 + 4 przyciski w dwóch
  archiwalnych grupach menu C0DB. 210 sprawdzeń, w tym odmowa po zmianie
  rodzica lub wskaźnika podpisu. Archiwum menu dokumentuje rodzicielstwo,
  kolejność i tekst. Wskaźnik podpisu w tej próbce jest odtworzony z kształtu
  poddrzewa i wymaga sprawdzenia w żywej grze.
- **Runtime testera.** W sesji 5D52 z Core AFFA wcześniejszy czytnik
  odmówił, gdy licznik popupów kontekstu `+1CC` wynosił 1. Po odsunięciu
  wskaźnika do pustej części testera licznik spadł do zera. W tej samej
  sesji sonda odnalazła 1 przycisk i porównała rzeczywiste powiązanie „OK”
  z wynikiem osobnego czytnika. [Wynik](../build/reports/public-button-scan-5d52-clear-pointer-20261208.json).
- **Runtime menu.** Po zamknięciu testera przez użytkownika sonda
  potwierdziła dostępne menu i zamknięte powierzchnie Twórców. W tej samej
  sesji samodzielnie odnalazła 9 zwykłych przycisków w dwóch grupach.
  Dla wszystkich zgadzały się obiekt, rodzic, źródło podpisu i kolejność.
  [Wynik](../build/reports/public-button-scan-5d52-open-menu-20261208.json).
- **Budowa.** Core `CDD70D912805` przeszedł 50 sprawdzeń Core oraz 42
  kontrole dodatkowych pozycji menu, z `-Werror`. Sprawdzenie obejmuje
  odmowę Entera po zmianie tożsamości podpisu i składanie kolejności
  publicznych pozycji. [Wynik](../build/reports/core-5d52-public-navigation-build-20261208.json).
- **Instalacja i start.** Instalator zweryfikował zamkniętą grę, EXE
  5D52 i cztery własne pliki. Zachował Core AFFA oraz manifest do
  wycofania. Osobno zatwierdzony start wczytał CDD7 i klienta NVDA.
  [Instalacja](../build/reports/core-5d52-public-navigation-install-20261208.json) ·
  [Start](../build/reports/core-5d52-public-navigation-start-20261208.json).

## Odbiór

9 grudnia użytkownik potwierdził poprawny odczyt komunikatu testera,
zamknięcie testera przez Enter na „OK” i przejście do odczytu menu
na CDD7. Dół lub End wybiera „OK”. W menu Góra/Dół czytają pozycje.

Core zapisał ACK `phase=4 called=1 returned=1 fault=0 terminal=1`,
który wymaga dwóch kolejnych obserwacji zamkniętego testera i dostępnego
menu. Sonda w tej samej sesji niezależnie potwierdziła dostępność menu
i zgodność 9 pozycji ze źródłami podpisów oraz z kolejnością bazową.
[Wynik CDD7](../build/reports/public-button-scan-5d52-cdd7-outcome-20261209.json).

Odbiór dotyczy zwykłych przycisków i dwóch sprawdzonych korzeni na 5D52.
Dalszą przenośność można sprawdzić w próbce trzeciego okna z tą samą
rodziną przycisków. Gra nie jest potrzebna do zakończonej próby.
