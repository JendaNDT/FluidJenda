# Volume3D · prostorová simulace vody

## Pohyblivá hladina v68

### Nízká překážka a přenos svislé hybnosti

[Rozbor a meze](../../docs/protokoly/Koruna-v68.md) · [Průběh P7](../../docs/protokoly/v68-koruna/porovnani.html) · [Tlak P5 až P8](../../docs/protokoly/v68-koruna/porovnani.csv) · [Smáčení](../../docs/protokoly/v68-koruna/smaceni.csv) · [Polohy](../../docs/protokoly/v68-koruna/posun.csv)

Pokusná volba `--rim` vyžaduje `--corners` a `--contact`. U překážky nižší než pět buněk upravuje pohyb vody při obtékání a rozlišuje dva způsoby odvětrání mezery. V zaplavené buňce u horní hrany rozděluje hmotnost mezi horní a dolní otvor podle průchozí části sloupce a objemu vody nad stupněm. Výpis `rim=1` potvrzuje výběr pokusu, `coarse_rim=1` jeho skutečné použití. Rozlišení i odečet tlaku se zachovávají.

Po sestavení spusť v nové pracovní složce pod `build` stejný postup jako níže. Příkazy se zadávají z kořene projektu. Cestu `build/v68/spheric.zip` nahraď skutečnou cestou k archivu měření MARIN (při poslední zkoušce `build/v68/marin/spheric.zip`). Archiv není součástí repozitáře. První skript porovná dvě řady po 28 případech a ověří časování. I při splnění P7 vrátí kód 1, jestliže nevyhoví celý náraz nebo D05. Druhý přidá 18 kontrol polohy. Bez `--exe` se načtou existující výsledky bez přepočtu.

```powershell
ctest --test-dir build/v68 -C Release -R 'Transport\.(Rim|SideFlow)' --output-on-failure
python Tests/Reference/StreamComparison.py build/v68/koruna build/v68/spheric.zip build/v68/koruna-vysledky --rim --exe build/v68/Release/SurfaceLab.exe --jobs 4
python Tests/Reference/SideBalance.py build/v68/koruna/rim build/v68/koruna-vysledky --rim --exe build/v68/Release/SurfaceLab.exe
```

### Tlak a obtékání svislých hran

[Rozbor a omezení](../../docs/protokoly/Rohy-v68.md) · [Průběh P7](../../docs/protokoly/v68-rohy/porovnani.html) · [Přijaté toky](../../docs/protokoly/v68-rohy/bilance.csv) · [Příčný profil](../../docs/protokoly/v68-rohy/prurez.csv)

`--corners` je vypnutá pokusná úprava tlakové projekce na průřezech kolem svislé hrany kvádru. Vyžaduje `--cut` a `--momentum`. Samostatnou kontrolu `SideFlow` tvoří přenos vody podél boku a 64 výpočtů tlaku v rohu s jedinou kapalnou buňkou. Všechny rozměry jsou v metrech, tlaky v Pa a jejich časové integrály v Pa·s.

Z kořene projektu v PowerShellu 7.4 nebo novějším po sestavení podle následující části. Použij novou pracovní složku. Volba `--exe` přepisuje příslušné běhy. První příkaz Pythonu spustí obě řady včetně jemného časového záznamu. Návratový kód 1 po vypsání tabulky znamená, že některá fyzikální mez zůstala nesplněná. Druhý příkaz spustí doplňkové zkoušky polohy a zkontroluje bilanci vody. Bez `--exe` skripty čtou hotové výpočty.

```powershell
ctest --test-dir build/v68 -C Release -R 'Transport\.SideFlow$' --output-on-failure
python Tests/Reference/StreamComparison.py build/v68/rohy build/v68/spheric.zip build/v68/rohy-vysledky --corners --exe build/v68/Release/SurfaceLab.exe --jobs 4
python Tests/Reference/SideBalance.py build/v68/rohy/corners build/v68/rohy-vysledky --exe build/v68/Release/SurfaceLab.exe
```

- `marin` s `--track --sides` přidá do vedlejšího záznamu řádky `bok`. Obsahují čas, objem nad vybranou částí překážky, čistý přítok čelem a odtok zadem, odtok a návrat bokem, odchozí příčnou hybnost, největší chybu bilance podkroku a impulsy v řadách od středu k boku. Počet řad omezuje dostupných 16 sond včetně pěti základních. Hlavní výstup se nemění.
- Řádky `smaceni` obsahují začátek a konec přijatého podkroku, smáčený podíl P7, impuls a impuls před vážením. Pro šest krychlových sítí kontroluje `SideBalance.py` shodu obou integrálů v každém bloku po 10 ms a uloží [rozklad podle pokrytí](../../docs/protokoly/v68-rohy/smaceni.csv). Starší záznamy bez těchto řádků vyžadují zopakovat šest krychlových běhů.
- `offset-minus` a `offset-plus` posunou překážku i sondy podél X o −10 a +10 mm. Mění se i vzdálenost od stavidla. `phase` ponechá vše na původním místě a posune příčnou síť o půl buňky. Tyto pomocné režimy vyžadují `--track` a nemají hodnocení proti měření. Srovnávací skript odmítne jejich záznam při záměně za `marin`.

### Hybnost souvislého listu v letu

[Výsledky a omezení](../../docs/protokoly/Hybnost-v68.md) · [Průběh na P7](../../docs/protokoly/v68-hybnost/porovnani.html) · [Řezy souvislou vodou](../../docs/protokoly/v68-hybnost/vetve.csv)

`--momentum` zapíná výpočet tlakového impulsu podle skutečné hmotnosti vody na obou stranách stěny buňky. Vyžaduje `--flight`. Na obou stranách porovnání používáme i `--contact`. Volba `--branches` u scénáře `marin` vyžaduje `--track` a do vedlejšího záznamu přidá řádky `list` s odhadem toků přes tři řezy. Obě volby jsou standardně vypnuté.

Po [sestavení](#pohyblivá-hladina-v68) spusť z kořene v PowerShellu 7.4 nebo novějším. Pro porovnání s měřením potřebuješ archiv SPHERIC 2 v1.1 a balíček Pythonu `xlrd`. Zvol prázdnou pracovní složku. Se zadaným `--exe` se příslušné běhy přepíší, při vynechání se pouze vyhodnotí. Srovnávací skript vrací 1 při nesplněných mezích MARIN. Po dokončeném výpočtu lze přesto spustit rozbor větví.

```powershell
cmake -S . -B build/v68 -DBUILD_TESTING=ON
cmake --build build/v68 --config Release --target SurfaceLab TransportTests
ctest --test-dir build/v68 -C Release -R 'Transport\.(Sheet|InvalidMomentum|MomentumClock)' --output-on-failure
foreach ($test in 'Sheet','SheetBefore','Sheet3D','SheetContact','SheetSlab') {
    & ./build/v68/Release/TransportTests.exe $test > "build/v68/$test.csv"
}
python Tests/Reference/StreamComparison.py build/v68/hybnost build/v68/spheric.zip build/v68/hybnost-vysledky --momentum --exe build/v68/Release/SurfaceLab.exe --jobs 4
python Tests/Reference/SheetBranches.py build/v68/hybnost build/v68/hybnost-vysledky/vetve.csv --exe build/v68/Release/SurfaceLab.exe --jobs 4
```

`Sheet` a `SheetBefore` měří pohyb těžiště a průměrnou rychlost listu po změně a před ní. `Sheet3D` zkouší pohyb do stran, rotaci a smyk. `SheetContact` a `SheetSlab` opakují krátké a delší dopady s novou projekcí. Poslední příkaz porovnává osm běhů do 1,40 s s hlavními záznamy. V každém musí odpovídat všechny společné řádky včetně času a zatížení.

### Kontakt spodního rozhraní vodního listu

[Protokol a omezení](../../docs/protokoly/Dosednuti-v68.md) · [Průběh P7](../../docs/protokoly/v68-dosednuti/porovnani.html) · [Poloha vody při začátku měřeného nárazu](../../docs/protokoly/v68-dosednuti/prichod.csv)

Volba `--contact` používá pokusný kontakt s vodorovnou stěnou. Vyžaduje `--spray --deposit`. Do pokusu s přesnou geometrií vstupují i další volby popsané níže. Volbu ztráty nad hranou `--edge` při tomto porovnání nepoužíváme. Stejná volba `--contact` u skriptu pro porovnání vybere řadu kontaktu místo řady se ztrátou.

Po sestavení spusť z kořene v PowerShellu 7.4 nebo novějším. První tři příkazy nevyžadují měření. Poslední použije původní archiv SPHERIC 2 v1.1 a balíček Pythonu `xlrd`. Pracovní složky zvol prázdné. Bez `--exe` se vyhodnotí už uložené běhy. Výsledek 1 po vypsání počtů úspěšných případů znamená, že validace zůstala otevřená.

```powershell
ctest --test-dir build/v68 -C Release -R 'Transport\.(Contact|InvalidContact|Slab|Film|Air)' --output-on-failure
& ./build/v68/Release/TransportTests.exe Contact > build/v68/Contact.csv
& ./build/v68/Release/TransportTests.exe Slab > build/v68/Slab.csv
python Tests/Reference/StreamComparison.py build/v68/list build/v68/spheric.zip build/v68/list-vysledky --contact --exe build/v68/Release/SurfaceLab.exe --jobs 4
```

`Contact` vypisuje krátké svislé dopady a kontroluje i náklon, vzduch a obnovu stavu. `Slab` vypisuje delší let při pevné tloušťce vody. Srovnávací skript počítá 28 kombinací bez úpravy a 28 s ní, k tomu šest jemných záznamů pro ověření hodin. Vedle grafu a souhrnů ukládá `prichod.csv`. V něm jsou meze nejnižší buňky s alespoň 10 % vody v řezu nad P7 a rychlosti v ní při prvním výrazném impulsu v měření. Kladná rychlost Z míří vzhůru.

V souboru [poradi.csv](../../docs/protokoly/v68-dosednuti/poradi.csv) se porovnává čas prvního výrazného tlakového impulsu zvlášť pro P5 až P8. Prázdný čas znamená, že sonda v okně nárazu nedosáhla desetiny největšího impulsu za 10 ms změřeného na dané sondě.

### Časování a návrat souvislého proudu

[Výsledky a omezení](../../docs/protokoly/Proud-v68.md) · [Časování](../../docs/protokoly/v68-proud/casovani.csv) · [Průběh P7](../../docs/protokoly/v68-proud/porovnani.html) · [Čidla P5 až P8](../../docs/protokoly/v68-proud/porovnani.csv)

`marin` ukládá výsledek po 10 ms, `sensor` po 1 ms. Oba dostávají stejný počet bloků po 10 ms. Třetí číselný parametr 200 tedy znamená dvě sekundy. Hodnota 1000 před ním určuje nejdelší podkrok 1 ms. Kratší podkroky volí řešič. Při záznamu jemnějším než podkrok se jeho impuls rozdělí podle délky překryvu. Tlak v podkroku je konstantní, geometrie se načte po jeho dokončení. Jemný záznam sám nezvyšuje fyzikální rozlišení.

Po sestavení spusť z kořene projektu v PowerShellu. Pro první příkaz postačí Python bez dodatečných balíčků. Druhý vyžaduje původní archiv SPHERIC 2 v1.1 a balíček `xlrd`. Vyber prázdné pracovní složky. Volba `--exe` znovu spočítá 56 běhů a šest kontrol časování a přepíše pracovní data. Bez ní se použijí hotové výpočty. Volba `--jobs` nastaví počet současných běhů.

```powershell
ctest --test-dir build/v68 -C Release -R 'Transport\.(Edge|Clock|Sampling)' --output-on-failure
python Tests/Reference/StreamComparison.py build/v68/proud build/v68/spheric.zip build/v68/proud-vysledky --exe build/v68/Release/SurfaceLab.exe --jobs 4
```

Varianta `kapky` navazuje na předchozí řadu se všemi přepínači až po `--isolated`. Varianta `hrana` přidává `--edge` pro pokusnou ztrátu při rozšíření proudu. Vyžaduje `--cut` a ve výchozím nastavení je vypnutá. Skript ukládá obě tabulky a graf. Návratový kód 1 po vypsání počtů úspěšných případů znamená nesplněnou fyzikální validaci. Neshoda časování nebo poškozený vstup vyvolá výjimku ještě před zápisem tabulek.

### Stopa oddělené vody a přenos hybnosti

[Výsledek a meze](../../docs/protokoly/Stopa-v68.md) · [Graf pro 28 případů](../../docs/protokoly/v68-stopa/porovnani.html) · [Číselné výsledky](../../docs/protokoly/v68-stopa/porovnani.csv)

Po sestavení podle následující části spusť v PowerShellu 7.4 nebo novějším z kořene projektu tyto zkoušky. K porovnání potřebuješ původní archiv SPHERIC 2 v1.1 a balíček Pythonu `xlrd`. Pracovní složku zvol prázdnou. Přepínač `--exe` znovu spočítá a přepíše všechny čtyři nové řady po 28 případech. Bez něj se vyhodnotí už hotové výpočty. Výchozí řadu čte skript z archivu projektu `docs/protokoly/v68-vystrik`.

```powershell
ctest --test-dir build/v68 -C Release -R 'Transport\.(Landing|Compact|Capture|Plate|Isolated|Reservoir|InvalidCompact)' --output-on-failure
& ./build/v68/Release/TransportTests.exe Plate
& ./build/v68/Release/SurfaceLab.exe marin 30 1000 200 --crest --spray --cut --deposit --plume --flight --track --compact --reservoir --capture --isolated > build/v68/dopad.csv 2> build/v68/dopad.log
python Tests/Reference/FootprintComparison.py build/v68/stopa build/v68/spheric.zip --exe build/v68/Release/SurfaceLab.exe --jobs 4 --html build/v68/stopa.html > build/v68/stopa.csv
```

- `--compact` upraví dvojice toků během letu. Vyžaduje `--flight`. `--reservoir` zachová přesnou délku nádrže 3,22 m a vyžaduje `--cut`. `--capture` oddělí svislou rychlost dopadu od rychlosti filmu. `--isolated` omezí korekci rozptylu na řídké kapky. Obě poslední volby vyžadují `--compact`. Tyto volby podporuje také `Tools/surface_cases.py`.
- `CompactFlight` ověřuje dráhu a první dva momenty rozložení vody. `Capture` testuje rovné dno, `Plate` zvednutou plochu ve výšce 16 cm. Přípona `Reverse` znamená opačný směr letu. Čas a polohu vážíme skutečně předaným impulsem.
- [Porovnávací skript](../../Tests/Reference/FootprintComparison.py) vypíše soubor CSV a na přání vytvoří místní graf HTML. Sloupce `P7_ok`, `naraz_ok` a `D05_ok` rozlišují samotné P7, celou sadu v okně nárazu a původní interval D05. Jednička znamená splnění podmínek. Pokud některý případ poslední varianty nesplní všechny podmínky, skript po zápisu výsledků vrátí kód 1.

### Let vody nad překážkou

[Vyhodnocení výstřiku](../../docs/protokoly/Vystrik-v68.md) · [Porovnání výšky, polohy a P7](../../docs/protokoly/v68-vystrik/let.html) · [Tabulka P5 až P8](../../docs/protokoly/v68-vystrik/let.md)

Nejprve sestav obě zkušební aplikace. Test `Drag` ověří analytický útlum rychlosti podél stěn. Test `FlightReport` porovná dráhu těžiště s vrhem v tíhovém poli a vypíše také původní variantu. Dále je uveden jeden úplný běh se třemi přepínači navíc a opakování celé hlavní řady. Výsledky ukládej do nového adresáře. Archiv SPHERIC 2 v1.1 musí být uložen pod uvedeným názvem, čtení tabulek měření vyžaduje balíček Pythonu `xlrd`.

```powershell
cmake -S . -B build/v68 -DBUILD_TESTING=ON
cmake --build build/v68 --config Release --target SurfaceLab TransportTests
& ./build/v68/Release/TransportTests.exe Drag
& ./build/v68/Release/TransportTests.exe FlightReport
& ./build/v68/Release/TransportTests.exe Landing
& ./build/v68/Release/SurfaceLab.exe marin 30 1000 200 --crest --spray --cut --deposit --plume --flight --track > build/v68/marin-30-1000.csv 2> build/v68/marin-30-1000.log
python Tools/surface_cases.py build/v68/vystrik --exe build/v68/Release/SurfaceLab.exe --archive build/v68/spheric.zip --air-control --crest --spray --cut --deposit --plume --flight --track
python Tests/Reference/JetComparison.py build/v68/spheric.zip docs/protokoly/v68-vystrik --html build/v68/let.html
```

- `--plume` zapíná odpor stěn a souměrnost u dolní hranice Y. `--flight` mění přenos tenkého proudu. Přepínače jsou samostatné a oba vyžadují `--spray --cut --deposit`. Výchozí režim zůstává beze změny.
- `Landing` ověří místo a čas dopadu i předání svislé hybnosti dnu. Sloupec `rozptylSigma_m` udává směrodatnou odchylku polohy zásahu v metrech.
- `--track` vyžaduje `--spray --cut`. Zapíše do protokolu řádky `rez,` podle záhlaví v [JetComparison.py](../../Tests/Reference/JetComparison.py). Zahrnuje výšku, rychlosti a průtoky v řezu i impulsy a smáčení čtyř míst na horní ploše. Výstup na standardním výstupu má dál 28 sloupců s volbou `--deposit`. Pro přesměrování do souborů použij PowerShell 7.4 nebo novější.
- Úplná řada vrací nenulový kód, pokud některý požadavek neprojde. Poslední příkaz nezávisle znovu načte **uložené** řezy tří variant (původní, pouze odpor, odpor s letem), ověří časovou osu a P7 a vytvoří porovnání. Vychází i ze starších [průřezů](../../docs/protokoly/v68-prurezy/runs.txt). Pro každou další sérii jsou příkazy a skutečné rozměry v jejím souboru `runs.txt`.

### Předchozí pokusy

[Přesnost u hrany](../../docs/protokoly/Hrana-v68.md) · [Čas zatížení P7](../../docs/protokoly/v68-hrana/marin.html) · [Špičky a čas nárazu](../../docs/protokoly/Naraz-v68.md) · [Interaktivní graf MARIN](../../docs/protokoly/v68-celo/marin.html) · [Vzduch v mezeře u stěny](../../docs/protokoly/Mezera-v68.md) · [První model kontaktu](../../docs/protokoly/Kontakt-v68.md) · [Přenos tvaru](../../docs/protokoly/Opravy-v68.md) · [Původní D04–D06](../../docs/protokoly/Povrch-v68.md) · [Scénáře](SurfaceLab.cpp)

```powershell
cmake -S . -B build/v68 -DBUILD_TESTING=ON
cmake --build build/v68 --config Release --target SurfaceLab TransportTests
ctest --test-dir build/v68 -C Release -R 'FluidJenda.Transport[.]' --output-on-failure
& ./build/v68/Release/SurfaceLab.exe jet 40 1000 35
python Tests/Reference/SurfaceChecks.py --synthetic docs/protokoly/v68-celo
```

Po názvu případu následuje počet buněk na metr, převrácená hodnota nejdelšího kroku v sekundách a počet intervalů. Standardní výstup obsahuje CSV, diagnostika jde na stderr. Při překročení limitu se interval půlí nejvýše do hloubky 12. Skutečné kroky uvádí [záznam běhů](../../docs/protokoly/v68-celo/runs.txt).

| Případ | Interval | Veličiny |
|---|---|---|
| `translate`, `rotate` | 1 s | Tvar, těžiště a bilance po jedné nebo 60 periodách. `maxHalfPeriodL1` zahrnuje i mezilehlé půlperiody. |
| `channel`, `full`, `pbf` | 10 ms | Kanál se symetrií, celá šířka na mřížce a částice. Obě měrky a objem. |
| `marin`, `sensor`, `vent` | 10 ms | H2, H4, P1, P7. Druhá varianta ukládá deset vzorků na interval. Třetí vypne přetlak v kapsách i mezerách a ponechá odečet filmu. |
| `fall` | 2 ms | Těžiště, vzduchová mezera a kontakt s tůní. |
| `jet` | 10 ms | Svislý profil každých 50 ms, α a rychlosti v ose X a Z. |

Přepočet celé matice vyžaduje desítky minut na CPU. [Archiv měření SPHERIC 2](https://www.spheric-sph.org/tests/test-02) ulož jako `build/v68/spheric.zip`. Bez `--archive` stačí standardní knihovna Pythonu 3.10+ a vyhodnotí se pouze syntetické meze. Bez `--exe` skript očekává již vygenerované soubory CSV a jednotlivé logy. Archivovaná CSV lze vyhodnotit přímo pomocí `SurfaceChecks.py`. Výchozí test ponechává P7 v původním okně 0,40–0,90 s. Volba `--impact` a celá matice hodnotí dopad 0,90–1,40 s. Nesplnění meze vrací kód 1 i po úspěšném vytvoření grafu.

```powershell
python -m pip install xlrd
$data = "docs/protokoly/v68-celo"
python Tests/Reference/ImpactComparison.py build/v68/spheric.zip docs/protokoly/v68-mezera $data marin-30-1000.csv marin-36-1000.csv marin-36-2000.csv marin-40-1000.csv marin-40-2000.csv
python Tests/Reference/SurfaceChecks.py --archive build/v68/spheric.zip "$data/marin-40-1000.csv"
python Tests/Reference/SurfaceChecks.py --impact --archive build/v68/spheric.zip "$data/marin-30-1000.csv" "$data/marin-36-1000.csv" "$data/marin-36-2000.csv" "$data/marin-40-1000.csv" "$data/marin-40-2000.csv"
python Tools/surface_cases.py build/v68/repeat --air-control --exe build/v68/Release/SurfaceLab.exe --archive build/v68/spheric.zip
```

### Směrové zjemnění u pokusu MARIN

Volba `--crest` u pokusů `marin`, `sensor` a `vent` zachová zadané příčné rozlišení Y (sudé číslo od 16 do 100). V rovině proudu X/Z použije nejméně 32 buněk na metr v celé doméně, aby na výšku překážky připadlo alespoň pět buněk. Bez této volby se počítá původní krychlová síť. V názvu souboru zůstává příčné rozlišení. Skutečné dělení os je v řádku `cells_per_m` v protokolu a v popisku grafu.

```powershell
& ./build/v68/Release/SurfaceLab.exe marin 20 2000 200 --crest
python Tools/surface_cases.py build/v68/crest --air-control --crest --exe build/v68/Release/SurfaceLab.exe --archive build/v68/spheric.zip
$data = "docs/protokoly/v68-hrana"
python Tests/Reference/ImpactComparison.py build/v68/spheric.zip docs/protokoly/v68-celo $data marin-20-500.csv marin-20-1000.csv marin-20-2000.csv marin-30-1000.csv marin-30-2000.csv
```

[Porovnání nárazu](../../Tests/Reference/ImpactComparison.py) vypíše tlaky, příchod vody na H2, smáčení a rozklad impulsu P7 před a po 1,20 s. Porovnává celé dvě sekundy. Pokud se podle protokolu liší dělení, připouští jen rozdíl objemu odpovídající zaokrouhlení délky zásobníku. Spolu s CSV ponech soubor `runs.txt` nebo příslušný `.log`. Časy prahu, maxima a podílů impulsu mají rozlišení 10 ms. Diagnostika nemění kritéria D05.

`experimentalYScale` je poměr fyzické šířky k výpočetnímu kroku. Rozsah 1 až 2 platí pro tuto laboratoř. Měřítko odlišné od 1 vyžaduje `experimentalImpact` a volnou hladinu bez zdrojů. Souřadnice Y a rychlosti ve směru Y se při vstupu do sítě dělí měřítkem. Při čtení ze sítě se jím násobí včetně objemu a hmotnosti. Tlak v Pa a čas v sekundách zůstávají stejné. Výstup laboratoře už převody zahrnuje.

V [laboratoři](SurfaceLab.cpp) má každá mřížka zapnutou volbu `VolumeConfig::experimentalImpact` pro zkoušení nové projekce tlaku a přenosu hybnosti. V jádře má volba výchozí hodnotu `false` (vypnuto), protože na hrubších sítích se zhoršila shoda impulsu P7 s měřením. Pro vlastní pokus v C++ nastav `config.experimentalImpact = true;` před přípravou oblasti metodou `Prepare`. Používej stejnou volbu během celého pokusu i při jeho obnově.

### Průřezy překážky a svislá hybnost kapek

Pro pokus MARIN lze k `--spray` samostatně přidat `--cut` pro přesné objemy a plochy kvádru a `--deposit` pro záchyt svislé hybnosti rozptýlené vody na vodorovném dně. Přepínač `--crest` nadále určuje pouze směrové zjemnění. Bez něj se počítá na krychlích. Nové volby jsou ve výchozím stavu vypnuté. V C++ odpovídají polím `experimentalCuts` a `experimentalDeposition` ve struktuře `VolumeConfig`. Jsou určené pro volnou hladinu bez zdrojů. Při ořezu musí počáteční data dodat jak volný podíl objemu `beta`, tak plochu otevřené části každé stěny `areaM2`. Příklad je v [SurfaceLab.cpp](SurfaceLab.cpp).

```powershell
$exe = "./build/v68/Release/SurfaceLab.exe"
& $exe marin 30 1000 200 --crest --spray --cut
& $exe marin 30 1000 200 --crest --spray --cut --deposit
python Tools/surface_cases.py build/v68/prurezy --air-control --crest --spray --cut --deposit --exe $exe --archive build/v68/spheric.zip
python Tests/Reference/ImpactComparison.py build/v68/spheric.zip docs/protokoly/v68-rozstrik docs/protokoly/v68-prurezy marin-20-1000.csv marin-30-1000.csv
```

První dva příkazy porovnají dopad na stejném kvádru při kroku nejvýše 1 ms. Třetí spustí 61 běhů a vytvoří přehled. Překročení mezí přesnosti vede k návratovému kódu 1. Poslední příkaz porovná uložené běhy bez nového výpočtu. Sloupec `drop7_Pa_s` uvádí příspěvek kapek za jednotlivý výstupní interval, zahrnutý již v celkovém impulsu `i7_Pa_s`. Nepřičítat podruhé. [Výsledky, meze a další kontroly](../../docs/protokoly/Prurezy-v68.md).

### Pád kapek a vzduchová mezera

Volba `--spray` zapíná pokusný přenos izolovaných stop vody a odhad, jaká část proudu po pádu zůstane nad původní buňkou. V C++ nastav `config.experimentalSpray = true;` spolu s `experimentalImpact` před přípravou oblasti. Výchozí hodnota je vypnuto. [Výsledky a omezení](../../docs/protokoly/Rozstrik-v68.md) rozlišují chybu tlakového impulsu a zpoždění nárazu.

```powershell
& ./build/v68/Release/SurfaceLab.exe jet 20 1000 35 --spray
& ./build/v68/Release/SurfaceLab.exe marin 20 1000 200 --crest --spray
python Tools/surface_cases.py build/v68/spray --air-control --crest --spray --exe build/v68/Release/SurfaceLab.exe --archive build/v68/spheric.zip
$data = "docs/protokoly/v68-rozstrik"
python Tests/Reference/ImpactComparison.py build/v68/spheric.zip docs/protokoly/v68-hrana $data marin-20-500.csv marin-20-1000.csv marin-20-2000.csv marin-30-1000.csv marin-30-2000.csv
```

První příkaz ověří proud přes hranu police. Druhý počítá dvě sekundy při nejdelším kroku 1 ms. Třetí zopakuje matici 61 běhů. V ní se `--spray` používá pro `marin`, `sensor` a `vent`. Syntetické kontroly zůstávají srovnatelné s dosavadními výsledky. Proud přes polici se zapnutou volbou ověřují navíc testy `JetSpray` a `JetSprayFine`. Při překročení mezí vrací vyhodnocení matice nenulový kód i po úspěšném výpočtu. Doplňkové příkazy jsou v [protokolu kontrol](../../docs/protokoly/v68-rozstrik/overeni/runs.txt).

V CSV pokusu MARIN přibudou tři pole pro sloupec se středem P7. `gap7_cells` počítá vrstvy s méně než 10 % vody od stěny po první vrstvu s alespoň 10 % vody. Hodnota −1 znamená, že taková vrstva chybí. `trace7_m` sčítá množství vody v těchto řídkých vrstvách jako výšku v metrech. `base7_alpha` je objemový podíl vody těsně nad stěnou. Smáčený podíl plochy sondy `wet7` se určuje samostatně z geometrie rozhraní. Nula v `gap7_cells` ještě nedokazuje kontakt.

### Tlak na stěně

Ve `FreeSurface` určuje `VolumeConfig::airBulkPa` objemový modul vzduchu v Pa. Výchozí hodnota 141 855 Pa odpovídá linearizaci kolem jedné atmosféry. Nula vypne tlakovou vazbu vzduchu. Buňky u horního okraje odvětrávají nádrž. Do výpočtu tlaku a rychlosti vstupují společné kapsy i uzavřené mezery pod souvislou vrstvou vody. U odvětrané mezery je přenos zatížení přes film nadále aproximací při odečtu sondy.

Sloupce `gas1_Pa_s`, `gas7_Pa_s` uvádějí příspěvek plynu, `film1_Pa_s`, `film7_Pa_s` dodatečný příspěvek filmu po odečtení přetlaku plynu. Oba jsou už součástí celkového impulsu. `maxPockets` zahrnuje společné kapsy i jednotlivé uzavřené sloupce u stěny. Spolu s absolutní velikostí přetlaku `maxGas_Pa` jde o průběžná maxima v celé nádrži. Volba `--air-control` přidá tři srovnání s odvětráním a tři kombinace sítě a kroku. Graf porovná celkový impuls P7 se stejnou sítí a krokem při vypnutém přetlaku.

V režimech `FreeSurface` a `Dynamics` přijímá `VolumeInputs::walls` až 16 sond. Například `in.walls={{1,MacAxis::Z,3,3,0}}` umístí sondu na dno pod buňkou (3, 3, 0) v oblasti 1. Volitelné posuny `u,v` vůči středu jsou v násobcích Δx v rozsahu ±0,5 podél dalších dvou os v cyklickém pořadí. Poslední parametr `intoFluid` je +1 nebo −1 podle směru od stěny. Po potvrzení kroku odpovídá index v `grid.Projection().walls` pořadí ve vstupu pro danou oblast v rámci celého seznamu. Impulsy jednotlivých potvrzených intervalů se sčítají, maxima se porovnávají.

V CSV znamená číslice 1 nebo 7 příslušnou sondu. `p1_Pa` a `wet1` jsou poslední tlak a smáčený podíl plochy. Na suchou část může působit vzduch. `i1_Pa_s` a `peak1_Pa` zahrnují všechny přijaté podkroky od předchozího řádku. `raw1_Pa_s` vynechává vážení smáčením. `cell1_Pa` je původní bodový odečet pro kontrolu. U čidla P7 platí stejné značení. Průměrný tlak za interval je jeho impuls dělený dobou trvání.

V API nastav `inputs.mode=VolumeMode::FreeSurface`. Příkaz `inputs.gates={{c.id,4,2}}` na začátku intervalu otevře spodní dvě vrstvy na rovině mezi sloupci 3 a 4 přes celou šířku, ostatní uzavře. Další interval bez příkazu zachová stav. Při chybě znovu použij poslední potvrzenou revizi. `grid.Transport()` obsahuje rozsah α, největší Courantovo číslo, změnu objemu, zaokrouhlení a počet omezení toku. `VolumeMode::Advection` slouží pouze k předepsanému periodickému pohybu bez gravitace a tlaku.

## Dynamická zkouška v67

[Výsledky D02 a D03](../../docs/protokoly/Projekce-v67.md) · [Výpočetní jádro](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp)

`ProjectionLab` spouští nádrž s nulovým počátečním tlakem. Argumenty určují rozlišení na každé ose (20, 40, 80), počet kroků za sekundu (60, 120) a dobu výpočtu (1 až 60 s). Řádek CSV obsahuje skutečné délky kroků, počet iterací, reziduum, chybu divergence, horní mez rychlosti, chybu přetlaku u dna, hmotnostní chybu a čas běhu. Nenulový návratový kód znamená chybu příkazu nebo nesplněnou zkoušku.

```powershell
cmake -S . -B build/v67 -DBUILD_TESTING=ON
cmake --build build/v67 --config Release --target ProjectionLab ProjectionTests
& ./build/v67/Release/ProjectionLab.exe 20 60 60
& ./build/v67/Release/ProjectionTests.exe Convergence
ctest --test-dir build/v67 -C Release -R 'FluidJenda.Projection[.]' --output-on-failure
```

`Convergence` spustí dvě oddělené dutiny ve všech šesti kombinacích sítě a kroku. Porovnává rychlosti i tlak s předem známým řešením a provádí druhou projekci téhož pole.

## Analytická reference v66

[Ukázkový řez](../../docs/protokoly/v66/section.svg) · [Data](../../docs/protokoly/v66/section.csv) · [Měřicí protokol](../../docs/protokoly/Objem-v66.md)

`VolumeLab` zapíše analytický stav nádrže v čase 0 s. Rozměry jsou 1 × 1 × 1 m, hladina je 0,5 m nad dnem. Voda má hustotu 1 000 kg/m³. Ve vzduchu je nulový přetlak. Pod vodou je zadán vztah `p = ρ g (0,5 − z)`. Všechny rychlosti začínají na nule.

Z kořene repozitáře s CMake v PATH na Windows a generátorem Visual Studio spustíš například

```powershell
cmake -S . -B build/v66 -DBUILD_TESTING=ON
cmake --build build/v66 --config Release --target VolumeLab VolumeTests
& ./build/v66/Release/VolumeLab.exe build/v66/tank 40
Invoke-Item ./build/v66/tank/section.svg
ctest --test-dir build/v66 -C Release -R 'FluidJenda.Volume[.]' --output-on-failure
```

Poslední argument volí počet buněk na každé ose. Dostupné jsou `20`, `40` a `80`. Výchozí hodnota je `20`. Další běh do stejné složky přepíše oba výstupy. U generátoru s jedinou konfigurací je program přímo ve složce sestavení.

- `section.csv` obsahuje jeden řádek na buňku řezu XZ, od dna nahoru a v každé řadě podle rostoucího X. Řez leží ve středech buněk s indexem `j = N/2` od nuly. Pro 20³ je to y = 0,525 m. Souřadnice jsou v metrech. Sloupce `alpha` a `beta` udávají podíl vody v dostupném objemu a podíl dostupného objemu v buňce. Následuje přetlak v Pa a rychlosti ve směrech X, Y, Z v m/s.
- `section.svg` zobrazuje řez a svislý profil v buňkách `i = j = N/2`. Body pocházejí z měrek, spojitá čára vyjadřuje analytický předpis. Po najetí na bod se ukáže výška a přetlak.

## Použití jádra

```cpp
#include "FluidJenda/Volume3D.h"

bool ReadTank(FluidJenda::VolumeProbe& reading)
{
    using namespace FluidJenda;
    VolumeConfig c;
    c.id=1;
    c.nx=c.ny=c.nz=20;
    c.dx=.05;
    c.depthM=.5;
    DomainWorld world;
    if (!world.Prepare(c)) return false;
    auto initial=world.AcquireSnapshot();
    VolumeTrial trial;
    VolumeInputs inputs{initial->revision,VolumeMode::Dynamics,{{.01,1,c.id}}};
    if (!world.TryAdvance(.02,inputs,trial) || !world.Commit(trial)) return false;
    return world.AcquireSnapshot()->Probe({.5,.5,.1},reading);
}
```

Samotné `Prepare(c)` vytvoří uzavřený box s vodou a nulovým počátečním přetlakem. Pro analytický profil použij `VolumeLab::Tank` z [Tank.h](Tank.h). Vlastní `VolumeSeed` může při inicializaci upravit buňky a stěny. Odkaz na něj stačí po dobu volání `Prepare`.

`Timeline` časuje značky nad neměnnými poli. Výchozí `Dynamics` počítá gravitaci a projekci v každém podkroku. Výsledky posledního dynamického intervalu poskytuje `snapshot->Find(id)->Projection()`. Při chybě zkontroluj `StepResult` a ponech poslední potvrzený snímek. `RetrySmallerDt` nabízí kratší krok. U vyčerpání iterací prověř také mez `maxIterations`.

Pro ustálený přítok a odběr lze před `TryAdvance` zadat např. `inputs.sources={{c.id,0,0,0,.001,{.1,0,0}},{c.id,19,0,0,-.001,{}}};`. Každý zdroj platí pro celý interval a je určen ID oblasti, indexy buňky, průtokem v m³/s a vstupní rychlostí v m/s. Odběr používá místní rychlost. Přítok a odběr musí být v každé propojené části vody vyrovnané. Zdroje podporuje pouze režim `Dynamics`, který vyžaduje pevné stěny a rozhraní vody se vzduchem na stěnách buněk.
