# Nádrž po v69 · Zpomalení filmu a výška vlny

[Interaktivní graf](Vlna-nadrze.html) · [Pokusy o posun filmu](Nadrz-kapacita.csv) · [Odečty hladin](Nadrz-vlna.csv) · [Původní porovnání](Film-nadrze.md)

**Většinu práce navíc vyvolal limit 80 průchodů při přenosu vody.** Po jeho vyčerpání řešič zahodil i úspěšné podkroky rozpracovaného intervalu. K dalšímu zkrácení kroku vedly vysoké místní rychlosti. V odděleném pokusu se stejnou tolerancí stačilo po 0,80 s celkem 314 přijatých podkroků místo 887. Nastavení hry, filmu i jádra zůstalo beze změny.

## Kde se ztrácí čas

V [původním samostatném běhu](Nadrz-srovnani.csv) trvalo prvních 0,80 s filmu 18,15 s výpočtu. Posledních 0,20 s zabralo dalších 43,83 s, tedy 70,7 % celkového času. Dva stejně dlouhé úseky se liší 6,68krát. Časy zahrnují posun fyziky bez vykreslování a zápisu filmu.

| Veličina za 20 intervalů po 10 ms | Film 0,60–0,80 s | Film 0,80–1,00 s | Pokus s limitem 320 po 0,80 s |
|---|---:|---:|---:|
| Přijaté podkroky | 143 | 887 | 314 |
| Pokusy odmítnuté kvůli kapacitě buněk | 1 | 20 | 0 |
| Pokusy odmítnuté kvůli rychlosti | 4 | 15 | 23 |
| Spuštěné tlakové projekce včetně zahozených | 156 | 1 124 | 392 |
| Iterace tlakového řešiče ve všech pokusech | 21 272 | 149 794 | 57 615 |
| Průchody vyrovnání přítoků ve všech pokusech | 8 616 | 53 228 | 25 767 |

Tlaková projekce upravuje rychlosti podle tlaku, aby se v buňkách vyrovnal tok. Na jeden přijatý podkrok připadlo v úspěšných pokusech průměrně 135,5 iterace tlakového řešiče před 0,80 s a 131,2 po něm. Žádný pokus neselhal na konvergenci tlaku. Po 0,80 s řešič zahodil práci na 237 projekcích, z toho 197 kvůli přenosu a 40 kvůli rychlosti.

### Proč se interval opakuje

1. [Přenos vody](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Advection.cpp) omezuje přítok do buňky na její volné místo plus odtok. Zmenšením přítoku zároveň zmenší odtok souseda. U řetězce plných buněk se oprava šíří proti proudu během dalších průchodů sítí.
2. Film povoluje 80 průchodů podle nejdelšího rozměru sítě. První vyčerpání limitu nastalo v intervalu končícím v 0,79 s. Po 0,80 s se opakovalo ve 13 z 20 intervalů. Při posledním průchodu byla buňka s největším přebytkem vždy plná. Přebytek přítoku činil (2,24 až 6,16) × 10⁻¹⁴ objemu buňky při toleranci 2 × 10⁻¹⁴. Jde o mezivýsledek před opravou, nikoli o uniklý objem vody.
3. Po vyčerpání limitu přenos doporučí polovinu délky podkroku. [Nádrž](../../Source/FluidJendaLab/Public/TankRun.h) použije ještě součinitel 0,85. [Plánovač](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/VolumeStep.cpp) rozdělí znovu celých 10 ms s mezí 42,5 % minulé délky podkroku.
4. Nezávisle na tom [tlaková projekce](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) kontroluje po opravě rychlostí podmínku CFL, která omezuje cestu vody za krok vzhledem k velikosti buňky. [Mez kroku](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/MacGrid.cpp) klesá s rostoucím součtem maxim rychlostí v jednotlivých osách. Například v čase 0,87136 s vzrostla u pravé stěny svislá složka rychlosti po tlakové opravě z 2,98 na 27,51 m/s. Místo leželo mezi buňkou s 10,3 % vody a vzduchem ve výšce 337,5 mm. Je to lokální výsledek simulace. Fyzikální správnost této špičky zůstává neověřená.

**Interval 0,81–0,82 s** trval v původním filmu 6,06 s. První plán s osmi podkroky odmítla kontrola rychlosti. Plány s 10, 24 a 57 podkroky narazily na kapacitu po 1, 12 a 34 dokončených projekcích. Teprve plán se 135 podkroky po 0,074 ms prošel. V pokusu se zvýšeným limitem stačilo devět podkroků.

### Ověření příčiny

V první zkoušce jsme po vyčerpání limitu nechali vyrovnání přítoků doběhnout jen pro měření. Původní odmítnutí jsme zachovali. Ve všech 21 případech za celou sekundu stačilo 81 až 97 průchodů. Všech 101 odečtů původního filmu se kromě času výpočtu shodovalo s během bez diagnostiky.

Ve druhé zkoušce jsme v dočasné kopii povolili až 320 průchodů a při splnění stejné tolerance přenos přijali. Nejvíce bylo potřeba 94 průchodů. Od prvního odlišného rozhodnutí v 0,79 s se již obě posloupnosti podkroků liší. Přes celou sekundu klesl počet přijatých podkroků z 1 319 na 736. Největší rozdíl dolní hladiny byl 0,209 mm v 0,89 s. Stavidlem za sekundu proteklo o 0,021 l méně.

### Čas bez diagnostických výpisů

Dvojici jsme změřili dvakrát v opačném pořadí na stejném počítači, Windows, sestavení Release, procesor AMD Ryzen 9 9950X3D. V obou variantách byly vypnuté výpisy pokusů i dodatečné průchody po odmítnutí. Časy jsou součty dob volání `Step`, tedy posunu fyziky. Každá varianta se ve všech fyzikálních údajích shodovala se svým diagnostickým během.

| Pořadí měření | Limit průchodů | Do 0,80 s | Od 0,80 do 1,00 s | Celá sekunda |
|---|---:|---:|---:|---:|
| 1 | 80 | 26,34 s | 64,26 s | 90,60 s |
| 2 | 320 | 27,15 s | 29,99 s | 57,13 s |
| 3 | 320 | 27,50 s | 27,42 s | 54,92 s |
| 4 | 80 | 26,59 s | 67,02 s | 93,61 s |

Po 0,80 s klesl průměrný čas z 65,64 na 28,70 s, tedy o 56 %. Za celou sekundu klesl o 39 %. Souběžně běžel výpočet na síti 25 mm, po část měření i kontrola s kratším krokem. Jde o orientační srovnání v této sérii. Proti původnímu samostatnému běhu se z něj zrychlení odvozovat nedá.

Vyšší mez je diagnostická zkouška. Před změnou jádra má smysl ověřit, zda lze pokračovat jen v buňkách dotčených opravou a zachovat přitom pořadí přenosů, přesnost a omezenou dobu výpočtu. Samostatnou kontrolu si zaslouží špičky rychlostí na rozhraní vody a vzduchu.

## Výška vlny na dolní měrce

[Stejná měrka](../../Lab/Volume3D/TankComparison.cpp) na všech sítích pokrývá pás 2,550–2,700 m od levé stěny přes celou šířku nádrže. Měří průměrnou výšku souvislé vrstvy vody od dna tůně. Nad první buňkou s podílem vody pod 10⁻⁶ už vodu nepřičítá. Stavidlo se otevře o 30 cm v prvním intervalu. Počáteční hladina je 150 mm.

| Běh | Hrana buňky | Mez podkroku | Limit průchodů | Hladina v 0,74 s | Nejvyšší odečet | Vzestup nad 150 mm | Čas vrcholu |
|---|---:|---:|---:|---:|---:|---:|---:|
| Hra | 75 mm | 10 ms | 64 | 247,28 mm | 380,45 mm | 230,45 mm | 0,84 s |
| Film | 37,5 mm | 5 ms | 80 | 358,85 mm | 429,31 mm | 279,31 mm | 0,81 s |
| Kontrola do 1 s | 25 mm | 2,5 ms | 480 | 387,77 mm | 460,05 mm | 310,05 mm | 0,80 s |
| Kontrola s kratším krokem | 25 mm | 1,25 ms | 480 | 388,46 mm | 460,50 mm | 310,50 mm | 0,80 s |
| Kontrola s původním limitem | 25 mm | 2,5 ms | 120 | 387,81 mm | 460,19 mm | 310,19 mm | 0,80 s |

První tři běhy pokrývají první sekundu. Kontrola s kratším krokem končí v 0,85 s. U původního limitu jsme sledovali průchod vlny do 0,81 s, tedy jeden odečet za vrchol. Síť 25 mm má 120 × 36 × 60 buněk. V běhu do 1 s potřebovala nejvýše 181 průchodů. Absolutní odchylka od počátečních 891 l v tomto běhu nepřekročila 3 × 10⁻¹² m³.

**Ve stejném čase a na vrcholu vycházejí různé rozdíly.** V 0,74 s je čelo vlny ve hře ještě nízko. Film a hra se liší o 111,57 mm. Jejich vlastní maxima se liší o 48,86 mm. Vůči síti 25 mm s původním limitem má film vrchol o 30,88 mm nižší a hra o 79,74 mm nižší. Pro srovnání celého průběhu používáme kontrolu s limitem 480. Za 41 společných odečtů od 0,60 do 1,00 s je odmocnina z průměru čtverců rozdílů hladin vůči kontrole 19,49 mm u filmu a 75,48 mm u hry. Časové řady jsme neposouvali.

- **Vliv sítě.** Při stejné mezi 2,5 ms a původních limitech vyšel vrchol na sítích 75, 37,5 a 25 mm postupně 383,11 mm, 429,57 mm a 460,19 mm. Rozdíl posledních dvou vrcholů činí před zaokrouhlením 30,63 mm. Při čtyřnásobku limitů vyšel na dvou jemnějších sítích rozdíl 30,65 mm. Skutečné podkroky se nadále přizpůsobují stabilitě.
- **Vliv délky podkroku.** Na síti 25 mm s limitem 480 snížení časové meze na polovinu změnilo vrchol o 0,46 mm. V obou případech připadl na stejný odečet. Odečty dělí 10 ms a v běhu s mezí 2,5 ms je v 0,79 s hladina jen o 0,12 mm nižší než v 0,80 s. Přesnější čas vrcholu z těchto vzorků neznáme.
- **Vliv limitu průchodů.** Na síti 25 mm s původním limitem 120 jsme pomalý běh ukončili po prvním poklesu. Hladina postupně dosáhla 460,09 mm v 0,79 s, 460,19 mm v 0,80 s a 457,63 mm v 0,81 s. Do té doby se oba běhy s mezí 2,5 ms lišily nejvýše o 0,24 mm. Na samotném vrcholu činil rozdíl 0,14 mm. U původního limitu jsme další vývoj nesledovali.

Filmový průběh je blíž jemnější síti. Rozdíl přibližně 3 cm na vrcholu je stále podstatný. Jde o kontrolu citlivosti výpočtu. Pro určení skutečné výšky vlny chybí nezávislé měření.

## Jak měření zopakovat

V kořeni projektu s Pythonem 3, CMake a překladačem C++17 spusť v PowerShellu [měřicí skript](../../Tests/Reference/TankCapacity.py). Každý příkaz očekává novou výstupní složku. Skript překládá dočasné kopie dvou souborů jádra. Volba `--timing` vypíná diagnostiku a opakuje měření v obráceném pořadí. Volba `--mode extended` povoluje čtyřnásobný limit, `--scale` násobí počet buněk hry v každé ose, `--step-ms` nastavuje mez podkroku v milisekundách a `--frames` počet intervalů po 10 ms.

```powershell
python Tests/Reference/TankCapacity.py build/film-pokusy
python Tests/Reference/TankCapacity.py build/film-casy --timing
python Tests/Reference/TankCapacity.py build/film-25 --mode extended --step-ms 2.5
python Tests/Reference/TankCapacity.py build/vlna-25 --scale 3 --mode extended
python Tests/Reference/TankCapacity.py build/vlna-kratky --scale 3 --mode extended --step-ms 1.25 --frames 85
```

Běh s původním limitem na síti 25 mm používá [běžné sestavení laboratoře](Film-nadrze.md#opakování) bez diagnostiky.

```powershell
& ./build/tankfilm/Release/TankComparison.exe 3 2.5 81
```

- [Nadrz-vlna.csv](Nadrz-vlna.csv) obsahuje odečty podle hrany buňky `dx_mm`, meze podkroku `limit_ms` a limitu průchodů `limit_pruchodu`. Sloupec `dolni_mm` udává výšku od dna a `chyba_m3` odchylku objemu od výchozího stavu.
- [Nadrz-kapacita.csv](Nadrz-kapacita.csv) je výstup `pokusy.csv` z prvního příkazu. Každý řádek znamená jeden pokus o dosažení času `cas_s`. Sloupec `plan` udává plánovaný počet podkroků. Při odmítnutí kvůli rychlosti přičti k `dokoncene_projekce` jednu zahájenou projekci. Při odmítnutí kvůli kapacitě je poslední projekce dokončená, selhal až přenos. Sloupec `mez_rychlosti_m_s` shrnuje maxima složek rychlosti z dokončených projekcí. Ta mohou pocházet z různých míst.
- Sloupec `dobeh_do` značí celkový počet průchodů potřebných k dokončení odmítnutého přenosu. Dodatečné průchody se nezapočítávají do `pruchody_celkem`. Sloupce od `zmenene_bunky` popisují poslední povolený průchod. Souřadnice `i,j,k` počítané od nuly označují buňku s největším přebytkem.

V sestavení Release na Windows prošlo 41 přenosných testů objemu, přenosu a tlakové projekce. Tento pokus neposuzuje odezvu editoru, chování delšího filmu ani přejímky D07 a D10.
