# E05 · Vztlak při stálém nastavení od naplnění nádrže

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.html) · [Výsledky](../../docs/protokoly/Priprava-v50.md) · [Výchozí stavy a data](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava-data.zip)

Otevři stažený HTML soubor v prohlížeči. Obsahuje všechna měření a funguje offline. Vlevo vidíš [v49](../Calibration/README.md), vpravo v50. Oba grafy používají stejný čas i stupnici. Stiskem **Z** přizpůsobíš svislou stupnici vpravo novým hodnotám, dalším stiskem se vrátíš ke společnému měřítku.

- **Mezerník** spustí nebo pozastaví přehrávání. **←** a **→** posunou čas o krok. **Home** a **End** přejdou na krajní hodnoty. Tažení v jednom grafu posouvá oba.
- **R** přepne odstup středu částic od bloku, **↑** a **↓** přepnou příjezd shora a zdola. **D** zobrazí velikost rozdílu mezi oběma příjezdy.
- Interval nad tabulkou ovlivňuje jen souhrn. Každá dvojice čísel ukazuje původní hodnotu vlevo a novou vpravo.

## Zopakování

V kořeni repozitáře s Pythonem 3.10+ ověříš uložené tabulky bez sestavování. Ve Windows můžeš použít `py -3` místo `python3`.

```sh
python3 Lab/Prepared/series.py --audit
```

K dalším dvěma způsobům výpočtu potřebuješ CMake 3.20+ a překladač C++17. První příkaz načte dvanáct připravených stavů z archivu v50 a zopakuje vždy posledních 100 ms. Ulož ZIP do kořene repozitáře nebo uveď vlastní cestu. Druhý příkaz začne s počáteční mřížkou částic a znovu spočítá i celé příjezdy a držení bloku. Úplná příprava je mnohem náročnější.

```sh
python3 Lab/Prepared/series.py --states Priprava-data.zip
python3 Lab/Prepared/series.py --fresh --workers 2
```

Obě varianty zapisují do `build/prepared/series`. Příkaz `--check` znovu sestaví souhrny z dílčích CSV v této složce. Zdrojová měření v repozitáři se nepřepisují. Pro reprodukci kontrolních průběhů používáme GCC 14 na Linuxu x86-64, sestavení Release bez rychlých matematických optimalizací typu fast-math. Změny zaokrouhlování mohou ovlivnit dlouhou přípravu.

## Jak spolu programy pracují

Například pro příjezd zdola s poloměrem kontaktu 3,8 mm a příspěvkem 60 % spustí skript následující dvojici příkazů v adresáři se sestavenými programy.

```sh
./GapProbe up-38-60 38 up prepared 30 60
./CalibrationProbe up-38-60.csv.state up-38-60-force.csv 60
```

- `GapProbe` nastaví příspěvek před vytvořením počáteční mřížky. Sleduje celý příjezd, uložení bloku ve výšce 47,5 mm a držení po dobu 10,3 s. Uloží polohy a rychlosti, čas a čtyři kontrolní impulsy následujícího kroku.
- `CalibrationProbe` ověří kontrolní krok s původními rychlostmi. Obnoví polohy, jednou vynuluje rychlosti vody a s původním příspěvkem spočítá dalších 48 kroků. Bez posledního argumentu zůstává zachovaný režim v49.
- `FluidJenda.Prepared.Fresh` ověřuje všechny tři hodnoty na krátkém pokusu, odmítnutí nesprávného příspěvku a shodu 50 % s dřívějším postupem. `FluidJenda.Prepared.Archive` kontroluje tabulky, bilanci sil a shodu všech 192 kontrolních kroků s v49.

## Data

Tabulky `traces.csv`, `cases.csv`, `history.csv` a `summary.csv` mají [stejný význam jako ve v49](../Calibration/README.md#soubory-csv). Soubor `changes.csv` obsahuje změny v50 minus v49 v newtonech pro všechny tři časové intervaly. Záporná změna odpovídá snížení dané veličiny.

V `preparation.csv` je pro každý pokus první síla po otevření simulace, síla při dokončení příjezdu a na konci držení, kvadratický průměr rychlostí částic a objem vody pod blokem. Poslední dva sloupce shrnují poslední sekundu před nulováním rychlostí. Hodnoty síly v přípravě jsou průměry za 1/60 s, v měření za 1/480 s. Archiv obsahuje i původní záznamy příprav a soubory `*.csv.state` v adresáři `runs`.

## Přehrávač a video

Generátor čte ověřená data v49 a v50. Test a video vyžadují Python Playwright a Chromium. Pro video je navíc potřeba FFmpeg s libx264. Výstupy najdeš v `build/prepared`.

```sh
python3 Lab/Prepared/web.py
python3 Lab/Prepared/check_web.py
python3 Lab/Prepared/movie.py
```
