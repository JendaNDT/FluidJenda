# E05 · Měření vztlaku a vytlačování vody

[Protokol a omezení](../../docs/protokoly/Tlak-v30.md) · [Tabulka 45 měření](../../docs/protokoly/tlak/summary.csv)

Spouštěj v kořeni repozitáře. Pro kontrolu CSV stačí Python 3.10+. Výpočty vyžadují CMake 3.20+ a C++17.

```sh
python3 Lab/Pressure/series.py --audit
python3 Tools/verify.py
```

Test `FluidJenda.Pressure.Fresh` přepočítá dvě měření při výšce dna 50 mm a rozteči 15 mm. Kontroluje, zda má poloviční příspěvek menší absolutní chybu než původní varianta a zda se vejde do 1 N. Jde o regresní kontrolu ve vybrané poloze. Test `FluidJenda.Pressure.Archive` přepočítá souhrn z uložených dat. Při úplném výpočtu vzniknou nová CSV a řezy částic v `build/pressure/series`.

```sh
python3 Lab/Pressure/series.py
python3 Lab/Pressure/web.py
python3 Lab/Pressure/check_web.py
python3 Lab/Pressure/movie.py
```

Výpočet celé série trvá několik minut. Přepínač `--check` jen zkontroluje místní CSV a přepočítá jejich souhrn. Přehrávač potřebuje i místní binární řezy, které vznikají při výpočtu. Test webu používá Playwright pro Python a Chromium dostupné jako `chromium`. Výroba videa potřebuje také FFmpeg s libx264. Výstupy jsou v `build/pressure`.

## Jednotlivé pokusy

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target PressureProbe FillRuns
build/core/PressureProbe build/core/fixed.csv 10 45 0 half
build/core/PressureProbe build/core/offset.csv 10 45 1 half
build/core/PressureProbe build/core/drain.csv 10 10 0 half
build/core/FillRuns build/core/fill.csv 10 540 180 480 half
```

Na Windows použij případně `build/core/Release` a příponu `.exe`. U `PressureProbe` se zadává výstupní cesta, rozteč v mm, konečná výška dna v mm, posun do strany v násobcích poloviny rozteče (0 nebo 1) a varianta stěny. Výška rovná rozteči volí zkoušku vytlačování vody. U `FillRuns` následuje po rozteči dávka v ml, průtok v ml/s, převrácená hodnota maximálního kroku v sekundách a volitelná varianta stěny.

- `kernel` ponechává původní příspěvek vnější stěny k hustotě.
- `half` násobí tento příspěvek i jeho gradient hodnotou 0,5.
- `contact` používá vně nádoby pouze přímý kontakt. Uvnitř dutiny zůstává původní výpočet ve všech režimech.

V archivu mají řádky rozestup 1/60 s. Síly jsou průměry za předchozí interval. Počáteční řádek před prvním krokem má nulovou reakci. Souhrn používá pro sílu průměr z posledních 18 intervalů a pro polohu a objem poslední snímek. `reference_N` je v jednotlivých souborech vytlačování vyplněno nulou, protože se nepoužívá. V souhrnu jsou neplatné veličiny prázdné. Při plnění platí [formát z v29](../Free/README.md). Binární řezy mají stejný formát jako v29, snímky mají 30 Hz.
