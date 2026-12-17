# E05 · Vliv počáteční rychlosti vody

[Protokol v45](../../docs/protokoly/Rychlosti-v45.md) · [Přehled](../../docs/protokoly/rychlosti/overview.csv) · [Výchozí stav](../../docs/protokoly/rychlosti/initial.csv) · [První impulsy](../../docs/protokoly/rychlosti/steps.csv) · [Časové intervaly](../../docs/protokoly/rychlosti/windows.csv) · [Rozdíl mezi příjezdy](../../docs/protokoly/rychlosti/history.csv)

## Přehrávač pro PC

Stáhni [Rychlosti.html](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač obsahuje všech osm průběhů a funguje offline. K přehrání stačí prohlížeč. Můžeš také použít [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.mp4) nebo [souhrnný obrázek](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.jpg).

Vlevo je původní voda, vpravo kopie s jednorázově vynulovanými rychlostmi. V obou řezech vidíš středních 70 mm pod blokem ve vrstvě silné 10 mm. Souřadnice částic jsou uloženy po 0,1 mm. Malé rozdíly poloh bloku jsou lépe patrné v grafu. Přerušovaná vodorovná čára v řezu označuje výšku spodní stěny bloku při uvolnění.

- **R** přepne graf na rozdíl mezi oběma průběhy. Oranžová čára ukazuje hodnotu po vynulování minus původní hodnotu. Zelená čára označuje nulu. U posunu přechází graf z milimetrů na mikrometry. Tabulky i řezy zůstávají v původních jednotkách.
- **1 až 4** vybírají celý záznam, první sekundu, první dvě sekundy a závěrečné dvě sekundy. První sekunda se přehrává desetkrát pomaleji.
- **Mezerník** spustí nebo pozastaví přehrávání. **U** vrátí čas k uvolnění. Šipky posunou záznam o snímek, se Shiftem o sekundu. Čas můžeš vybírat i kliknutím do grafu.
- V části **Prvních 16,67 ms** lze nezávisle projít osm kroků prvního snímku. Vybraný krok zůstane při změně odstupu nebo směru příjezdu stejný.

## Jediný zásah při uvolnění

Používáme plně ponořený blok o hmotnosti 2,025 kg, který vytlačí 2,025 l vody. Ve všech případech má před uvolněním nulovou rychlost a mezeru 47,5 mm nade dnem. V nádrži je 13 122 částic po 1 ml. Kontaktní odstup středu částic od bloku činí 4,8 nebo 3,8 mm, u dna vždy 4,8 mm.

| Směr posledního příjezdu | Kód | Dokončení příjezdu | Uvolnění | První volný snímek | Konec |
|---|---|---:|---:|---:|---:|
| Shora z 50 mm | `down` | 153 | 771 | 772 | 1 371 |
| Zdola ze 45 mm | `up` | 369 | 987 | 988 | 1 587 |

Po příjezdu blok držíme 5 s, dalších 0,30 s ho necháme na místě a pak ho držíme dalších 5 s. Tím zopakujeme kontrolní pokusy bez vychýlení z [v43](../Return/README.md) a [v44](../Arrival/README.md). Jejich rozdílné předchozí dráhy a časy zůstávají zachovány. Pokusy zarovnáváme podle uvolnění.

1. Pro každý směr a odstup spočítáme přípravu až k uvolnění a zkopírujeme celý stav kapaliny. V kopii zavoláme `ParticleLiquid::ZeroVelocities()`. Metoda přepíše všechny tři složky rychlosti každé částice. Neposune čas. Všechny dřívější impulsy zůstávají záznamem posledního kroku.
2. V C++ kontrolujeme zachování času, objemu, pořadí a každé souřadnice i nulovou rychlost všech částic v kopii. Původní voda se stále pohybuje. Jeden snímek původního běhu zopakujeme a porovnáme všech osm impulsů i stav na konci snímku. Pro dalších 599 snímků původního běhu používáme archiv. Nově počítáme všech 600 snímků každé kopie.
3. Čas 0 s je okamžik po zásahu před prvním volným krokem. Rychlost vody v kopii je nula. Síla v tomto bodě je průměr za poslední snímek držení před zásahem. Od dalšího kroku se opět uplatňuje celý výpočet včetně gravitace a kontaktů. Nulování neopakujeme. Poloha a rychlost jsou okamžité, síly průměrujeme po osmi krocích.
4. Výsledek porovnáváme uvnitř dvojice a také mezi příjezdy. Zásah vodě odebere kinetickou energii a může změnit hybnost. Neslouží jako způsob tlumení v běžné simulaci.

## Archiv a jednotky

- Například `up-38-zero.csv` obsahuje 600 snímků po příjezdu zdola s odstupem 3,8 mm. Původní průběh ve stejném čase pochází ze souboru [38-still.csv](../../docs/protokoly/prijezd/38-still.csv) od snímku 988. Původní data po příjezdu shora obsahuje [archiv v43](../../docs/protokoly/navrat).
- `initial.csv` udává čas, polohu bloku, počet částic, kvadratický průměr rychlostí v celé vodě, nejvyšší rychlost, tři složky celkové hybnosti v N·s a kinetickou energii v joulech těsně před zásahem. `residual_mm_s` je nulová zbytková rychlost ověřená u všech částic. Hmotnost jedné částice je 0,001 kg.
- `steps.csv` obsahuje osm kroků každé větve. `keep` je přehrání původního prvního snímku a `zero` je větev po zásahu. Impulsy jsou v N·s. Výsledný impuls získáme odečtením impulsu tíhy od impulsu vody. Kladné hodnoty míří vzhůru.
- `overview.csv` porovnává původní hodnotu, hodnotu po vynulování a změnu. `first_*` označuje první krok o délce 1/480 s, `frame1_*` konec prvního snímku v čase 1/60 s. Číslo v `shift_frame_*` je snímek od uvolnění. `peak_difference_frame_*` je první pozorovaný největší absolutní rozdíl poloh na síti 60 Hz. `travel_mm` sčítá absolutní změny polohy.
- `windows.csv` porovnává změnu polohy, síly a rychlosti proudění za první snímek, 0,2 s, 2 s, 10 s a jednotlivé sekundy. Každý interval zahrnuje snímky po svém začátku až do konce včetně. Některé intervaly se překrývají.
- `history.csv` porovnává posun po příjezdu zdola minus posun po příjezdu shora ve všech 601 okamžicích. Sloupec `change_mm` odečítá od tohoto rozdílu po zásahu původní rozdíl. Nenulový výsledek neříká, jak velkou část způsobuje numerická chyba.

## Ověření a opakování

Z kořene úplného repozitáře lze bez překladu C++ ověřit číselný archiv s Pythonem 3.10+ a zapnutými příkazy `assert`. V PowerShellu spusť

```powershell
py -3 Lab/Velocity/series.py --audit
```

Na Linuxu použij místo `py -3` příkaz `python3`. K vlastní simulaci je potřeba CMake 3.20+ a překladač C++17.

```sh
python3 Lab/Velocity/series.py
python3 Lab/Velocity/series.py --check
python3 Tools/verify.py
```

První příkaz sestaví `GapProbe` a spustí oba příjezdy souběžně. Pro jediný stav po příjezdu zdola lze použít `build/core/GapProbe pokus 38 up velocity 30`. Následující příkaz s `--check` ověří místní průběhy v `build/velocity/series` proti přípravám a prvním snímkům původních kontrol. Test `FluidJenda.Particles.ZeroVelocities` ověřuje nezávislost kopií a návrat gravitace. `FluidJenda.Velocity.Fresh` spouští dvě krátké zkoušky na pohybujících se částicích. `FluidJenda.Velocity.Archive` přepočítá tabulky z uložených dat.

Při sestavení nového přehrávače jsou potřeba i místní binární řezy v43 a v44. Pokud chybějí, nejprve spusť `python3 Lab/Return/series.py` a `python3 Lab/Arrival/series.py`. Pro kontrolu přehrávače a video je navíc potřeba Python Playwright a Chromium. Pro video také FFmpeg.

```sh
python3 Lab/Velocity/web.py
python3 Lab/Velocity/check_web.py
python3 Lab/Velocity/movie.py
```

Výstupy najdeš v `build/velocity`. ZIP s měřeními obsahuje vybrané tabulky a dokumentaci. Samostatný přehrávač nic nedočítá ze sítě.
