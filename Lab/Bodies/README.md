# Tělesa ve vodě · v59

[Protokol a omezení](../../docs/protokoly/Telesa-v59.md) · [Jádro](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/BodyTank.h)

V kořeni repozitáře s CMake 3.21+, překladačem C++17 a Pythonem 3 spusť následující příkazy. První příkaz ověří úplný seznam a spustí celou sadu. Zbývající příkazy lze opakovat samostatně.

```sh
python Tools/verify.py --inventory
ctest --test-dir build/preflight -C Release -R "Bodies[.]" --output-on-failure
python Lab/Bodies/view.py build/preflight/bodies
```

Otevři Telesa.html v aktuálním Edge či Chromu. Přehrávač ukazuje záznamy. V režimu podélného řezu je výška samotných vln pětkrát zvětšená. Boční pohled promítá trup a bednu do stejné roviny. Při překrytí je uvidíš oba v pohledu shora.

## Doplňková měření

Na Linuxu s jednou konfigurací spusť příkazy níže. Ve Visual Studiu je program ve složce build/preflight/Release a má příponu .exe. Každý běh ukládej do vlastní složky. Pro vydání se používá summary.csv z alternativních složek jako half.csv a fine.csv.

```sh
build/preflight/BodyTankRun build/half --half
build/preflight/BodyTankRun build/fine --fine
```

## Prezentace

Doplňkové kroky vyžadují Playwright a Chromium, Pillow s NumPy, FFmpeg s libx264 a Blender 4.3.2. Pro systémové Chromium přidej do příkazu check.py poslední argument s cestou k prohlížeči. Pro jinou cestu k písmům přidej za argument movie.py složku s NotoSans-Regular.ttf a NotoSans-Bold.ttf.

```sh
python Lab/Bodies/check.py build/preflight/bodies
python Lab/Bodies/movie.py build/preflight/bodies
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Bodies/blender.py -- build/preflight/bodies
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Bodies/blender.py -- build/preflight/bodies check
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Lab/Bodies/blender.py -- build/preflight/bodies render
```

V rozbaleném archivu měření nahraď cestu build/preflight/bodies slovem data. Všechny pokusy jsou v SI kromě výslovně označených mililitrů. Každá scéna pokrývá dvě sekundy.

| Soubor | Obsah |
|---|---|
| bodies.csv | 6 scén × 121 snímků, krok 1/60 s. mean_m je výška nad hladinou bez těles, body_m zdvih od rovnováhy nebo u kamene střed nad výchozí hladinou. z_m je absolutní výška středu ode dna. |
| bodies.bin | Čistá výchylka bez průměru v metrech. Float32 little-endian v pořadí scéna, snímek, 64 řádků odspodu, 96 sloupců zleva. HTML ukládá celá µm. |
| summary.csv | Extrémy ze všech fyzikálních kroků. Scény 0 plovák, 1 kámen, 2 rychlá, 3 pomalá, 4 opačná, 5 mělká, 6 klid, 7 plovák bez zpětné vazby, 8 a 9 impulz v58 bez vazby a s ní, 10 pomalá v mělké vodě. |
| energy.csv | Práce, ztráty a odchylky po každém kroku. Kladné znaménko práce znamená vstup do systému. Scény 7 a 8 jsou otevřené jednosměrné kontroly. |
| channel.csv | Průtokový pokus v samostatném korytě s pevnou překážkou a bez ní. through_m3 je kumulovaný průchod středem. |
| moments.csv, free.csv | Síly a momenty pro náklony hranolu a oddělený volný pohyb nádoby po šikmém zásahu částicí. |
