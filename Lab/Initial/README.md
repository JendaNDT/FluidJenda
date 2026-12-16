# E05 · Dosah odpuzování od počátku

[Protokol v39](../../docs/protokoly/OdPocatku-v39.md) · [Přímé porovnání](../../docs/protokoly/od-pocatku/comparison.csv) · [Časová okna](../../docs/protokoly/od-pocatku/summary.csv)

Příkazy se spouštějí z kořene repozitáře. Pro archiv stačí Python 3.10+ se zapnutými příkazy `assert`. Nové výpočty používají CMake 3.20+ a překladač C++17.

## Ověření a opakování

```sh
python3 Lab/Initial/series.py --audit
python3 Tools/verify.py
```

První příkaz kontroluje osm uložených průběhů včetně všech společných sloupců čtyř kontrolních běhů proti [archivu v36](../../docs/protokoly/vydrz). Tolerance je 0,000001 v jednotkách daného sloupce. Obě dráhy se shodují do konce původní krátké zastávky včetně snímku 180. Skript ověřuje také pohyb po uvolnění nezávislou integrací výsledné síly, objem vody, součet příspěvků obou stran bloku, vrstvy částic a soulad minim s počty párů. Obě souhrnné tabulky znovu spočítá.

Ve druhém příkazu proběhne i test `FluidJenda.Initial.Archive` a krátký výpočet `FluidJenda.Initial.Fresh`. Ten opakuje první čtyři snímky všech osmi variant a kontroluje odmítnutí nepodporovaného dosahu a délky záznamu. Pro nový úplný výpočet a sestavení přehrávače spusť postupně

```sh
python3 Lab/Initial/series.py
python3 Lab/Initial/series.py --check
python3 Lab/Initial/web.py
python3 Lab/Initial/check_web.py
python3 Lab/Initial/movie.py
```

První příkaz spustí dvě úlohy souběžně. Výstupy ukládá do `build/initial/series`. Přepínač `--check` zopakuje vyhodnocení nad těmito soubory. Přehrávač vyžaduje místní binární řezy vytvořené při simulaci. Kontrola přehrávače a video potřebují Python Playwright a Chromium, video navíc FFmpeg. V `build/initial` vzniknou `OdPocatku.html`, `OdPocatku.mp4` a závěrečný přehled `OdPocatku.jpg`.

Jednotlivý běh, například po příjezdu shora s kontaktním odstupem 4,8 mm a dosahem 8 mm, lze spustit přímo po sestavení programu

```sh
build/core/GapProbe pokus.csv 48 down initial 8
```

Za poslední parametr lze doplnit počet snímků od 1 do 573 pro `down` nebo 789 pro `up`. Hodnota 8 nebo 9 se převádí na podíl rozteče 10 mm ještě před voláním `ParticleLiquid::Reset`. Po naplnění už do nastavení ani rychlostí nezasahujeme.

## Jak číst data

Soubory mají tvar `směr-odstup-dosah.csv`. Směr `down` odpovídá příjezdu shora, `up` zdola. Odstup od bloku se zapisuje v desetinách mm a dosah v mm. Původní sloupce popisuje [v36](../Hold/README.md). Záznam začíná naplněním. Čas přehrávače je vůči němu posunutý, aby se daly porovnat různě dlouhé příjezdy.

| Událost | Čas v přehrávači | Snímek shora | Snímek zdola |
|---|---:|---:|---:|
| Příjezd | 0 s | 153 | 369 |
| Poslední snímek držení | 5 s | 453 | 669 |
| První snímek volného pohybu | 5 + 1/60 s | 454 | 670 |
| Konec | 7 s | 573 | 789 |

- `range_mm` je dosah odpuzování. `steps` počítá přijaté kroky v rámci jednoho snímku při 60 Hz. Snímek nula popisuje pravidelnou mřížku s roztečí 10 mm před prvním krokem.
- [Kontrola rozestupů](../Range/Spacing.h) po každém kroku prohledá sousední buňky v prostoru. `min_mm` a `gap_min_mm` uchovávají nejmenší vzdálenost za snímek v celé nádrži a pod blokem. V mezeře musí být oba středy pod spodní stěnou uvnitř půdorysu.
- `peak_pairs_8`, `peak_pairs_6`, `peak_pairs_1` jsou nejvyšší počty dvojic současně pod příslušnou mezí v mm během snímku. `peak_gap_pairs_8` sleduje dvojice pod blokem. Maxima mohou pocházet z různých kroků.
- `summary.csv` uvádí uzavřené intervaly snímků. `gap_mm` a `velocity_mm_s` popisují konec okna, `change_mm` je změna proti snímku před oknem. Minimum a maximum se vybírají za celý interval. Ostatní měřené veličiny se průměrují. `error_N` odečítá od síly vody klidový vztlak a `net_N` tíhu bloku.
- `comparison.csv` srovnává průměry před uvolněním za 0,2 a 1 s. `direction_delta_N` je rozdíl sil po příjezdu shora a zdola. `mean_abs_error_N` průměruje absolutní odchylky dvou směrů od vztlaku. Poslední tři sloupce popisují oba posuny po dvou sekundách volného pohybu a vzdálenost konečných poloh.

Přehrávač zobrazuje řez středem nádrže o tloušťce 10 mm. Body jsou středy částic se souřadnicemi zaokrouhlenými na 0,1 mm. Graf polohy a číselné údaje vycházejí přímo z měření. Časový průměr sil a rychlostí vody za posledních 0,2 s se po příjezdu i po uvolnění počítá od prvního snímku nové fáze. Samotný snímek příjezdu ukazuje poslední interval přesunu.
