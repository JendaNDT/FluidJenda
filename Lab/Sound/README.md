# Laboratoř v64 · Zvuk vody

[Protokol a omezení](../../docs/protokoly/Zvuk-v64.md) · [První sestavení UE5](../../docs/Start-UE5-v64.md) · [Výchozí podmínky](baseline.md)

## Opakování

Z kořene repozitáře s CMake a kompilátorem C++17 spusť následující příkazy.

```sh
cmake -S . -B build/audio -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/audio --config Release --target WaterSoundTests SoundLab --parallel 2
ctest --test-dir build/audio -C Release -R 'Sound[.]' --output-on-failure
build/audio/SoundLab data
```

U generátoru Visual Studio spusť místo posledního řádku `build/audio/Release/SoundLab.exe data`. Volba `--ci` za názvem složky omezí běh na základní časové osy bez zvuku. Pro porovnání dvou běhů použij `python3 Lab/Sound/compare.py data druha-slozka`.

V plném běhu najdeš v adresáři data souhrn, stereo WAV a adresáře ve tvaru pokus–Hz–počet buněk na stranu. V každém je timeline.csv. Základní běhy 120-20 přidávají vstupy sources.csv, aktivní hlasy voices.csv a audio.wav. Číslo tick začíná jedničkou, čas v CSV označuje konec kroku. První stereo snímek bloku v souboru WAV má index (tick − 1) × 400 při 120 Hz.

Z plných dat lze obnovit výstupy i v rozbaleném Zvuk-data.zip. První dva příkazy vyžadují pouze Python 3.11+. Poslední dva používají Playwright s Chromium a pro video také FFmpeg s H.264 a AAC. Za `data` lze u nich přidat cestu k místnímu Chromiu.

```sh
python3 Lab/Sound/view.py data
python3 Lab/Sound/templates.py data
python3 Lab/Sound/check.py data
python3 Lab/Sound/movie.py data
```

## Zapojení do hry

Po úspěšném kroku předej jednu kopii SoundFrame v SI. Čas a tick musí růst. V rámci světa, oblasti, vrstvy a typu použij pro každý náraz nové nenulové ID a nastav eventTick na původní krok. Hodnota nula u eventTick přiřadí kontakt právě zpracovávanému kroku. Při více producentech rozděl rozsahy ID. Pro potok, vodopád, přelévání a var drž stejné ID po celý děj a dodávej aktuální hodnoty v každém kroku. I prázdný krok posílej kvůli doznění. Při pauze pozastav i odběr a zařízení. Po načtení zavolej Submit s restored=true a s aktuálními trvajícími zdroji. Při změně mapy změň klíč world.

Konfigurace SoundConfig obsahuje pro každý druh zesílení, poměr výšky tónu, jas a prioritu. Configure ji ověří a vymaže předchozí stav. Nulový počet hlasů ztiší výstup. Úplné vypnutí získáš vynecháním odběru po StopWaterSound. Pravý vektor posluchače má jednotkovou délku. Stínění occlusion 0 až 1 určuje hra, například podle překážek mezi posluchačem a zdrojem.

## Volitelné šablony MetaSounds

V adresáři data/MetaSounds je šest mono WAV 48 kHz a metasounds.json s popisem dvou zapojení. JSON je předpis pro sestavení v editoru. Importuj WAV do /Game/FluidJendaLab/Audio a vytvoř šest stereo MetaSound Source podle pole sources. Každému přiřaď odpovídající Wave Asset a vstupy float a int. U kapky a kroku připoj On Finished. U čtyř smyček odeber rozhraní UE.Source.OneShot a zapni Loop. Přehrávač ovládá FJPitch jako poměr frekvencí, Wave Player používá půltóny. Převod je 12 × log₂(max(0,01, FJPitch)). Za dolní propust zařaď zesílení a stereo panoramu. FJWet už ovlivnil FJCutoffHz, další podvodní filtr je volitelný.

FJFlow je v m³/s, FJPower ve W, FJImpulse v N·s. FJAir, FJFill a FJWet jsou podíly. FJMaterial rozlišuje vodu (1), olej (2) a med (3). Tyto doplňkové vstupy lze použít k dalšímu ladění. Hlasitost začni nízko a zkontroluj rezervu při hustém dešti na společné sběrnici. Zdroje vycházejí z naší syntézy. Smyčky mají prolnutí 30 až 40 ms. Úryvky už obsahují původní barvu a obálku, v editoru je potřeba doladit výšku i hlasitost. Přesná referenční stopa používá vestavěný generátor.
