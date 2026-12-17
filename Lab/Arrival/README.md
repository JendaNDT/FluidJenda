# E05 · Vliv směru příjezdu

[Protokol v44](../../docs/protokoly/Prijezd-v44.md) · [Párová srovnání](../../docs/protokoly/prijezd/paired.csv) · [Přehled](../../docs/protokoly/prijezd/overview.csv) · [Intervaly](../../docs/protokoly/prijezd/windows.csv) · [Impulsy](../../docs/protokoly/prijezd/steps.csv)

## Přehrání ve Windows

Stáhni [Prijezd.html](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač má všech dvanáct záznamů uvnitř souboru. Funguje offline bez Pythonu, Visual Studia a Unreal Enginu. [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.mp4) ukazuje stejná data při dvojnásobné rychlosti volného pohybu.

Po příjezdu shora je řez vlevo a plná zelená křivka v grafu. Po příjezdu zdola je řez vpravo a přerušovaná oranžová křivka. Klikni do grafu a táhni myší nebo přecházej šipkami po snímcích. Mezi vychýleními přepínej nad řezy. Klávesou **R** odečteš od každé křivky vlastní kontrolní pokus. Klávesou **5** zvětšíš první sekundu po uvolnění. Při přehrávání běží desetkrát pomaleji. Polohy v řezech, souhrn po deseti sekundách i osm kroků pod grafem vždy ukazují původní hodnoty. Každý řez zachycuje středních 70 mm pod blokem ve vrstvě silné 10 mm. Souřadnice částic jsou zaokrouhlené na 0,1 mm.

## Dvě různé části přípravy

**Příjezd** znamená dřívější cestu bloku do výšky 47,5 mm nade dnem. V [pokusu v43](../Return/README.md) přijíždí shora z 50 mm (`down`, fáze 4). V novém pokusu přijíždí zdola ze 45 mm (`up`, fáze 10). Dříve přitom klesl až na 40 mm. Po příjezdu ho pět sekund držíme. Všechny pokusy používají stejnou geometrii, vodu o objemu 13 122 ml, plně ponořený blok o hmotnosti 2,025 kg a kontaktní odstup středu částic od bloku 4,8 nebo 3,8 mm.

**Vychýlení** probíhá až po této první výdrži. Pro každý směr a odstup vycházíme ze tří kopií téhož stavu kapaliny. Blok zůstane na místě (`still`), půjde nahoru a zpět (`rise`) nebo dolů a zpět (`dip`). Každá polovina pohybu měří 2,5 mm a trvá 0,15 s. Kontrola čeká stejných 0,30 s. Poté všechny bloky držíme dalších pět sekund a uvolníme je z klidu. Blok se může pohybovat jen svisle.

| Událost | Snímek v43 | Snímek v44 | Přehrávač | Čas vůči uvolnění |
|---|---:|---:|---:|---:|
| Dokončení příjezdu | 153 | 369 | – | −10,30 s |
| Rozdělení do tří pokusů | 453 | 669 | 0 | −5,30 s |
| Krajní poloha | 462 | 678 | 9 | −5,15 s |
| Návrat | 471 | 687 | 18 | −5,00 s |
| Konec držení | 771 | 987 | 318 | 0 s |
| První volný snímek | 772 | 988 | 319 | 1/60 s |
| Konec záznamu | 1 371 | 1 587 | 918 | 10 s |

## Význam dat

V [novém archivu](../../docs/protokoly/prijezd) je šest souborů po 918 snímcích. Například `38-dip.csv` začíná snímkem 670. Snímek 669 je již v [záznamu v41](../../docs/protokoly/klesani/up-38.csv). Jednotky a sloupce sil, posunů a impulsů odpovídají [v43](../Return/README.md). V souboru `steps.csv` patří řádky `check` kontrolnímu přehrání prvního volného snímku neutrálního bloku z v42. Kontrolní přehrání používá samostatnou kopii vody.

Soubor `paired.csv` obsahuje pro každý odstup a vychýlení 19 měření. Označení `held_*` je průměr za posledních 0,2 s držení. `held_net_N` je síla vody po odečtení tíhy, bez vnější síly uchycení. `first_net_mNs` je výsledný impuls prvního kroku v mN·s. `first_velocity_mm_s` je rychlost po tomto kroku. `shift_*` je posun od místa uvolnění po čtvrtsekundě a po jednotlivých sekundách. Hodnoty se odečítají před zaokrouhlením.

| Sloupec | Význam |
|---|---|
| `from_above`, `from_below` | Hodnoty po příjezdu shora a zdola |
| `below_minus_above` | Hodnota zdola minus hodnota shora |
| `above_vs_still`, `below_vs_still` | Každá hodnota po odečtení vlastní kontroly při stejném odstupu |
| `difference_vs_still` | Změna proti kontrole zdola minus změna proti kontrole shora |

U samotné kontroly jsou poslední tři sloupce nulové z definice. Dva příjezdy mají rozdílnou délku i předchozí dráhu. Ani po odečtení kontrol nelze určit, jak velkou část výsledku způsobila numerická chyba.

## Ověření a opakování

Z kořene úplného repozitáře lze bez překladu C++ zkontrolovat archiv a výpočet rozdílů s Pythonem 3.10+ a zapnutými příkazy `assert`. V PowerShellu spusť

```powershell
py -3 Lab/Arrival/series.py --audit
py -3 Lab/Arrival/test_arrival.py
```

Na Linuxu použij místo `py -3` příkaz `python3`. Pro spuštění výpočtů je navíc potřeba CMake 3.20+ a překladač C++17. Prohlížečové testy a video vyžadují Playwright a Chromium. Pro video také FFmpeg.

```sh
python3 Lab/Arrival/series.py
python3 Lab/Arrival/series.py --check
python3 Lab/Return/series.py
python3 Lab/Arrival/web.py
python3 Lab/Arrival/check_web.py
python3 Lab/Arrival/movie.py
python3 Tools/verify.py
```

První příkaz sestaví `GapProbe` a spustí oba odstupy souběžně. Pro jeden odstup odpovídá volání `build/core/GapProbe pokus 38 up return 30`. Druhý příkaz ověří místní průběhy a znovu vytvoří souhrny v `build/arrival/series`. Příkaz pro v43 dodá řezy shora a lze ho vynechat, pokud už v `build/return/series` existují místní záznamy včetně souborů `.bin`. Porovnání číselných dat v44 vystačí s archivem v43. Přehrávač vyžaduje shodu obou místních výpočtů s archivy. Výstupy najdeš v `build/arrival`.

Test `FluidJenda.Arrival.Alignment` zkouší znaménko rozdílu, odečtení dvou samostatných kontrol, chybnou polohu a posun časové osy o jediný snímek. `FluidJenda.Arrival.Archive` přepočítá všechny výsledky z průběhů a porovná je s uloženými tabulkami. Testy `FluidJenda.Return` dál kontrolují společný pohyb a krátké zkoušky v C++.
