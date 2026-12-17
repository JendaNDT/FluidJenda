# E05 · Návrat do stejné hloubky

[Protokol v43](../../docs/protokoly/Navrat-v43.md) · [Přehled](../../docs/protokoly/navrat/overview.csv) · [Časové intervaly](../../docs/protokoly/navrat/windows.csv) · [Impulsy](../../docs/protokoly/navrat/steps.csv)

## Na PC s Windows

Stáhni [Navrat.html](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač má všechna měření a řezy uvnitř souboru. Funguje offline bez Pythonu a Unreal Enginu. Pro samostatné přehrání je k dispozici [video 1920 × 1080](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.mp4).

Přepni na **Volný pohyb**, klikni do grafu a táhni myší. Stiskem **R** přepneš mezi původními hodnotami a rozdílem proti kontrole. V přehledu dole otevře stejný pohled na konci pokusu tlačítko **Porovnat s kontrolou po uvolnění**. Další zkratky jsou pod grafem. Když je vybraný posuvník pro jednotlivé kroky, šipkami měníš pouze krok.

## Princip

Porovnáváme tři dráhy neutrálního bloku o hmotnosti 2,025 kg v nádrži se 13 122 ml vody. Všechny dráhy pro daný kontaktní odstup vycházejí ze stejného stavu kapaliny, včetně času, poloh a rychlostí všech částic. Používáme příjezd shora z [v42](../Mass/README.md) až po snímek 453 včetně. Při něm už byl blok pět sekund držen 47,5 mm nade dnem. Volba příjezdu shora je součástí tohoto pokusu. Pro druhý odstup počítáme celou přípravu znovu.

Nejdřív z kopie stavu zopakujeme první volný snímek v42. Potom z původního stavu vytvoříme tři samostatné simulace. Kontrolní přehrání nijak nezmění jejich start.

| Kód | Prvních 0,15 s | Dalších 0,15 s | Pak |
|---|---|---|---|
| `still` | Zůstane na místě | Zůstane na místě | Držení 5 s a volný pohyb 10 s |
| `rise` | Nahoru o 2,5 mm | Dolů do výchozí polohy | Stejně jako kontrola |
| `dip` | Dolů o 2,5 mm | Nahoru do výchozí polohy | Stejně jako kontrola |

Směr v názvu označuje první pohyb. Počáteční a koncová rychlost každé poloviny jsou nulové. [Předepsaná dráha](Excursion.h) používá kubickou funkci 3u² − 2u³ pro čas u od 0 do 1. Nejvyšší absolutní rychlost je 25 mm/s. Po návratu voda proudí dál, žádné rychlosti částic nenulujeme. Blok se po uvolnění může pohybovat pouze svisle.

## Časová osa

| Okamžik | Snímek od naplnění | Snímek přehrávače | Čas vůči uvolnění |
|---|---:|---:|---:|
| Společný začátek | 453 | 0 | −5,30 s |
| Krajní poloha | 462 | 9 | −5,15 s |
| Návrat | 471 | 18 | −5,00 s |
| Poslední okamžik držení | 771 | 318 | 0 s |
| První volný snímek | 772 | 319 | 1/60 s |
| Konec | 1 371 | 918 | 10 s |

Simulace má krok 1/480 s. Snímek zachycuje polohu a rychlost v posledním okamžiku a průměrnou sílu za osm předchozích kroků. Při pohybu po předepsané dráze je rychlost derivací této dráhy. Ve volném pohybu vychází z impulsů vody a tíhy. Síla vody po odečtení tíhy během držení nezahrnuje sílu vnějšího uchycení.

## Ověření archivu

Z kořene repozitáře s Pythonem 3.10+ a zapnutými příkazy `assert` spusť

```sh
python3 Lab/Return/series.py --audit
python3 Lab/Return/test_return.py
python3 Tools/verify.py
```

Ve Windows můžeš v PowerShellu místo `python3` použít `py -3`. Například kontrolu dat z úplného repozitáře spustíš příkazem `py -3 Lab/Return/series.py --audit`. ZIP s měřeními obsahuje jen vybraná data a dokumentaci. V Excelu zvol při importu CSV oddělovač čárku a desetinnou tečku.

První dva příkazy vystačí s Pythonem. Kontrolují archiv, symetrii předepsaných drah a přechody mezi fázemi. Poslední příkaz potřebuje CMake 3.20+ a překladač C++17. Testy `FluidJenda.Return.Path`, `FluidJenda.Return.Fresh` a `FluidJenda.Return.Archive` zahrnují i nové krátké výpočty v C++ pro obě nastavení a všechny tři dráhy.

Rychlá zkouška `lattice` vychází z počáteční mřížky v mezeře 50 mm. Má dvě dvousnímkové poloviny pohybu, jeden snímek držení a jeden volný snímek. Slouží jen ke kontrole programu. Výsledky krátké zkoušky nejsou součástí protokolu.

## Opakování celého pokusu

```sh
python3 Lab/Return/series.py
python3 Lab/Return/series.py --check
python3 Lab/Return/web.py
python3 Lab/Return/check_web.py
python3 Lab/Return/movie.py
```

První příkaz sestaví `GapProbe` a spustí dva souběžné výpočty. Výstupy ukládá do `build/return/series`. Příkaz s přepínačem `--check` znovu vyhodnotí místní data. Pro samostatný výpočet jedné trojice po sestavení lze použít `build/core/GapProbe pokus 48 down return 30`. První argument je základ názvu souborů, druhý je odstup od bloku v desetinách mm (48 nebo 38). Další argumenty vyberou společný příjezd shora, zkoušku návratu a snížení dna o 30 mm.

Přehrávač potřebuje místní záznamy včetně binárních řezů a shodu s archivem. Pro kontrolu HTML a tvorbu videa je potřeba Python Playwright a Chromium. Pro video také FFmpeg. Soubory `Navrat.html`, `Navrat.jpg` a `Navrat.mp4` vzniknou v `build/return`. Po vytvoření lze HTML otevřít offline. Každý řez ukazuje výřez široký 70 mm ze středu nádrže ve vrstvě silné 10 mm. Souřadnice částic jsou uloženy po 0,1 mm. Drobný pohyb bloku je lépe patrný v grafu.

## Jak číst data

- V souborech jako `48-rise.csv` je 918 snímků od 454 do 1 371. Společný snímek 453 načteme z [v41](../../docs/protokoly/klesani) stejně jako ve v42. Původní číslo fáze `stage` zůstává 4 podle společného příjezdu. Význam sloupců sil, průtoku částic a rozestupů popisuje [v41](../Sinking/README.md).
- `steps.csv` obsahuje pro každý odstup osm kroků z kontrolního přehrání první volné fáze v42 (`check`) a osm kroků prvního volného snímku každé nové dráhy. Ve všech případech nezávisle integrujeme výšku a rychlost z impulsů. Hodnoty `_Ns` jsou v N·s. Přehrávač je přepočítá na mN·s.
- `overview.csv` shrnuje šest běhů. Hodnoty `held_*` průměrují posledních 0,2 s držení. `held_net_N` odečítá od síly vody tíhu a `held_minus_still_N` odečítá sílu vody na kontrolní blok při stejném odstupu. `first_*` patří prvnímu kroku a `frame1_velocity_mm_s` konci prvního volného snímku. Sloupce `shift_*` měří posun od uvolnění, `minus_still_*` rozdíl poloh proti kontrole ve stejném čase. `travel_mm` sčítá absolutní změny při 60 Hz ve volném pohybu. Minima překrytí a vzdáleností sledujeme od společného začátku.
- `windows.csv` rozlišuje cestu ven, návrat, jednotlivé sekundy držení, závěrečných 0,2 s držení, první volný snímek, prvních 0,2 s, 2 s a 10 s i každou volnou sekundu zvlášť. Každý interval zahrnuje impulsy po začátku až do konce včetně. Okna se překrývají. `minus_still_N` je rozdíl průměrných sil vůči kontrole. `water_minus_weight_N` ve volném pohybu ověřujeme proti změně hybnosti za stejný interval.
