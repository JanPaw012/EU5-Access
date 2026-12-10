# Enter w Ustawieniach panelu Zasad — 19 października 2026

## Wynik użytkownika i własne logi

Na zainstalowanej E136/start41 użytkownik potwierdził obie odwracalne zmiany
wariantu trudności. Nie ma potrzeby powtarzać tej próby. Zmiana Ironmana
także zachodzi, ale Enter jest nieprzewidywalny; według użytkownika potrzeba
co najmniej trzech naciśnięć łącznie. To częściowe potwierdzenie natywnego
skutku, bez potwierdzenia przewidywalnej obsługi dwóch Enterów.

Świeży odczyt własnych logów:
[raport221252](../build/reports/rules-activation-evidence-38388-134368328510748134-E136-20261019-v41-20261018-221252-5389996.txt)
oraz [cały log aktywacji](../build/reports/social-profile-activation-38388-20261018-221252.txt).
Przed i po odczycie potwierdzono exact sesję38388/creation134368328510748134,
EXE C0DB, manifest i cztery własne pliki oraz załadowaną E136. Nie pobierano
prywatnych pól ani stanu wewnętrznego zainstalowanej DLL, nie korzystano z PDB,
nie wysyłano klawiszy lub funkcji gry.

Tokeny25/26, id118, mają dispatch7/native_rejection0/age62ms. Dispatch nie
jest ACK; sam log nie określa rodzaju ustawienia. Natywną zmianę Ironmana
potwierdził niezależnie użytkownik. Brak nowego tokenu po odmówionej próbie
otwarcia zestawów nie rozstrzyga konkretnego warunku przed wysłaniem.

Minimalna próba zestawów End→Góra→Enter zakończyła się komunikatem
„Nie potwierdzono możliwości wykonania akcji...”. Nie ponawiamy jej na E136
ani nie zakładamy, że okno jest otwarte. Nie wykonywano zapisu lub resetu.

## Ustalona statyka własnego kontrolera

Odczyt kodu, niezależny od logu, wykazał trzy problemy w przygotowaniu
potwierdzenia panelu:

- Enter panelu korzystał z cichej odmiany odczytu. Wewnętrzny BUSY usuwał
  zamiar bez komunikatu; pierwszego Entera nie wolno odkładać jako odczytu.
- Po przyjęciu zapowiedzi przez synchroniczny kanał NVDA kontroler ponownie
  wymagał pierwotnego limitu300ms. Użytkownik mógł usłyszeć prośbę o drugi
  Enter, choć zamiar nie został uzbrojony. Log nie mierzy czasu tego RPC.
- Niezgodność istniejącego pinu lub upływ15s mogły w tym samym Enterze
  zacząć nową zapowiedź i odnowić termin zamiast wyraźnie anulować próbę.

Nie jest to dowód, że wszystkie zgłoszone odmowy mają jedną przyczynę.
Pełne porównania MrcPanel/MrpBinding zachowują znaczenie: nie usuwamy
z nich flag, iteratorów, stanu ani ścieżek bez osobnego dowodu.

## Zakres przygotowywanej poprawki

Zmiana dotyczy własnego UI, nie ABI lub predykatów EU5. Przed zapowiedzią
obowiązują pełny świeży odczyt, binder, przydział pamięci i pierwotne300ms.
Kandydat oraz nieodnawialny termin15s powstają przed wywołaniem mowy.
Po przyjęciu komunikatu wystarczają nadal żywe warunki fokusu/pauzy,
generacji, właściciela, obszaru, pozycji, tego samego pinu i pierwotnego15s.
To uzbraja tylko lokalne potwierdzenie. Drugi Enter ponownie wymaga pełnego
świeżego odczytu300ms oraz wszystkich dotychczasowych kontroli aktora HWND.

BUSY, utrata źródła, niezgodność pinu lub termin anulują odebrany Enter
z komunikatem. Nie zapisują akcji do późniejszego wykonania ani nie
uruchamiają zastępczej zapowiedzi w tym samym klawiszu. Nowe potwierdzenie
może rozpocząć dopiero następny świadomy Enter. Czysta Spacja i nawigacja
zachowują swój ograniczony odczyt. Klawisze i natywne skutki nie zmieniają się.

Korzystamy z istniejącego kontraktu Ghidry i instrukcji
[Ironmana i panelu](zasady-aktywne-ustawienia-kontrakty-20261018.md)
oraz [zestawów](zasady-presety-kontrakty-20261018.md). Nie zmieniamy tamtego
callbacku, ABI ani sekwencji zdarzenia; nowa dekompilacja nie jest potrzebna
do korekty lokalnego czasu potwierdzenia.

Wspólna [DLL7D02](../build/reports/tooltip-rules-panel-confirm-artifact-7D02199CDCB0-20261019.md)
przeszła Core Werror i pięć celowanych suites:1085/1287/217/395/1253,
łącznie4237/4237. Fixtures obejmują koszty RPC299/300/14999/15000/15001,
utratę pinu/generacji/fokusu/pozycji, błędy mowy, mismatch bez nowego terminu
oraz inner/outer BUSY i brak późnego wykonania. Źródła przed/po identyczne,
niezależny review bez blockerów. To nie pomiar poprawy NVDA nowej wersji.
Nadal E136/start41; 7D02 niezainstalowana. Jeden następny krok w
[STATUS](../STATUS.md).
