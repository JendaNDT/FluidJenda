# E05 · Vliv rychlosti pohybu

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.html) · [Závěrečný protokol](../../docs/protokoly/Tempo-v52.md) · [Data a výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo-data.zip)

## Ovládání

Otevři HTML soubor v prohlížeči. Pracuje offline. Zelená čára ukazuje sílu na nehybný blok. Oranžový se nejprve zvedne o 2,5 mm, modrý o stejnou vzdálenost klesne. Oba se vrátí na původní místo. Doba jedné cesty je polovina doby celého pohybu.

- **1**, **2**, **3** vyberou 0,15, 0,30 nebo 0,60 s. **↑** a **↓** přepnou původní příjezd do výchozí polohy, **R** přepne odstup částic.
- **T** přepíná svislou sílu vody na celý blok v N a průměrný tlak na spodní stěnu v Pa. Bílá přerušovaná čára v režimu síly je teoretický vztlak v klidu.
- **Z** přepne čas od začátku pohybu a detail pěti sekund po návratu. Tabulka používá vždy čas od návratu. Tři intervaly vybírají šest snímků, každý po 1/60 s.
- **Mezerník** spustí nebo pozastaví přehrávání. **←** a **→** posunou čas o snímek. Čas lze volit i tažením v grafu.

## Opakování

Z kořene repozitáře s Pythonem 3.10+ zkontroluješ uložená data bez překladače. Ve Windows lze místo `python3` použít `py -3`.

```sh
python3 Lab/Speed/series.py --audit
```

Nový výpočet vyžaduje CMake 3.20+, překladač C++17 a archiv v52, v51 nebo v50. Ulož ZIP do kořene repozitáře nebo uveď vlastní cestu. Čtyři původní stavy při 50 % se ověří pomocí SHA-256. Výpočet zahrnuje 98 496 kroků na CPU.

```sh
python3 Lab/Speed/series.py --states Tempo-data.zip --workers 2
```

Skript sestaví ExcursionProbe a uloží výsledky do `build/speed/series`. Parametr `--probe` přijímá cestu k sestavenému programu. Volba `--check` znovu sestaví tabulky z dílčích CSV. Zdrojová měření v repozitáři se nepřepisují. Měření vznikla na Linuxu x86-64 s GCC 14 v režimu Release. Při jiném zaokrouhlování může přísné porovnání s v51 odhalit rozdíly.

Příklad jednoho běhu s rozbalenými stavy, výchylkou +2 500 µm a dobou jedné cesty 600 ms je uveden níže. Volitelný poslední argument má výchozí hodnotu 150.

```sh
./ExcursionProbe runs/down-38-50.csv.state trial.csv 2500 600
```

## Kontroly a výsledky

- `FluidJenda.Speed.Windows` ověřuje umístění časových oken u všech rychlostí, převod síly na tlak a odmítnutí nepodporovaných časů.
- `FluidJenda.Speed.Archive` přepočítá všechny tabulky. Při 150 ms vyžaduje shodu všech zaznamenaných polí s v51. U každé nehybné kontroly ověří shodu s odpovídajícím začátkem nejdelšího běhu.
- `traces.csv.gz` v repozitáři obsahuje úplné průběhy. V ZIPu je přímo `traces.csv`. Oproti [v51](../Excursion/README.md#tabulky) přibyla doba jedné cesty `leg_ms`. Jeden snímek zahrnuje osm kroků. Tlak v Pa je `bottom_N / 0.0225`.
- `cases.csv` uvádí průměry za 100 ms končících v čase `end_ms` od návratu a změny proti nehybné kopii ve stejném čase. `pairs.csv` odečítá variantu nejdřív dolů od varianty nejdřív nahoru.
- `summary.csv` průměruje velikosti rozdílů mezi opačnými pohyby přes čtyři stavy. Změny vůči kontrole a odchylky od teoretického vztlaku počítá v absolutní hodnotě přes osm pohybů každé rychlosti.

## Přehrávač a video

Generátor čte ověřená data. Test a video vyžadují Python Playwright a Chromium. Pro video je navíc potřeba FFmpeg s libx264. Výstupy najdeš v `build/speed`.

```sh
python3 Lab/Speed/web.py
python3 Lab/Speed/check_web.py
python3 Lab/Speed/movie.py
```
