# Údolí ve 3D · UE 5.9

Z kořene projektu v PowerShellu spusť `.\Tools\Start-FluidJenda.ps1 -UnrealRoot "$env:USERPROFILE\Epic Games\UE_5.9" -Play`. Parametr `-UnrealRoot` určuje instalační složku a `-Play` po sestavení a zkoušce spustí hru. Pokud je engine jinde, uprav cestu. Scéna vzniká až po spuštění hry na mapě Entry. Prohlídka funguje i při pozastavené simulaci.

## První prohlídka

1. Stiskni **2** pro pohled na výpust, pak **P**. Výpust se na dvacet sekund otevře.
2. Klávesou **3** se přenes k brodu. Mezerníkem zastav čas a přibliž se k čelu vlny. Klávesa **N** posune simulaci o 0,1 s.
3. Stiskni **R**, **4** a **B**. Sleduj rozšíření průrvy a zaplavení koryta shora. **1** vrátí kameru nad nádrž.

| Ovládání | Co dělá |
|---|---|
| WASD, myš nebo šipky | Let a otáčení kamery |
| Q / E | Dolů / nahoru |
| Levý Shift / levý Ctrl | Rychlý / pomalý let |
| Tab / M | Skrýt údaje / přepnout do původní mapy a zpět |
| P / C / B | Otevření na 20 s / zavření výpusti / protržení hráze |
| Mezerník / N / R | Běh či pauza / krok v pauze / obnova výchozího stavu |
| K / L | Uložit / načíst stav Údolí |
| J / H | Další samostatná zvuková ukázka / stop |

## Co zobrazuje hladina

Výška vychází ze součtu výšky dna a hloubky v mokrých buňkách. V každém rohu se vzorkují sousední buňky zvlášť pro obě strany hráze. Voda se po protržení propojí přes zaplavené části koruny. Rychlost proudění řídí pohyb detailu hladiny. Pěna je vizuální odhad. Odrazy kombinují obraz scény s panoramatem.

Jádro dál řeší mělkou vodu ve dvou vodorovných rozměrech. Stromy, skály, svahy nad hladinou a okolí mimo výpočetní mřížku slouží pro zobrazení. Kamera se drží nad zemí a může projít vegetací i konstrukcemi. Polohu testovacího vozu ukazuje mapa. Simulační síť má při běžném startu 256 × 128 buněk o hraně 0,5 m.

## Kontrola scény

Spusť UnrealEditor.exe s cestou k FluidJendaLab.uproject a parametry `-game -ValleyTour -RenderOffscreen -Unattended -NoSound -windowed -ResX=1280 -ResY=800`. Jde o automatický průlet bez zvuku a obsluhy s vykreslením mimo obrazovku v rozlišení 1 280 × 800. Průlet připraví ve složce Saved/Screenshots snímky Valley-93, Valley-138, Valley-183 a Valley-228 a skončí. Při prvním spuštění může příprava programů pro vykreslování povrchů (shaderů) dočasně skrýt některé povrchy. Automatická zkouška `-FluidJendaSmoke` běží bez scény a kontroluje fyzikální část.

## Materiály

Všechny materiály a textury pro běh jsou v Content/Valley. Pro spuštění není potřeba Blender ani síť. Nástroj Tools/Valley/Bough.py vytváří v Blenderu větev z geometrie, Tools/Valley/Materials.py sestavuje materiály přes PythonScriptPlugin v Unreal Editoru. Zdrojové fotografie pocházejí z [Poly Haven pod licencí CC0](https://polyhaven.com/license).

| Soubor | Zdroj |
|---|---|
| lake | [Lago d’Isola](https://polyhaven.com/a/lago_disola), tonemapped JPG |
| Bark | [Fir Tree 01](https://polyhaven.com/a/fir_tree_01), textura kůry |
| Meadow | [Aerial Grass Rock](https://polyhaven.com/a/aerial_grass_rock) |
| Stone | [Rocky Terrain 02](https://polyhaven.com/a/rocky_terrain_02) |
| Pebble | [Gravelly Sand](https://polyhaven.com/a/gravelly_sand) |
| Wall | [Concrete Wall 007](https://polyhaven.com/a/concrete_wall_007) |
| Soil | [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) |

Pro nové sestavení z fotografií dej do build/Alpine soubory lake.jpg a Bark.jpg a pro každý z pěti povrchů mapy ve formátu Název_diff.jpg a Název_nor_dx.jpg (1K, DirectX). Bough.py zapíše Bough.png do stejné složky. Při existujících texturách Materials.py načítá přímo jejich uasset. Při novém importu textur se používá příkaz UE `-run=pythonscript -script=<absolutní cesta k Materials.py> -EnablePlugins=PythonScriptPlugin -AllowCommandletRendering -RenderOffscreen -unattended`. Skript přepíše grafy materiálů M_* v Content/Valley.

