# E05 · Směr pohybu, ustálení a postrčení

[Závěry a omezení](../../docs/protokoly/Cyklus-v31.md) · [Dvojice měření](../../docs/protokoly/cyklus/pairs.csv) · [Postrčení](../../docs/protokoly/cyklus/impacts.csv)

Příkazy spouštěj v kořeni repozitáře. Pro kontrolu CSV stačí Python 3.10+. Výpočet používá CMake 3.20+ a C++17.

```sh
python3 Lab/Cycle/series.py --audit
python3 Tools/verify.py
```

Test `FluidJenda.Cycle.Fresh` přepočítá dvě opačné dráhy, ověří společný začátek, zrcadlový průběh polohy, bilanci sil a znaménko odhadnuté práce. Test `FluidJenda.Cycle.Archive` přepočítá souhrny archivovaných pokusů. Při kontrole postrčení porovnává v každém intervalu změnu svislé hybnosti pláště s tíhou, reakcí vody a pomocným dorazem.

## Zopakování celé série

```sh
python3 Lab/Cycle/series.py
python3 Lab/Cycle/web.py
python3 Lab/Cycle/check_web.py
python3 Lab/Cycle/movie.py
```

Úplná série je výpočetně náročná. Vznikne v `build/cycle/series`. Přepínač `--check` jen ověří místní CSV a přepočítá souhrny. Pro přehrávač potřebuješ i soubory `.csv.bin` s řezy částic ze simulace. Kontrola webu používá Playwright pro Python a Chromium jako `chromium`. Výroba videa potřebuje také FFmpeg s libx264. Výstupy jsou v `build/cycle`.

## Jednotlivé běhy

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target CycleRuns NudgeRuns
build/core/CycleRuns build/core/down.csv 15 60 12 half keep
build/core/CycleRuns build/core/up.csv 15 40 12 half keep
build/core/CycleRuns build/core/reset.csv 15 40 12 half reset
build/core/CycleRuns build/core/zero.csv 15 40 12 half zero
build/core/NudgeRuns build/core 756
```

Na Windows se spustitelné soubory mohou nacházet v `build/core/Release` s příponou `.exe`. `CycleRuns` očekává název výstupu, rozteč 10 nebo 15 mm, výšku obratu (40, 50 pro stání nebo 60 mm), trvání jednoho pohybu v šedesátinách sekundy (12 nebo 36), volbu vnější stěny z [v30](../Pressure/README.md) a volitelně režim po návratu.

- `keep` pokračuje bez zásahu.
- `reset` znovu nastaví částicový řešič se zachováním všech poloh a rychlostí. Hodiny pokračují s posunem vůči času restartu.
- `zero` provede stejný restart s nulovými rychlostmi částic.

`NudgeRuns` přijímá existující složku pro výstup a dávku 405, 540 nebo 756 ml. Jeden běh vytvoří čtyři záznamy se společným výchozím stavem vody i pláště. Jméno `push-756-800.csv` značí 756 ml a přírůstek rychlosti nádoby 800 mm/s směrem dolů.

CSV mají frekvenci 60 Hz. Síly jsou průměry za předchozí interval. První snímek nemá předchozí interval, proto má nulovou reakci. V `pairs.csv` je znaménko rozdílu vždy hodnota po ponoření z 60 mm minus hodnota po zvednutí ze 40 mm. Okna jsou 0 až 0,30 s, 0,30 až 0,60 s a 2,10 až 2,40 s po návratu. V `summary.csv` jsou průměry sil za oba směry pohybu a přibližná práce v mJ. V `impacts.csv` čas −1 znamená, že žádný střed okolní částice nevstoupil do dutiny. Velikost impulzu je v N·s. Záporná mezera u okraje sama o sobě neznamená přítok. Řez se ukládá po každém druhém snímku podle [formátu v29](../Free/README.md).
