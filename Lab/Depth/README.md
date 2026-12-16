# E05 · Vliv hloubky nádrže

[Protokol v40](../../docs/protokoly/Hloubka-v40.md) · [Přímé porovnání](../../docs/protokoly/hloubka/comparison.csv) · [Síly a posuny](../../docs/protokoly/hloubka/faces.csv) · [Časová okna](../../docs/protokoly/hloubka/summary.csv)

## Ověření archivu

Z kořene repozitáře spusť s Pythonem 3.10+ a zapnutými příkazy `assert`

```sh
python3 Lab/Depth/series.py --audit
python3 Tools/verify.py
```

První příkaz potřebuje jen Python. Načte čtyři nové průběhy a čtyři kontrolní průběhy s dosahem 9 mm ze [v39](../../docs/protokoly/od-pocatku). Kontroluje dráhu vůči hladině, objem vody, vzdálenosti mezi částicemi, rozklad sil a nezávislou integraci rychlosti bloku po uvolnění. Z každé dvojice musí být stejná hloubka ponoření až po poslední snímek držení včetně. Kontroluje také společnou část obou příjezdů až po snímek 180 a znovu spočítá všechny tři tabulky.

Druhý příkaz vyžaduje také CMake 3.20+ a překladač C++17. Test `FluidJenda.Depth.Archive` kontroluje archiv a `FluidJenda.Depth.Fresh` počítá první čtyři snímky všech osmi variant. Porovná je s uloženými čísly s tolerancí 0,000001 v jednotkách daného sloupce a ověří odmítnutí neplatných argumentů.

## Úplný výpočet a přehrávač

```sh
python3 Lab/Depth/series.py --controls
python3 Lab/Depth/series.py --check
python3 Lab/Depth/web.py
python3 Lab/Depth/check_web.py
python3 Lab/Depth/movie.py
```

- Volba `--controls` spustí nové i kontrolní běhy ve dvou souběžných úlohách. Přepočítané kontrolní záznamy musejí souhlasit se všemi původními sloupci v39. Bez přepínače skript počítá pouze nové běhy. Pro přehrávač pak využije místní řezy v39 z `build/initial/series`, pokud už existují. Příkaz `--check` zopakuje vyhodnocení nad místními záznamy.
- Výstupy jsou v `build/depth`. Pro HTML potřebuješ i binární řezy vytvořené při simulaci. Kontrola samostatného souboru `Hloubka.html` a tvorba videa vyžadují Python Playwright a Chromium. Pro video `Hloubka.mp4` a obrázek `Hloubka.jpg` potřebuješ také FFmpeg.
- Video přehrává poslední sekundu držení a dvě sekundy volného pohybu při poloviční rychlosti. Na konci srovnává posuny ve stejném měřítku. Přehrávač zpřístupňuje všech sedm sekund od příjezdu a na rozdíl od závěrečného obrázku přizpůsobuje osu grafu vybrané dvojici.

Jednu variantu lze po sestavení spustit přímo

```sh
build/core/GapProbe pokus.csv 48 down depth 30
```

Argumenty jsou cesta, kontaktní odstup v desetinách mm (48 nebo 38), směr (`down` shora, `up` zdola), režim `depth` a snížení dna v mm (0 nebo 30). Na konec lze přidat počet snímků od 1 do 573 pro příjezd shora nebo do 789 pro příjezd zdola.

## Souřadnice a měření

V každé nádrži je podlaha na souřadnici z = 0. Při snížení dna o 30 mm proto přičteme 30 mm ke všem výškám bloku i ke klidové hladině. Původní výplň má 14 vrstev, hlubší 17. V obou vynecháme 15 × 15 × 9 pozic uvnitř bloku. Tři celé vrstvy přidají 3 × 33 × 27 = 2 673 částic po jednom mililitru. Celkem je v nádržích 10 449 a 13 122 ml vody.

Hladinu podle objemu počítáme v mm jako (objem vody v ml + 2 025) / 89,1. Hodnota 89,1 ml odpovídá jednomu mm výšky v nádrži 330 × 270 mm. Od hladiny odečteme mezeru a výšku bloku 90 mm. Při držení musí vyjít 32,5 mm. Souběžně odhadujeme výšku vody v okrajové části nádrže z počtu částic v pásu s plochou 45 000 mm².

| Událost | Čas přehrávače | Snímek shora | Snímek zdola |
|---|---:|---:|---:|
| Příjezd | 0 s | 153 | 369 |
| Poslední snímek držení | 5 s | 453 | 669 |
| První volný snímek | 5 + 1/60 s | 454 | 670 |
| Konec | 7 s | 573 | 789 |

- Nové soubory mají názvy jako `down-48.csv`. Odpovídající kontrola je `down-48-9.csv` z v39. Význam původních sloupců a intervalů popisuje [v39](../Initial/README.md).
- `floor_drop_mm` v souhrnech je snížení dna. Větší hodnota znamená hlubší nádrž. `summary.csv` obsahuje průměry, minima rozestupů a maxima počtů blízkých dvojic v jednotlivých fázích. `comparison.csv` porovnává příjezdy pro každou nádrž zvlášť. `direction_delta_N` odečítá sílu po příjezdu zdola od síly po příjezdu shora.
- `faces.csv` uvádí průměry před uvolněním za 0,2 a 1 s. `bottom_N` měří sílu vzhůru a `top_N` velikost síly dolů. Jejich rozdíl je `water_N`. Sloupce s `error_N` odečítají příslušnou klidovou hodnotu. `side_cover_mm` odhaduje překrytí horní stěny podle okrajového pásu.
- Sloupce od `first_shift_mm` dál popisují volný pohyb a jsou pro obě délky průměrování stejné. První a konečný posun vztahujeme k poloze při uvolnění. `last_second_shift_mm` a `last_half_s_shift_mm` uvádějí změnu za poslední sekundu a půlsekundu. Kladné hodnoty znamenají pohyb vzhůru.
