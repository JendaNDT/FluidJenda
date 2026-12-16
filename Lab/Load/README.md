# Náplň a zaplavení nádoby

[Protokol a omezení](../../docs/protokoly/Napln-v28.md) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.html) · [Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.mp4)

## Sestavení a kontrola

Z kořene repozitáře s CMake, překladačem C++17 a Pythonem 3 spusť

```sh
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/core --config Release --target LoadRuns LoadTests
ctest --test-dir build/core -C Release -R FluidJenda.Load --output-on-failure
python3 Lab/Load/series.py --audit
```

Pět testů ověřuje umístění náplně a těžiště, obousměrnou výměnu, volný pád, oporu u dna a odmítnutí neplatných vstupů. Další test kontroluje uložené výsledky. Používej Python se zapnutými kontrolami `assert`.

## Přepočet

```sh
build/core/LoadRuns build/one.csv 750 4 45 210 480 15
python3 Lab/Load/series.py
python3 Lab/Load/series.py --check
python3 Lab/Load/web.py
python3 -m pip install playwright
python3 -m playwright install chromium
python3 Lab/Load/check_web.py
python3 Lab/Load/movie.py
```

První příkaz vytvoří jeden pokus. Při více konfiguracích je spustitelný soubor v podsložce `Release`. Za cestou k CSV následují hmotnost pláště v gramech, počet vrstev vody, náklon ve stupních, výška těžiště pláště v milimetrech, frekvence kroku v Hz a rozteč částic v milimetrech. Každá vrstva při rozteči 15 mm představuje 216 ml, při rozteči 10 mm představuje 144 ml. Nádrž nesmí při startu zasahovat vodou do pláště.

`series.py` bez přepínače spustí 21 výpočtů do `build/load/series`. Přepínač `--check` zkontroluje lokální výsledky a obnoví souhrn, `--audit` čte pouze archiv v `docs/protokoly/napln`. Sestavení HTML potřebuje i místní binární řezy. Přesná kontrola proti archivním hodnotám může zachytit rozdíly v numerice různých překladačů.

Výstupem je `build/load/Napln.html` s vloženými záznamy. Žádné připojení k síti při přehrávání nepotřebuje. Playwright použije systémové Chromium, pokud je dostupné. K vytvoření `Napln.mp4` a `Napln.png` musí být v PATH také FFmpeg s libx264.

## Použití v jádře

1. Nastav `FloatingVessel::Start` se suchou hmotností. `VesselLoad::MakeFill` připraví částice vody v póze a s rychlostí pláště. Šířka dutiny musí být celým násobkem rozteče. Příprava používá svislou gravitaci a okraj `Flush`. V pokusu se používá 288 přípravných kroků po 1/480 s.
2. Vlož vzniklé částice spolu s okolní vodou do jediného `ParticleLiquid::Reset`. Náplň nepřidávej k hmotnosti pláště. `VesselLoad::Begin` přiřadí částicím původ podle počáteční polohy. Po změně pořadí částic, restartu nebo výměně nádoby zavolej `Begin` znovu.
3. `FloatingVessel::Step` posune současně těleso i vodu. Třetí argument `true` zapíná volitelnou mezeru nad dnem. Výchozí režim zůstává bez opory. Při neúspěchu zkrať krok a pokus opakuj. Pokud selže i minimální krok, měření ukonči.
4. `VesselLoad::Sample` změří stav. `Read()` vrací objemy v m³, hmotnost v kg a těžiště ve světových souřadnicích v metrech. Při prázdné nádobě používá pro obě polohy těžiště suchého pláště. `WasInside(i)` určuje původ částice s indexem i.

## Význam sloupců CSV

`inside_ml` je součet `retained_ml` a `entered_ml`. Původní náplň se dělí na `retained_ml`, `above_ml` a `away_ml`. Počítadla `entries` a `exits` zahrnují i opakované průchody stejných částic. Souřadnice X se měří od svislého vedení, Z od dna nádrže. `force_N` je výsledná svislá síla veškeré vody na plášť. `support_N` a `support_Nm` jsou nezávislé příspěvky omezení mezery. Síly i momenty jsou průměry za 1/60 s. V souhrnu je `min_clearance_last_half_s_mm` nejmenší rozdíl mezi nejvyšším okrajem a nižším z obou odhadů hladiny za poslední půlsekundu.
