# E05 · Vychýlení a návrat ponořeného bloku

[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.html) · [Výsledky](../../docs/protokoly/Vychyleni-v51.md) · [Data a čtyři výchozí stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni-data.zip)

Otevři stažený HTML soubor v prohlížeči. Obsahuje všech 28 měření a funguje offline. Zelená čára značí blok držený na místě. Oranžový se nejdřív zvedne, modrý nejdřív klesne. Oba se vrátí za 0,3 s do stejné výšky jako zelený.

- **Z** přepíná celý záznam a detail pěti sekund po návratu. Nulový čas v grafu se mění podle zobrazení. Tabulka používá vždy čas od návratu.
- **1**, **2** a **3** zvolí vychýlení 0,5, 1 a 2,5 mm. **R** přepne odstup částic od bloku, **↑** a **↓** přepnou původní příjezd do výchozí polohy.
- **Mezerník** spustí nebo pozastaví přehrávání. **←** a **→** posunou čas o 1/60 s. **Home** a **End** přejdou na krajní hodnoty. Čas lze volit i tažením v grafu.
- Interval nad tabulkou vybere šest snímků, posune kurzor na poslední z nich a zvýrazní je v grafu. Čísla nad grafem ukazují jednotlivý snímek, tabulka průměr za šest snímků.

## Ověření a opakování

Z kořene repozitáře s Pythonem 3.10+ zkontroluješ uložené průběhy a odvozené tabulky bez překladače. Ve Windows lze místo `python3` použít `py -3`.

```sh
python3 Lab/Excursion/series.py --audit
```

Nový výpočet vyžaduje CMake 3.20+, překladač C++17 a ZIP v51 nebo [ZIP v50](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava-data.zip). Ulož archiv do kořene repozitáře nebo uveď vlastní cestu. Program načte pouze čtyři stavy při 50 % a zkontroluje jejich SHA-256. Lze použít i adresář obsahující tyto čtyři soubory.

```sh
python3 Lab/Excursion/series.py --states Vychyleni-data.zip --workers 2
```

Výpočet zahrnuje 71 232 časových kroků na CPU. Dílčí soubory a souhrny se ukládají do `build/excursion/series`. Parametr `--probe` přijímá cestu k sestavenému ExcursionProbe. Volba `--check` znovu sestaví tabulky z dílčích CSV bez nové simulace. Uložené výsledky v repozitáři se nepřepisují. Zveřejněná data vznikla na Linuxu x86-64 s GCC 14 v režimu Release.

Pro jeden pokus z adresáře s programem a rozbalenými stavy lze použít například tento příkaz.

```sh
./ExcursionProbe runs/down-38-50.csv.state pokus.csv 2500
```

Poslední argument je podepsaná výchylka v mikrometrech. Platné jsou 0, ±500, ±1000 a ±2500. Kladné číslo posune blok nejprve nahoru. Při nulové výchylce proběhne stejný počet kroků s nehybným blokem.

## Kontroly

Program přehraje kontrolní krok z uloženého stavu na samostatné kopii. Následně obnoví původní polohy a rychlosti, zkontroluje čas, objem vody, vzdálenost částic od bloku a rozklad impulsů při každém kroku. První krok nehybné varianty musí navíc znovu odpovídat čtyřem uloženým impulsům.

- `FluidJenda.Excursion.Fresh` vytvoří krátký stav z mřížky, projde všech sedm pohybů a ověří odmítnutí poškozených dat. Na analytickém příkladu zkontroluje párování, znaménka i vyloučení posledního snímku pohybu z prvního okna.
- `FluidJenda.Excursion.Archive` přepočítá z uložených průběhů statistiky a rozdíly proti kontrolám.

## Tabulky

- `traces.csv` uvádí 318 snímků každého běhu. `direction` znamená původní příjezd (down shora, up zdola), `radius_mm` odstup částic od bloku a `offset_mm` podepsanou maximální výchylku. `gap_mm` je poloha spodní stěny nad dnem na konci snímku. Síly jsou průměry za osm kroků. Výslednice `water_N` je spodní minus horní síla. `below_ml` počítá částice pod půdorysem bloku a `rms_mm_s` je kvadratický průměr rychlostí všech částic.
- `cases.csv` uvádí změny proti nehybné kopii za 100 ms končících v čase `end_ms` od návratu. Změny na stěnách se odečítají, příspěvky kontaktu a korekce hustoty se sčítají.
- `pairs.csv` obsahuje podepsaný rozdíl mezi dvojicemi ze stejného stavu. Od varianty nejdřív nahoru odečítáme variantu nejdřív dolů.
- `summary.csv` průměruje velikosti rozdílů mezi opačnými pohyby přes čtyři výchozí stavy. Velikost změny vůči kontrole se průměruje přes všech osm vychýlení dané velikosti.

## Přehrávač a video

Generátor čte ověřená data. Test a video vyžadují Python Playwright a Chromium. Pro video je navíc potřeba FFmpeg s libx264. Výstupy najdeš v `build/excursion`.

```sh
python3 Lab/Excursion/web.py
python3 Lab/Excursion/check_web.py
python3 Lab/Excursion/movie.py
```
