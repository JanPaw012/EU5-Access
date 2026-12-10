# Zależność dostępności od języka gry — 5 października 2026

## Wynik audytu

Obecna Core164F wymaga polskich podpisów w menu głównym i wielu bramkach
rozpoznawania okien. Samo przełączenie gry na angielski nie daje obecnie
sprawnej dostępności. Jest to ustalenie ze źródeł, bez uruchamiania angielskiej
wersji lub próby NVDA. Angielski jest wykonalnym kolejnym wariantem; nie
wymaga zmiany architektury DLL, klawiatury ani callbacków tylko z powodu języka.
Komunikaty własnej warstwy mogą pozostać polskie przy angielskiej treści gry.

Świeży odczyt: EU5 zamknięta, EXE C0DB…3683EF zgodny z dotychczasowym,
Core164F zgodna z manifestem Active. Nie zmieniono języka, konfiguracji,
kodu ani instalacji; nie wykonano buildów/testów. Wykorzystano istniejące
raporty Ghidry dotyczące aktywnej lokalizacji i formatterów. Nowa analiza
binarna nie była potrzebna do ustalenia jawnych porównań w naszym kodzie.

## Co zależy od polskich podpisów

| Obszar | Obecny warunek w źródle |
| --- | --- |
| Menu główne | `eu5access_inprocess.c:148` ma wyłącznie PL label_texts; discover oraz read_label (837) wymagają ich dokładnej zgodności. Nowa gra, Ustawienia i Wyjdź są obowiązkowe, więc zmiana tych podpisów blokuje rozpoznanie menu. |
| Konto w menu | `menu_account.inc:145–182` sprawdza polski stan wylogowania oraz polskie podpisy tworzenia, logowania, profilu i wylogowania. |
| Wersja i suma kontrolna | `menu_info.inc:134` wymaga podpisu „Suma kontrolna”; niespełnienie pomija obie pozycje tego bloku. Same wartości nie są tłumaczone. |
| Ustawienia | `settings_content.inc:246` wymaga tytułu „Ustawienia”. Wewnątrz wiele nazw/opcji pochodzi z aktualnych modeli i GUI, ale bramka całego okna pozostaje PL. |
| Osiągnięcia | `achievements_content.inc:28/63/73` wymaga polskiego tytułu i obu filtrów. Nazwy/opisy samych osiągnięć czyta z modeli. |
| Twórcy | `credits_back.inc:57` wymaga „Wstecz”; `credits_content.inc:114–115` także PL podpisów kontrolek przesuwania, mimo że zostały usunięte z listy dostępności. Tekst twórców jest dynamiczny. |
| Formularze konta | `create_account_content.inc:141–172`, `login_content.inc:125–136`, `social_profile_content.inc:183–187` wymagają PL tytułów, podpisów i wybranych opisów. |
| Dokument prawny i modal profilu | `legal_document_content.inc:78`, `account_message_content.inc:10–11/159–161` mają PL tytuły/treść rozpoznawczą. |
| Tester sprzętu | Odczyt zna 11 wariantów, w tym English Hardware checker / Ok (`eu5access_inprocess.c:568`). Kontrolowany Enter nadal dopuszcza wyłącznie PL Tester sprzętu / OK (`1171`, `1867`); nie przedstawiać angielskiego OK jako działającego. |

To nie jest lista wszystkich polskich napisów w kodzie. Liczne polskie
`request.label`, nazwy obszarów, typy kontrolek i komunikaty błędów należą
do naszej prezentacji/transportu. Porównanie dwóch takich własnych wartości
nie oznacza zależności od języka GUI gry.

## Co jest bardziej niezależne od języka

- Drzewo opiera podział na identyfikatorach modeli i geografii, a nazwy
  pobiera przez rzeczywiste formatery gry (`map_country_names.inc`).
- Stempel lokalizacji (`map_country_locale.inc`) wymaga aktywnej tabeli,
  transakcji, wersji i członkostwa. Nie ogranicza publicznego klucza do Polish.
  Zmiana tabeli unieważnia poprzedni wynik, aby nie mieszać języków w cache.
- Teksty kraju, nazwy kategorii i Itemów pochodzą z aktualnego GUI/modeli.
  Parser publicznych wrapperów rozpoznaje typy/klucze, a nie polskie słowa;
  dla ostatnio dodanych rodzin istnieje statyczne porównanie szablonów PL/EN.
  Nie jest to potwierdzenie całej angielskiej mapy z NVDA.
- Powitanie Nowej gry, rekomendacje oraz podstawowe Wczytaj grę korzystają
  w większym stopniu ze struktury i świeżych podpisów. Ich polskie nazwy akcji
  w transportach są własnymi etykietami. Dostęp przez menu i wynik powrotu
  nadal zależą od rozpoznania menu; nie deklarować działania EN na podstawie
  samego wnętrza tych modułów.
- Semantyczne etykiety dodane przez nas, np. „Ludność” lub „Baza podatkowa”
  (`map_country_panel.inc:243`), mogą pozostać PL przy angielskich wartościach.

## Błędy polskiej treści i kolejny krok

Wcześniejsze, zachowane wyniki ustaliły „Grec” jako dosłowną wartość polskiego
greek_culture / greek_language i potwierdzony krótki TEXT. „Osmańskiekie”
powstaje z GetAdjective=Osmańskie oraz dopisanego „kie” w country_history_BYZ;
surowy TEXT już zawierał tę postać. Czytnik zachowuje treść gry. Źródła:
[semantyka pól](panel-kraju-semantyka-pol-20261004.md),
[treści zakładek](tresci-zakladek-kraju-i-czas-drzewa-20261004.md).
Nie gwarantujemy braku błędów w angielskiej lokalizacji.

Jeden konkretny następny krok po zleceniu wsparcia EN: przygotować rozpoznanie
menu i koniecznych okien dla PL/EN, korzystając z identyfikacji strukturalnej,
modeli i rzeczywistych podpisów lub dokładnych kluczy aktywnej lokalizacji.
Nie usuwać kontroli tożsamości/stanu tylko po to, by zaakceptować każdy tekst.
Przed wyborem EN mieć dostępną drogę wejścia i powrotu; następnie jedna celowana
próba menu → mapa z NVDA. Język komunikatów asystenta i własnych instrukcji
pozostaje osobną preferencją. Aktualna wypowiedź użytkownika jest preferencją
do rozważenia, nie poleceniem automatycznej zmiany konfiguracji.
