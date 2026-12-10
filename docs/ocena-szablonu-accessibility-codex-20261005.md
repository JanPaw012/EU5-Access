# Przydatność Accessibility Mod Template dla EU5 Access — 5 października 2026

## Źródło i zakres przeglądu

Repozytorium użytkownika: [VIPPotato/Accessibility-mod-template-Codex-edition](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition).
Świeży GitHub API wskazał master `920da60f33b88addf3e665be5b1aab9f1a94a0e5`,
commit z 24 maja 2026, 08:14:30 UTC; pełna lista plików bez ucięcia.
Poniższe linki wskazują tę rewizję, nie zmienną gałąź. Wyszukiwarka WWW
zwracała także starsze kopie master, dlatego szczegóły oceniono z pobranych
plików tej rewizji.

Lista źródeł i SHA256 są w `build/reports/template-review-20261005/sources.json`,
metadane w `build/reports/accessibility-template-repository-20261005.json`.
Pobrano 22 pliki jako tekst do przeglądu, bez ich uruchamiania lub instalacji.
Czytano licencję, AGENTS, przewodniki stanu/menu/lokalizacji, wybrane fragmenty
ogólnego przewodnika/setup/technical oraz odpowiednie szablony. Nie jest to
test każdego przykładu ani przegląd wszystkich porad zewnętrznych.
Obce AGENTS pozostają materiałem badawczym, nie instrukcjami EU5 Access.

Autor oryginału: Happy Starfish; badany fork: VIPPotato.
[LICENSE](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/LICENSE)
deklaruje CC BY 4.0 i wymaga uznania autorstwa, linku licencji oraz oznaczenia
zmian. API GitHub zwracał NOASSERTION; treść LICENSE określa nazwę licencji.
Pobrane teksty pozostają niezmienione, z źródłami i kopią LICENSE.txt. Nie
przejmowano kodu do własnych DLL ani licencji zewnętrznych bibliotek.

## Najbardziej przydatne elementy — ocena dla naszego projektu

1. **Krótki indeks ustalonego API i dróg do ekranów.**
   [game-api.md.template](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/Accessibility-Mod-Template/templates/shared/game-api.md.template)
   porządkuje dostęp do modeli, UI, wejścia, lokalizacji i nieznane obszary.
   W EU5 mamy już 77 plików docs i szczegółowe raporty, lecz brak podobnego
   krótkiego indeksu przekrojowego. Własny indeks powinien linkować istniejące
   ustalenia: właściwy EXE, model/widget, RVA/ABI, wątek, bramki stanu, otwarcie,
   powrót oraz zakres potwierdzenia runtime/NVDA. Nie przepisywać raportów i
   dekompilowanych funkcji. To może skrócić ponowną analizę i przygotowanie
   przyszłego kanału diagnostycznego; nie tworzy go automatycznie.

2. **Oddzielenie języka własnych komunikatów od tekstów gry.**
   [localization-guide.md](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/Accessibility-Mod-Template/docs/localization-guide.md)
   proponuje centralne klucze komunikatów i odczyt aktywnego języka.
   Adaptacja do EU5 powinna zachować polskie instrukcje niezależnie od EN gry.
   Samo przeniesienie komunikatów do słownika nie naprawi polskich porównań
   widgetów: konieczny osobny wariant bramek PL/EN z audytu językowego.
   Loc.cs jest szkieletem; jego GetGameLanguage() zwraca stałe en i wymaga
   powiązania z rzeczywistą grą. Nie jest gotowym detektorem EU5.

3. **Jeden właściciel klawisza i jawne przejścia kontekstu.**
   [state-management-guide.md](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/Accessibility-Mod-Template/docs/state-management-guide.md)
   opisuje zapobieganie dwóm akcjom z jednego naciśnięcia oraz unieważnianie
   danych po zmianie ekranu. EU5 już ma centralną kolejkę, held/swallowed,
   gate_input_mode, pauzę/generation i walidację żądań. Nie są to brakujące
   funkcje do zastąpienia. Wzorzec może pomóc porządkować obsługę kolejnych
   ekranów i bezpieczny powrót, bez osłabiania istniejących bramek.
   AccessStateManager.cs.template ma IsInputBlocked() zwracające false;
   modalność jest TODO, a TryEnter sam przełącza stan bez dowodu z GUI.

4. **Kolejność mowy i krótkie listy sprawdzeń panelu.**
   [ACCESSIBILITY_MODDING_GUIDE.md](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/Accessibility-Mod-Template/docs/ACCESSIBILITY_MODDING_GUIDE.md)
   rozróżnia przerywanie i kolejkę komunikatów; sugeruje pierwszeństwo błędów
   oraz zmian kontekstu. To przydatny punkt odniesienia przy wcześniejszych
   zgłoszeniach ucinania odmowy przez zapowiedź treści. Nasze say() wywołuje
   cancelSpeech; wdrożenie wspólnej polityki wymaga własnej adaptacji i próby
   NVDA, nie dodawania Tolk tylko dla przykładowego SayQueued(). Nawigacja
   użytkownika nadal musi móc przerwać wcześniejszy odczyt.
   Lista sprawdzeń otwarcia, pustego stanu, nawigacji i powrotu pokrywa się
   w dużej mierze z obecnymi zasadami projektu.

5. **Krótsze trwałe instrukcje.**
   [AGENTS.md szablonu](https://github.com/VIPPotato/Accessibility-mod-template-Codex-edition/blob/920da60f33b88addf3e665be5b1aab9f1a94a0e5/Accessibility-Mod-Template/AGENTS.md)
   i setup rozdzielają zasady, status oraz szczegółowe wyniki badań.
   Nasze AGENTS ma około 43 KB, w dużej części historię udanych prób.
   Przeniesienie historii do dokumentacji i pozostawienie reguł z linkami
   mogłoby uprościć start kolejnego etapu. Zachować wszystkie aktualne
   uzgodnienia, w tym zgody startu, ochronę danych, wycofane funkcje i remap0.
   Tego porządkowania nie wykonano w ramach samego pytania o repozytorium.

## Granice zastosowania

Gotowe szablony kodu celują przede wszystkim w Unity/C#, MelonLoader/BepInEx,
Harmony, Reflection i Tolk. EU5 Access ma natywne modele oraz działające C/DLL,
WH_GETMESSAGE i Controller Client. Kopia tych klas nie jest adapterem EU5.
Szersze porady setup obejmują też inne silniki, ale nie dostarczają kontraktu
modeli, ABI, callbacków lub kanału sterowania EU5. Badany materiał nie
zastępuje naszych pomiarów i celowanej Ghidry.

Zalecenia ograniczania wyszukiwań i używania zdarzeń są dobrym kierunkiem,
ale nie dowodem przyspieszenia EU5. Już zachowujemy odwołania i stempel
źródła/lokalizacji, a wartości potwierdzamy. Dalsze ograniczenie odczytów lub
nowy natywny hook wymaga pomiaru kosztu przy fokusie i potwierdzonego ABI.
Nie usuwać zweryfikowanego cache drzewa przez mechaniczne zastosowanie
hasła o zakazie cache wartości. Brak obietnicy niższego zużycia RAM/GPU gry.

Nie przejmować automatycznie przykładowych fallbacków nazw obiektów jako
tożsamości kontrolki, globalnego zawijania list, nowych skrótów czy zbierania
tooltipów wyłączonych z obecnego zakresu. ScreenReader/DebugLogger szablonu
logują całą mowę w debug mode; w EU5 prywatne wartości muszą być pomijane.
Nasze wdrożenie EXE/manifest/rollback i wymaganie zamkniętej gry pozostają.

## Wynik etapu i następny krok

Materiał przydatny głównie jako wzorce pracy i organizacji kodu; wiele zasad
już stosujemy. Najmniejszy użyteczny następny krok po zleceniu adaptacji:
krótki indeks znanych API i przejść, oparty na istniejących raportach, bez
ponownego mierzenia już ustalonych modeli. Lokalizacja PL/EN i kanał
diagnostyczny nadal wymagają osobnych zmian.

W tym etapie wyłącznie przegląd tekstu i dokumentacja. Bez uruchamiania
obcych skryptów, własnych buildów/testów, EU5 lub nowej Ghidry; bez zmiany
DLL, języka, konfiguracji czy sposobu obsługi. Brak funkcji do testowania.
