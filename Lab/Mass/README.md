# E05 · Tři hmotnosti pod vodou

[Protokol v42](../../docs/protokoly/Hmotnost-v42.md) · [Přehled 12 průběhů](../../docs/protokoly/hmotnost/overview.csv) · [Prvních osm kroků](../../docs/protokoly/hmotnost/steps.csv) · [Časové intervaly](../../docs/protokoly/hmotnost/windows.csv)

## Ověření archivu

Z kořene repozitáře s Pythonem 3.10+ a zapnutými příkazy `assert` spusť

```sh
python3 Lab/Mass/series.py --audit
python3 Lab/Mass/test_mass.py
python3 Tools/verify.py
```

První dva příkazy vystačí s Pythonem. Kontrola archivu sestaví příjezd, pět sekund držení a deset sekund volného pohybu pro všechny hmotnosti. Ověří platnost dat jako ve [v41](../Sinking/README.md) a integruje síly se skutečnou hmotností každého bloku. Znovu vyhodnotí všechny časové intervaly a porovná je s uloženými čísly. Samostatný test používá konstantní klidový vztlak a ověřuje i odmítnutí chybné hmotnosti, polohy a impulsu.

Poslední příkaz vyžaduje CMake 3.20+ a překladač C++17. Testy `FluidJenda.Mass.Balance`, `FluidJenda.Mass.Fresh` a `FluidJenda.Mass.Archive` ověřují výpočet na známých hodnotách, rozdělení jedné náplně na tři samostatné simulace v C++ a archiv. Rychlá zkouška v C++ uvolní blok hned z počáteční mřížky v mezeře 50 mm. Slouží pouze ke kontrole integrace ve všech šesti kombinacích hmotnosti a kontaktního odstupu.

## Úplný výpočet

```sh
python3 Lab/Mass/series.py
python3 Lab/Mass/series.py --check
```

První příkaz sestaví `GapProbe` a spustí nejvýše dvě úlohy současně. Druhý zopakuje vyhodnocení nad místními výstupy v `build/mass/series`. Jednu výchozí situaci lze po sestavení spustit přímo

```sh
build/core/GapProbe pokus 48 down mass 30
```

- První argument je základ názvu výstupů, další jsou kontaktní odstup v desetinách mm (48 nebo 38), příjezd (`down` shora, `up` zdola), režim `mass` a snížení dna o 30 mm. Na konec lze přidat 1 až 600 volných snímků pro kratší zkoušku. Tabulky a přehrávač očekávají 600.
- `pokus.csv` zachycuje celou přípravu. V okamžiku uvolnění si program uloží v paměti stav kapaliny včetně času a rychlostí částic a výšku bloku. Pro každou hmotnost zkopíruje stejný stav a začne s nulovou rychlostí bloku. Změnu hmotnosti použije v nastavení tělesa i v integraci pohybu.
- `pokus-1694.csv` a `pokus-2025.csv` obsahují volný pohyb lehkého a neutrálního bloku. U `pokus-2356.csv` přepočítáme první volný snímek. Celou přípravu i tento snímek kontrolujeme po jednotlivých sloupcích proti [v41](../../docs/protokoly/klesani) v toleranci 0,000001. Desetisekundový průběh těžkého bloku čteme z v41.
- Ke každé větvi vzniká soubor `*.csv.steps` s prvními osmi kroky a `*.csv.bin` s řezy. Společný řez v okamžiku uvolnění pochází z `pokus.csv.bin`.

## Co znamenají čísla

V archivu jsou vždy čtyři kombinace příjezdu a odstupu. Například `up-38-1694.csv` začíná prvním volným snímkem bloku o hmotnosti 1 694 g po příjezdu zdola s odstupem 3,8 mm. Původní čísla snímků a jednotky zachováváme podle [v41](../Sinking/README.md). Kladné znaménko označuje směr vzhůru.

- `steps.csv` uvádí 96 kroků po 1/480 s. Při výpočtu nejdřív posuneme blok jeho dosavadní rychlostí, pak vyřešíme vodu a změníme rychlost bloku. Z toho vyplývá shodný první impuls vody u všech hmotností téže výchozí situace. Kontrolujeme jeho dolní a horní příspěvek zvlášť. Sloupce s koncovkou `_Ns` udávají impuls v N·s. Integrace s tíhou musí reprodukovat polohu a rychlost v každém kroku a součet impulsů musí odpovídat prvnímu snímku.
- `overview.csv` má jeden řádek na průběh. `static_net_N` je klidový vztlak po odečtení tíhy. `first_water_Ns` a `first_net_Ns` jsou impuls vody a výsledný impuls v prvním kroku. Rychlosti po jednom a po osmi krocích rozlišují `first_velocity_mm_s` a `frame1_velocity_mm_s`. Posuny se počítají od uvolnění. `travel_mm` sčítá absolutní změny při 60 Hz. `min_cover_mm` a `min_side_cover_mm` měří nejmenší překrytí horní stěny podle objemové hladiny a podle odhadu z okraje nádrže. `min_spacing_mm` sleduje nejmenší vzdálenost mezi středy částic.
- `windows.csv` obsahuje první snímek, prvních 0,2 s, úseky 0–2, 2–10 a 0–10 s a deset jednotlivých sekund. Intervalu patří impulsy po jeho začátku až do koncového snímku včetně. Průměrná síla vody je `bottom_N − top_N`. Po odečtení tíhy dostaneme `net_N`, po odečtení klidového vztlaku `error_N`. Pro každý interval musí součin výsledné síly a délky intervalu souhlasit se změnou hybnosti. Odchylky spodní a horní síly porovnáváme s hydrostatickým tlakem v příslušné hloubce.

## Přehrávač a video

```sh
python3 Lab/Mass/web.py
python3 Lab/Mass/check_web.py
python3 Lab/Mass/movie.py
```

Pro zobrazení částic potřebuješ místní výstupy celé v42 a binární řezy v41. Pokud chybějí soubory `build/sinking/series/*.csv.bin`, vytvoří je `python3 Lab/Sinking/series.py`. Před použitím kontrolních řezů kontrolujeme shodu všech společných řezů včetně prvního volného snímku těžkého bloku.

Soubory `Hmotnost.html`, `Hmotnost.mp4` a `Hmotnost.jpg` najdeš v `build/mass`. Kontrola přehrávače vyžaduje Python Playwright a Chromium. Pro sestavení videa je potřeba také FFmpeg. Přehrávač lze po vytvoření používat offline. Video běží dvojnásobnou rychlostí se zastavením při uvolnění a na konci každé skupiny.
