# Dopad vody · v58

C++ vytvoří čtyři ukázky, dvě kontroly rozlišení a zvlášť běh s místním přenosem v23. Všechny příkazy se spouštějí z kořene repozitáře. Pro kontrolu celé sady stačí Python 3, CMake 3.21+ a překladač C++17.

```sh
python Tools/verify.py --inventory
```

Samostatná reprodukce na Windows s generátorem Visual Studio a na Linuxu s běžným generátorem CMake používá stejnou cestu přes CTest.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release --target ImpactRun SurfaceExchangeTests
ctest --test-dir build/core -C Release -R "Exchange[.](Scenarios|Impact)" --output-on-failure
python Lab/Impact/view.py build/core/impact
```

Výsledkem je samostatný soubor Dopad.html. Přehraje ho aktuální Edge nebo Chrome. Doplňkové kroky vyžadují Playwright s Chromium, Pillow s NumPy, FFmpeg s libx264 a Blender 4.3.2. Pro jiné umístění písem předej za cestou k datům složku s NotoSans-Regular.ttf a NotoSans-Bold.ttf. Pro systémové Chromium přidej za cestu k datům v příkazu check.py cestu ke spustitelnému souboru.

```sh
python Lab/Impact/check.py build/core/impact
python Lab/Impact/movie.py build/core/impact
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Impact/blender.py -- build/core/impact
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Impact/blender.py -- build/core/impact check
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Impact/blender.py -- build/core/impact render
```

## Záznam

- `impact.bin` obsahuje samotné vlny v metrech, float32 na little-endian stroji, scéna 0–3, snímek 0–120, řádek 0–63 odspodu a sloupec 0–95. Vzorky leží ve středech buněk. Pro výšku přičti 0,12 m a base_m.
- `impact.csv` uvádí přírůstek průměru, čisté výchylky tří měrek, zdvih plováku od klidu, energii, počty a největší dosavadní chybu hmotnosti. `air.csv` zachycuje středy padajících dávek nad počáteční hladinou. ID v něm označuje pořadí při vypuštění.
- `events.csv` čísluje dopady v pořadí kontaktu v daném běhu, souřadnice jsou od dna. Spárování s air.csv podle x a y platí pro tento svislý pokus. Jeden kontakt na transakci. Energii a reakci při případném vícenásobném kontaktu počítej jednou za dávku.
- `summary.csv` navíc uvádí scény 4 a 5, poloviční krok a dvojnásobný počet módů v obou osách. `local.csv` používá jen Flow. Podrobnosti viz [protokol](../../docs/protokoly/Dopad-v58.md).
