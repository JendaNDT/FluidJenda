# E05 · Jednorázové zastavení vody

[Výsledky a omezení](../../docs/protokoly/Restart-v37.md) · [Souhrn měření](../../docs/protokoly/restart/summary.csv) · [Příprava stavů ve v36](../Hold/README.md)

## Kontrola archivu

V kořeni repozitáře s Pythonem 3.10+, CMake 3.20+ a překladačem C++17 spusť

```sh
python3 Lab/Restart/series.py --audit
python3 Tools/verify.py
```

První příkaz potřebuje pouze Python. Ze čtyř uložených stavů nezávisle přepočítá počty částic v mezeře a jejich rychlosti, porovná je s koncem držení ve v36 a ověří všech 3 840 nových kroků i souhrnnou tabulku. Test `Restart.Fresh` navíc spustí z každého stavu oba výpočty na čtyři kroky a porovná hodnoty s archivem. Zkouší i odmítnutí neúplného souboru a chybného referenčního impulsu. `Restart.Archive` kontroluje celý uložený záznam.

## Opakování pokusu

```sh
python3 Lab/Restart/series.py --replay
python3 Lab/Restart/web.py
python3 Lab/Restart/check_web.py
python3 Lab/Restart/movie.py
```

Přepínač `--replay` načte uložené polohy a rychlosti, takže nemusíš znovu simulovat příjezd ani pět sekund držení. Bez přepínače se zopakují i všechny čtyři příjezdy. V tomto režimu se každý původní sloupec po celou dobu příjezdu a držení porovná s v36 v toleranci 0,000001 v jednotkách daného sloupce. Přepínač `--check` jen zkontroluje lokální stavy a párová měření v `build/restart/series`.

Pro přehrávač potřebuješ i binární záznamy poloh vytvořené v prvním kroku. Kontrola přehrávače vyžaduje Playwright pro Python a Chromium jako `chromium`. Výroba videa navíc vyžaduje FFmpeg s libx264. Výstupy jsou v `build/restart`.

Příklad jednotlivého běhu po sestavení, z kořene repozitáře

```sh
build/core/GapProbe build/restart/path.csv 48 down snapshot
build/core/RestartProbe build/restart/path.csv.state build/restart/pair.csv
```

Na Windows mohou být programy v podadresáři Release s příponou .exe. Hodnoty 48 a 38 určují odstup středů od bloku ve setinách rozteče 10 mm. Příjezd shora je `down`, zdola `up`. Volitelný poslední parametr RestartProbe je počet kroků od 1 do 480.

## Obnovení stavu

Soubor `.state.gz` je komprimovaný text. První řádek obsahuje poloměr ve setinách rozteče, číslo úseku v35 (4 nebo 10), mezeru v metrech a čas původního běhu v sekundách. Následuje 10 449 řádků s polohou x, y, z v metrech a rychlostí ve stejném pořadí v m/s. Zápis používá dost desetinných míst pro přesné načtení hodnot double. Poslední řádek obsahuje čtyři svislé impulsy z prvního nepřerušeného kroku při stále pevném bloku. Jsou to celkový impuls, příspěvek hustoty, impuls zdola a jeho příspěvek hustoty, v N·s.

V obou kopiích se čas měření nastaví na nulu. Fyzika používá stálou gravitaci, stejné nastavení nádrže a pevný krok 1/480 s. Kontrolní větev musí v prvním kroku zopakovat všechny čtyři referenční impulsy v toleranci odpovídající 0,0000001 N. U druhé kopie se nulují všechny tři složky rychlosti každé částice pouze jednou před prvním krokem. Jde o zásah do hybnosti a energie pro účely diagnostiky.

## Formát měření

- V CSV se střídají řádky `keep` pro zachované rychlosti a `zero` pro jednorázové vynulování. Snímek 0 popisuje stav po zásahu před prvním krokem. Sloupce sil jsou v něm vyplněny nulami a do průměrů nevstupují.
- `water_N` je svislá síla vody na celý blok, kladně vzhůru. `density_N` je příspěvek korekcí hustoty. Rozdíl je příspěvek kontaktu. `bottom_N` a `bottom_density_N` sledují příspěvky zdola. `top_N` v souhrnu je velikost síly shora. Všechny síly jsou odvozené z impulsu za jeden krok.
- `layer_mm_s` měří kvadratický průměr rychlosti vody pod blokem. `rms_mm_s` zahrnuje celou nádrž. Ostatní sloupce popisuje [v36](../Hold/README.md).
- V `summary.csv` označují `first_tick` a `last_tick` uzavřený interval pro výpočet průměru. `effect_N` měří změnu síly proti větvi keep stejného směru a odstupu.
- Přehrávač má k dispozici všech 480 hodnot grafu. Pohledy shora jsou uloženy pro kroky 0 až 8 a pak každý čtvrtý krok. Binární data mají na částici sedm bajtů. Souřadnice x a y v desetinách mm od rohu bloku jsou dvě 16bitová čísla, z v desetinách mm od podlahy je jeden bajt a velikost rychlosti v setinách mm/s je 16bitové číslo s horní mezí 65535. Nejnižší bajt je první. Grafy a číselné tabulky vycházejí z CSV v plné zaznamenané přesnosti.
