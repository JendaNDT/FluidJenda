# E05 · Porovnání dosahu 9 a 8 mm

[Výsledky v38](../../docs/protokoly/Dosah-v38.md) · [Vstupní stavy v37](../../docs/protokoly/restart) · [Archiv v38](../../docs/protokoly/dosah)

Příkazy spouštěj z kořene repozitáře. Pro kontrolu archivu stačí Python 3 se zapnutými příkazy `assert`. Nové výpočty potřebují CMake a překladač C++ jako ostatní zkoušky jádra.

```sh
python3 Lab/Range/series.py --audit
python3 Lab/Range/series.py
python3 Lab/Range/series.py --check
python3 Lab/Range/web.py
python3 Lab/Range/check_web.py
python3 Lab/Range/movie.py
```

- `--audit` ověří uložené CSV, přepočítá souhrn a porovná společné sloupce všech 1 920 kontrolních kroků s větví `zero` z v37 s tolerancí 0,000001.
- Bez přepínačů skript sestaví `RestartProbe`, rozbalí postupně vstupy do dočasných adresářů a spustí čtyři párové výpočty ve dvou souběžných úlohách. Výstupy vzniknou v `build/range/series`. Volba `--check` znovu prověří tyto místní výsledky.
- Jednu dvojici lze spustit přímo pomocí `build/core/RestartProbe vstup.state vystup.csv range 480`. Poslední argument je počet kroků od 1 do 480. Vynecháním slova `range` se vrátíš k pokusu v37.
- `web.py` vytvoří samostatný soubor `build/range/Dosah.html`. Poslední dva příkazy potřebují Python Playwright a Chromium. Pro výstupy `Dosah.mp4` a `Dosah.jpg` je potřeba také FFmpeg.

## Data

`down` je příjezd shora, `up` zdola. Číslo v názvu souboru je odstup od bloku v desetinách milimetru. Sloupec `branch` udává dosah v milimetrech. Krok 0 obsahuje výchozí polohy před prvním impulsem a do průměrů nevstupuje. Význam původních sloupců popisuje [v37](../Restart/README.md).

Po každém kroku prochází `Spacing.h` sousední buňky o hraně 10 mm v nádrži 330 × 270 × 360 mm. Každou dvojici počítá jednou podle vzdálenosti středů ve 3D. Měření vyžaduje alespoň jednu dvojici pod blokem blíž než 10 mm, aby obě minima byla přesná.

- `min_mm` a `gap_min_mm` jsou minima pro celou nádrž a pro dvojice s oběma středy v mezeře pod blokem.
- `pairs_8`, `pairs_6` a `pairs_1` udávají počet dvojic v nádrži se vzdáleností přísně pod příslušnou mezí v mm. `gap_pairs_8` vyžaduje oba středy v mezeře.
- `summary.csv` uvádí první krok, kroky 1–96, 385–480 a 1–480 včetně krajů. U vzdáleností bere minimum, u `peak_pairs_6` a `peak_pairs_1` maximum a u ostatních měřených veličin aritmetický průměr. `error_N` je síla vody po odečtení klidového vztlaku, `net_N` po odečtení tíhy. `bottom_contact_N` odečítá příspěvek korekcí hustoty od síly na spodní stěnu.

## Přehrávač a testy

Pohled shora zaznamenává kroky 0–8 a pak každý čtvrtý krok. Barva bodu vyjadřuje vzdálenost nejbližšího souseda v prostoru, včetně sousedů mimo půdorys bloku. Pro zobrazení ji ukládáme v tisícinách milimetru a hodnoty od 10 mm výš zobrazujeme stejně. Oranžová označuje menší rozestup. Číselné minimum vedle mapy vyžaduje oba body uvnitř mezery. Grafy používají všechny kroky.

`python3 Tools/verify.py` zahrnuje i tři testy `FluidJenda.Range`. Test `Spacing` porovnává prostorovou mřížku s přímým výpočtem všech dvojic na malém vzorku, `Fresh` opakuje první čtyři kroky obou variant ze všech vstupů a `Archive` kontroluje celý uložený soubor měření.
