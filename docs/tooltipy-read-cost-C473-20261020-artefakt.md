# Artefakt C473: koszt odczytu tooltipów i gotowość lobby

20 października 2026. Kompilacja zakończona o 02:14:50 UTC; niezależny audyt odczytowy o 02:19:20 UTC. To wynik techniczny przed instalacją i próbą NVDA.

- Core SHA-256: `C473560F2899FDA710D6D71DDEE0A5E21079F6C5EC45D9F2E14D6D11B34E106B`.
- [Archiwum DLL](../build/EU5AccessCore.lobby-stabilization-C473560F2899.dll), [metadane kompilacji](../build/reports/lobby-stabilization-artifact-C473560F2899-20261020.json), [niezależny audyt](../build/reports/lobby-stabilization-audit-C473560F2899-20261020.json).
- SHA-256 metadanych: `3C3658F4C0F8E3ED55DC3BDDA9FBE0F202C6F5B73CB32054AAAC477A0F3A4D41`.
- Jedna kompilacja Core z `-Werror`; 14 suit C: **10088/10088**, parser logów: **465/465**, łącznie **10553/10553**. W parserze 110 sprawdzeń dotyczy `read_cost`. Wyniki nie były ponownie uruchamiane podczas audytu ani odzyskiwane z wcześniejszych przebiegów.

Audyt potwierdził zgodność 422 zapisanych hashów źródeł i narzędzi przed kompilacją, po niej oraz z dyskiem. Ponownie wyznaczony zbiór źródeł dołączanych do Core i wybranych testów zawiera 204 pliki i odpowiada metadanym. Archiwum bazowe 94AD oraz jego metadane zachowały hashe; 385 dawnych plików C/H/INC pozostaje bez zmian, a 29 zmienionych występuje w jawnej liście dopuszczonych zmian. Zgodne są trzy kopie Core, raporty, binaria testów, kompilator, builder oraz 30 checkpointów z własnymi hashami wejścia przed/po i wyniku.

Po kompilacji dodano dwa pliki badań: `native/rules_preset_global_resolver_probe_20261020.c` i `tools/rules_preset_global_metadata_20261020.inc`. Nie należą do zbioru wejść C473. Pełny bieżący katalog źródeł różni się zatem od snapshotu kompilacji, mimo zgodności wszystkich zapisanych wejść.

Wersja obejmuje ograniczenie powtarzanego kosztu odczytu tooltipów w jednym zakresie sprawdzenia, osobne liczniki `read_cost`, rozróżnienie odmów nazwy kontrolki mapy, stabilizację zapowiedzi gotowości lobby oraz kontrolowane oczekiwanie na możliwość otwarcia Zestawów. Testy obejmują też odświeżenie adaptera odczytu przy ponownym wykorzystaniu kontekstu między menu, mapą i ustawieniami.

Zamykanie Zestawów i Zasad pozostaje przedmiotem badań. Artefakt nie potwierdza rozwiązania odmów Escape, skuteczności tooltipów w grze ani oceny NVDA. Audyt nie wykonał instalacji, pomiaru działania nowego kodu, wejścia klawiatury, wywołania gry lub startu kampanii. Następny krok: zakończyć analizę warunków powrotu i ustalić wspólną próbę gotowej wersji; zgody na wymianę DLL i start EU5 pozostają osobne.
