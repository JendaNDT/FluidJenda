# E05 · Síly na ponořený blok

[Protokol v46](../../docs/protokoly/Gravitace-v46.md) · [Impulsy](../../docs/protokoly/gravitace/impulses.csv) · [Rozdíly](../../docs/protokoly/gravitace/difference.csv) · [Mapy kontaktů](../../docs/protokoly/gravitace/contacts.csv) · [Střed a okraj](../../docs/protokoly/gravitace/regions.csv)

## Prohlížení na PC

Stáhni [Gravitace.html](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.html) a otevři ho v prohlížeči. Všechny výsledky jsou uvnitř souboru. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.mp4) a [porovnání impulsů v obrázku](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.jpg).

- **D** přepne na rozdíl mezi příjezdy. Od hodnoty po příjezdu zdola odečítáme hodnotu po příjezdu shora. **↑** vybere příjezd shora, **↓** zdola. **R** přepne odstup částic.
- **0** ukáže první kontakt při předpovědi polohy částic. **1 až 4** vybírají postupné korekce. **Mezerník** je přehraje. Šipky **← →** mění fázi. Jde o postup výpočtu v jednom kroku dlouhém 1/480 s.
- Mapy mají shodnou orientaci při pohledu shora, osa X míří doprava, Y nahoru. Myší nebo pomocí **Tab** a šipek porovnej stejné políčko vlevo i vpravo. Políčka v přehrávači číslujeme od jedné, v CSV od nuly.
- **Síla** vydělí impuls dobou celého kroku. Po poslední korekci zobrazí průměrnou sílu vody na blok za tento krok. Kromě přímého kontaktu tabulka započítává i reakci stěny na korekci hustoty.

## Zopakování z uložených stavů

Pro výpočet v místní kopii repozitáře potřebuješ Python 3, CMake a překladač C++ podle [návodu k sestavení](../../START.md). Stažený [archiv dat](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace-data.zip) rozbal do složky `build/gravity/input`. Z kořene repozitáře spusť

```sh
python3 Lab/Gravity/series.py --states build/gravity/input/states
```

Ve Windows lze příkazy začít také pomocí `py -3`. Režim `--states` přeskočí několik tisíc kroků přípravy. Kontroluje shodu počátečních rychlostí pomocí jejich kvadratického průměru, maxima a celkové hybnosti. Před měřením přehraje krok s původními rychlostmi a porovná čtyři impulsy s uloženou kontrolou. Při nulových rychlostech s gravitací navíc porovná oba povrchy a celkový impuls s [prvním krokem v45](../../docs/protokoly/rychlosti/steps.csv).

Každý textový soubor `*.csv.state` obsahuje na prvním řádku odstup v desetinách milimetru, fázi dráhy (4 shora, 10 zdola), mezeru nad dnem v metrech a čas v sekundách. Následuje 13 122 řádků s polohou v metrech a rychlostí v m/s, obojí v pořadí X, Y, Z. Poslední řádek obsahuje čtyři kontrolní impulsy v N·s v pořadí celkový svislý, svislý od hustoty, vzhůru a vzhůru od hustoty. Uložený čas identifikuje stav. Nový výpočet měří místní čas od nuly.

## Celá příprava a kontrola archivu

```sh
python3 Lab/Gravity/series.py
python3 Lab/Gravity/series.py --check
python3 Lab/Gravity/series.py --audit
```

První příkaz vytvoří všechny čtyři stavy od naplnění nádrže. Druhý zopakuje měření s již připravenými místními stavy a ověří průběh přípravy. Výpočty ukládají do `build/gravity/series`. Třetí příkaz kontroluje pouze verzovaná data v `docs/protokoly/gravitace`. Test `FluidJenda.Gravity.Fresh` vytvoří dvě krátké zkoušky od nuly včetně ověření odmítnutí poškozených vstupů. Test `FluidJenda.Gravity.Archive` ověří uložená měření.

## Jak měření vzniká

`GapProbe BASE 48 down gravity 30` zapíše přesné souřadnice a rychlosti ve stejném okamžiku jako ve v45. Varianty jsou `38` a `48`, `down` a `up`. Hodnota `30` přidává 30 mm vody pod blok. Pak `GravityProbe BASE.csv.state OUT` změří obě větve. Při každém měření po kontrole vynuluje rychlosti, ponechá blok pevný a provede jeden krok. Mění pouze gravitaci kapaliny a počet dokončených iterací. Zkrácená přehrání s jednou až třemi iteracemi slouží k odečtu průběžných součtů. Výsledek se čtyřmi iteracemi odpovídá běžnému nastavení jádra.

`Recorder` zaznamenává svislou změnu při projekci středu částice mimo blok. Vynásobí ji hmotností částice 0,001 kg a vydělí dobou kroku. Znaménko odpovídá reakci na blok. Polohu před projekcí přiřadí políčku 10 × 10 mm. Kontakty na zaoblených hranách přiřadí nejbližšímu krajnímu políčku. Impuls přímého kontaktu na každé stěně ověří ještě nezávisle z celkového impulsu jádra po odečtení reakce na korekci hustoty.

- `impulses.csv` uvádí průběžné součty v N·s. Sloupec `gravity` má hodnotu 1 pro běžnou tíži kapaliny a 0 pro vypnutí na poslední krok. Sloupec `pass` má hodnoty 0 až 4. Velikosti na obou stěnách jsou kladné. `water_Ns` je spodní minus horní.
- `contacts.csv` ukládá jen přímý kontakt v N·s v mřížce 15 × 15 pro obě stěny. `regions.csv` shrnuje poslední fázi v mN·s. Hodnota `edge=1` označuje krajních 56 políček, `edge=0` vnitřních 169.
- `difference.csv` obsahuje rozdíly zdola minus shora v mN·s po čtvrté korekci. Záporný rozdíl na spodní stěně znamená slabší působení směrem vzhůru po příjezdu zdola.

## Vytvoření přehrávače a videa

```sh
python3 Lab/Gravity/web.py
python3 Lab/Gravity/check_web.py
python3 Lab/Gravity/movie.py
```

Přehrávač se sestaví z verzovaných CSV. Kontrola vzhledu a video vyžadují Playwright pro Python a Chromium, video také FFmpeg. Výstupy najdeš v `build/gravity`.
