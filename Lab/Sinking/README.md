# E05 · Deset sekund pod hladinou

[Protokol v41](../../docs/protokoly/Klesani-v41.md) · [Měření po sekundách](../../docs/protokoly/klesani/seconds.csv) · [Souhrn za delší úseky](../../docs/protokoly/klesani/summary.csv)

V hlubší nádrži z [v40](../Depth/README.md) opakujeme oba směry příjezdu a oba kontaktní odstupy. Jedinou změnou pokusu je delší záznam po uvolnění. Výpočet běží od naplnění až do konce bez obnovení stavu z disku. Záporný posun znamená pokles.

## Kontrola uložených dat

Z kořene repozitáře s Pythonem 3.10+ a zapnutými příkazy `assert` spusť

```sh
python3 Lab/Sinking/series.py --audit
python3 Tools/verify.py
```

První příkaz vystačí s Pythonem. Pro všechny čtyři běhy ověří kontroly z v40 včetně objemu vody, vzdáleností částic, ponoření, rozkladu sil a rychlosti vypočtené z impulsů. Od počátečního stavu až po čas 2 s porovná každý číselný sloupec s příslušným souborem z [hlubší nádrže v40](../../docs/protokoly/hloubka). Tolerance je 0,000001 v jednotkách daného sloupce. Znovu sestaví obě tabulky a porovná je s archivem.

Druhý příkaz potřebuje také CMake 3.20+ a překladač C++17. Testy `FluidJenda.Sinking` zahrnují kontrolu archivu, návrat do původní polohy, rovnoměrně zrychlený pohyb i chybný údaj o rychlosti, hranice časových oken, čtyři nové snímky každého běhu a odmítnutí neplatných argumentů.

## Úplný výpočet a výstupy pro telefon

```sh
python3 Lab/Sinking/series.py
python3 Lab/Sinking/series.py --check
python3 Lab/Sinking/web.py
python3 Lab/Sinking/check_web.py
python3 Lab/Sinking/movie.py
```

- První příkaz spustí nejvýše dvě simulace současně. Zapíše záznamy, binární řezy a tabulky do `build/sinking/series`. Přepínač `--check` zopakuje vyhodnocení těchto místních běhů bez nové simulace.
- Přehrávač vyžaduje místní soubory CSV i řezy `*.csv.bin`. Pro kontrolu HTML a tvorbu videa potřebuješ Python Playwright a Chromium. Pro video také FFmpeg. Všechny výsledky najdeš v `build/sinking` jako `Klesani.html`, `Klesani.jpg` a `Klesani.mp4`.
- Po sestavení lze jeden běh spustit přímo pomocí `build/core/GapProbe pokus.csv 48 down sink 30`. Zvol odstup v desetinách mm (48 nebo 38) a směr příjezdu (`down` shora, `up` zdola). Režim `sink` vyžaduje snížení dna o 30 mm. Poslední volitelný argument je číslo koncového snímku od 1 do 1 053 shora nebo do 1 269 zdola.

## Časová osa

| Událost | Čas vůči uvolnění | Snímek shora | Snímek zdola |
|---|---:|---:|---:|
| Příjezd | −5 s | 153 | 369 |
| Poslední snímek držení | 0 s | 453 | 669 |
| První volný snímek | 1/60 s | 454 | 670 |
| Konec v40 | 2 s | 573 | 789 |
| Konec v41 | 10 s | 1 053 | 1 269 |

Ve v40 začínal přehrávač při příjezdu. Ve v41 je počátkem uvolnění. Přehrávač ukazuje okamžitou polohu a rychlost bloku. U sil a rychlostí vody zobrazuje klouzavý průměr z posledních 12 snímků. V čase 0 s jde o posledních 0,2 s držení. Poté průměr začíná znovu prvním volným snímkem. Řez ukazuje středy částic ve vrstvě silné 10 mm uprostřed nádrže s přesností zápisu 0,1 mm. Pro drobné změny polohy použij graf a čísla z CSV.

## Jak číst tabulky

Soubory jako `up-38.csv` zachovávají formát [v40](../Depth/README.md) a [v39](../Initial/README.md). V obou souhrnných tabulkách značí `direction` směr příjezdu a `radius_mm` kontaktní odstup od bloku.

- V `seconds.csv` je 40 řádků. Pro každou sekundu započítáme snímky `first_frame` až `last_frame` včetně. Impuls náleží konci kroku. Počáteční polohu a rychlost čteme ze snímku těsně před tímto rozsahem. Žádný impuls se nezapočítá dvakrát.
- `gap_mm` je koncová mezera nade dnem, `shift_mm` posun od uvolnění, `change_mm` změna za daný interval. `travel_mm` sčítá absolutní změny při 60 Hz. Jde o dolní odhad dráhy, protože změny směru mezi snímky mohou uniknout. `span_mm` je rozdíl nejvyšší a nejnižší polohy včetně počáteční.
- `mean_velocity_mm_s` dělí změnu polohy délkou intervalu. `end_velocity_mm_s` je rychlost na konci a `peak_speed_mm_s` největší zachycená absolutní rychlost v dané sekundě.
- `water_N` je průměrná síla vody vzhůru. Platí `bottom_N − top_N = contact_N + density_N`. Odchylky spodní a horní síly od hydrostatického odhadu podle objemové hladiny uvádějí `bottom_error_N` a `top_error_N`. Jejich rozdíl `error_N` odečítá od síly vody klidový vztlak. Sloupec `net_N` odečítá tíhu. Za každou sekundu ověřujeme, že výsledný impuls odpovídá změně hybnosti bloku.
- `layer_mm_s` a `rms_mm_s` průměrují kvadratickou střední rychlost částic pod blokem a v celé nádrži. `below_ml`, `on_block_ml` a `on_floor_ml` udávají průměrný objem pod blokem, z toho v kontaktu s blokem a se dnem. `min_mm` a `gap_min_mm` jsou minima vzdálenosti mezi středy částic v nádrži a pod blokem.
- V `summary.csv` porovnáváme intervaly 0–2, 2–10, 5–10, 8–10, 9–10 a 0–10 s. Každý řádek obsahuje i počáteční a koncovou mezeru. Intervaly se překrývají.
