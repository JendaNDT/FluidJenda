# E05 · Kalibrace příspěvku stěn

Stáhni [Kalibrace.html](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.html) a otevři ho v prohlížeči. Soubor obsahuje hotová měření. Funguje offline bez Unreal Enginu a překladače. [Protokol a výsledky](../../docs/protokoly/Kalibrace-v49.md)

- **Mezerník** spustí nebo pozastaví přehrávání. **←** a **→** posunou měření o krok. **Home** a **End** přejdou na krajní hodnoty. Čas můžeš vybírat i tažením v grafu.
- **R** přepne odstup středu částic od bloku, **↑** a **↓** přepnou příjezd shora a zdola. **D** zobrazí velikost rozdílu mezi oběma příjezdy.
- Tři časové intervaly nad tabulkou mění pouze souhrn. Tabulka vždy zahrnuje oba příjezdy i oba odstupy.

## Zopakování

V kořeni repozitáře s Pythonem 3.10+ ověř uložené tabulky. Ve Windows lze místo `python3` použít `py -3`.

```sh
python3 Lab/Calibration/series.py --audit
```

Nový výpočet vyžaduje CMake 3.20+, překladač C++17 a [Kalibrace-data.zip](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace-data.zip). Ulož ZIP do kořene repozitáře nebo uveď vlastní cestu. Archiv se čte přímo.

```sh
python3 Lab/Calibration/series.py --states Kalibrace-data.zip
```

Lze použít i ZIP z v46 až v48 nebo adresář se čtyřmi soubory `*.csv.state`. Přípravu od naplnění popisuje [v46](../Gravity/README.md). Parametr `--probe` přijímá cestu k sestavenému programu CalibrationProbe. Výsledky vzniknou v `build/calibration/series`. Příkaz `--check` znovu sestaví tabulky z dílčích souborů v tomto adresáři. Zdrojová měření v repozitáři se nepřepisují.

## Kontroly

Program ověří každý vstup přehráním kontrolního kroku s původními rychlostmi. Pro každou ze tří variant obnoví původní polohy a jednou vynuluje rychlosti. Kontroluje čas, objem, odstup částic od povrchu bloku a rozklad impulsů. První krok při 50 % se porovnává s měřením v46.

- `FluidJenda.Calibration.Fresh` vytvoří vlastní zkrácený pokus. Porovná první krok s GravityProbe, zkontroluje rozlišení variant i odmítnutí poškozených dat.
- `FluidJenda.Calibration.Archive` přepočítá z uložených průběhů statistiky a rozdíly příjezdů.

## Soubory CSV

- `traces.csv` obsahuje 576 kroků. `bottom` a `top` označují velikosti svislých sil na spodní a horní stěně. Každá se skládá z přímého kontaktu a příspěvku při korekci hustoty. `water_N` je spodní minus horní síla. `rms_mm_s` je kvadratický průměr rychlostí částic a `total_ml` celkový objem vody.
- `history.csv` páruje příjezdy ve stejném čase při stejném odstupu a nastavení. Uvádí rozdíl zdola minus shora a jeho velikost.
- `cases.csv` shrnuje jednotlivé dráhy. `down` značí příjezd shora, `up` zdola. Časový interval v ms zahrnuje kroky ukončené po začátku intervalu až po jeho konec včetně.
- `summary.csv` shrnuje vždy čtyři dráhy. `bias_N` je odchylka průměru od reference, `mae_N` průměr absolutních odchylek, `mean_sd_N` průměr směrodatných odchylek jednotlivých průběhů. Poslední dva sloupce udávají průměr a maximum velikostí rozdílu mezi příjezdy.

## Přehrávač a video

Generátor čte ověřená data z `docs/protokoly/kalibrace`. Test a video vyžadují Python Playwright a Chromium. Pro video je navíc potřeba FFmpeg s libx264. Výstupy najdeš v `build/calibration`.

```sh
python3 Lab/Calibration/web.py
python3 Lab/Calibration/check_web.py
python3 Lab/Calibration/movie.py
```
