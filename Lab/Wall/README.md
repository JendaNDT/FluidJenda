# E05 · Stěny bloku a hustota vody

[Protokol v48](../../docs/protokoly/Steny-v48.md) · [Síly](../../docs/protokoly/steny/forces.csv) · [Příspěvky po fázích](../../docs/protokoly/steny/effects.csv) · [Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.html)

## Ovládání

Otevři stažený soubor `Steny.html` v prohlížeči. Vlevo přispívají stěny bloku k výpočtu hustoty, vpravo je jejich příspěvek nulový. V obou případech zůstává blok pevný a neprostupný.

- **R** přepne odstup středu částic od bloku, **↑** a **↓** zvolí příjezd shora či zdola.
- **P** změní odpuzování dvojic v obou kopiích. **G** změní gravitaci vody pro celý srovnávaný krok.
- **0** zobrazí kontakt před první korekcí, **1 až 4** jeho vývoj během čtyř iterací. **Mezerník** je přehraje. Výpočet trvá jediný krok 1/480 s. Pruhy vlevo dole ukazují vždy výsledek celého kroku.
- Přejeď myší přes mapu pro srovnání políčka v obou kopiích. Po opuštění mapy se pod ní opět zobrazí rozklad změny na přímý vliv stěn a změnu kontaktu. Mapy lze procházet i pomocí klávesy Tab a šipek.

## Zopakování

V kořeni repozitáře s Pythonem 3.10+ ověříš uložená měření bez sestavování. Ve Windows můžeš použít `py -3` místo `python3`.

```sh
python3 Lab/Wall/series.py --audit
```

Pro nový výpočet potřebuješ CMake 3.20+, překladač C++17 a [Steny-data.zip](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny-data.zip). Ulož ZIP do kořene repozitáře nebo uveď vlastní cestu. Archiv se načte přímo.

```sh
python3 Lab/Wall/series.py --states Steny-data.zip
```

Můžeš předat i archiv z v46 nebo v47, případně složku se čtyřmi stavy `*.csv.state`. Bez parametru se použije `build/gravity/series`. Přípravu od naplnění popisuje [v46](../Gravity/README.md). Parametr `--probe` přijímá cestu k sestavenému programu GravityProbe z v48. Výsledky se zapisují do `build/wall/series`.

## Co program mění

`GravityProbe STAV VÝSTUP no-wall-density` nejprve ověří původní kontrolní krok. Pak při měření vrací pro blok z metody `Recorder::SupportAt` nulovou hustotu i nulový vektor gradientu. Metoda `Project` dál opravuje všechny průniky částic do bloku. Výpočet zachovává vzájemný vliv částic na hustotu i zrcadlení u stěn nádrže. Volitelný přepínač `no-pairs` vyřadí navíc korekci rozestupů dvojic částic bližších než 9 mm.

- `FluidJenda.Wall.Fresh` vytvoří dva krátké stavy. Ověří, že kontakt zůstává aktivní, při novém přehrání se vrátí původní výsledek a chybné přepínače program odmítne.
- `FluidJenda.Wall.Archive` přepočítá tabulky z uložených dat. Při novém výpočtu navíc kontrolujeme shodu všech původních impulsů i políček map s [v46](../Gravity/README.md) a [v47](../Pairing/README.md).

## Formát dat

- `pairs/` a `no-pairs/` obsahují `impulses.csv` a `contacts.csv` ve formátu v46 v N·s. Jde o nové kopie bez příspěvku stěn bloku při zapnutém a vypnutém odpuzování. Referenční měření jsou v `docs/protokoly/gravitace` a `docs/protokoly/dvojice`.
- `forces.csv` uvádí průměrné síly vody za celý krok v N. Sloupce `gravity`, `pairs` a `wall_density` mají hodnoty 1 pro zapnuto, 0 pro vypnuto. `below_minus_above_N` je rozdíl zdola minus shora a `spread_N` jeho velikost.
- `effects.csv` uvádí průběžné součty v mN·s. `on` a `off` označují příspěvek stěn, `down` příjezd shora, `up` zdola. `change_mNs` je vypnuto minus zapnuto. Rovná se změně kontaktu `contact_change_mNs` minus původní reakce stěn `density_on_mNs`. Kladné znaménko označuje směr vzhůru.

## Přehrávač a video

```sh
python3 Lab/Wall/web.py
python3 Lab/Wall/check_web.py
python3 Lab/Wall/movie.py
```

Přehrávač se sestaví z verzovaných CSV. Kontrola a video potřebují Playwright pro Python a Chromium, video navíc FFmpeg. Výstupy najdeš v `build/wall`.
