# Nádrž 01 · v69

Po [sestavení projektu](../START.md) spusť v PowerShellu `.\Tools\Play-Tank69.ps1`. Druhou možností je otevřít v editoru `/Game/Tank69/Tank69` a stisknout `Play` (spustit hru). Dvě statické hladiny ukazují výchozí stav před spuštěním. Výchozí mapa a Údolí zůstávají beze změny. Skript `Tools/Tank69.py` je určen pro jednorázovou tvorbu mapy v prázdné složce obsahu.

## Ovládání

Po spuštění se výpočet zastaví v čase 0,31 s s mezerou pod proudem. Simulace míří na čtvrtinovou rychlost, při zatížení může běžet pomaleji. Kroky nepřeskakuje.

| Klávesa | Funkce |
|---|---|
| Mezerník / N | Běh nebo pauza / krok 10 ms |
| G / R | Opakovat od otevření / vrátit uzavřenou nádrž |
| C / PgUp / PgDn | Řez XZ / vybrat jednu ze 12 vrstev hry nebo 24 vrstev nového filmu v ose Y |
| B / F / 3 | Šikmý pohled, čelní pohled nebo pohled shora |
| Šipky / kolečko | Obíhání a přiblížení |
| V / Tab | Přepnout zobrazení vody / panel |
| K / L | Pozastavit a uložit nebo obnovit `Saved/Tank69.fj69` |
| Z | Vypočítat film od času nula. Dalším stiskem záznam ukončíš dřív. |
| J | Otevřít nejnovější film nebo se vrátit do pozastavené živé nádrže |
| P | Snímek `Saved/Tank69View.png` |

## Film bez přepočtu fyziky

Stiskni **Z**. Živý pokus se pozastaví po dokončení rozpracovaného kroku. Na pozadí se od zavřeného stavidla vypočítá samostatný pokus. Vlevo nahoře uvidíš postup. Po uložení se film otevře v čase nula. **Mezerníkem** ho spusť a zastav. Přepínej mezi **F** a **3** nebo si klávesou **C** prohlédni řez. Po návratu přes **J** můžeš pokračovat v původním pokusu.

| Ve filmu | Funkce |
|---|---|
| M / N | Zastavit a posunout se o 10 ms zpět / vpřed. Se stisknutou klávesou Shift o 1 s. |
| Home / End | První / poslední stav |
| G | Přehrát od začátku. V živé nádrži stejná klávesa znovu počítá fyziku. |

Výchozí film trvá 1 s a obsahuje 101 stavů včetně výchozího. Pro pět sekund spusť `.\Tools\Play-Tank69.ps1 -FilmFrames 500` a stiskni **Z**. Volba `-FilmFrames` určuje počet kroků po 10 ms v rozsahu 1 až 6 000. Příkaz `.\Tools\Play-Tank69.ps1 -FilmPlay` otevře nejnovější film rovnou bez výpočtu úvodní ukázky.

Každý film vzniká v novém souboru `Saved/Tank69Films/*.fjfilm`. **Na jednu sekundu počítej s 439 MB**, na minutu přibližně s 26,1 GB. Přehrávač umí číst původní filmy v1 i nové filmy v2. Číslo kroku určuje čas, polohu stavidla a jedinou událost otevření v čase 0,01 s. Kameru si volíš při přehrávání. Když obrazovka nezobrazí každý krok, událost se předá při prvním překročení jejího času. Při čtení se ověřuje délka souboru, pořadí vybraného snímku a jeho kontrolní součet. Při chybě snímku se film zastaví na posledním platném obrazu.

Hra a starší filmy mají síť 40 × 12 × 20 s hranou buňky 7,5 cm. Nový film počítá na síti **80 × 24 × 40 s hranou 3,75 cm**. Výstup ukládá po stejných 10 ms. Vnitřní podkrok filmu trvá nejvýše 5 ms a při rychlém proudění se dále zkracuje. Výpočet může trvat výrazně déle než přehrání. [Porovnat průběhy v grafu](protokoly/Nadrz-srovnani.html).

## Rozsah a meze

Nádrž 3 × 0,9 × 1,5 m obsahuje 891 litrů. CPU počítá prostorovou volnou hladinu v režimu FreeSurface. Stavidlo se otevře skokem o 30 cm při prvním kroku. Průhledná síť spojuje průsečíky podílu vody 0,5. Jde o diagnostiku, drobné kapky mohou být pod prahem. Řez ukazuje výplň buněk, přetlak 0 až 7 kPa a projekci rychlosti do XZ. Osvětlení vody je stylizované. Scéna zatím nemá pěnu, opticky přesný lom ani ozvučení.

Volba settleTraces pouze pro tuto nádrž tlumí rychlost mezi sousedními buňkami s podílem vody do 0,0001 a brání zrychlování zbytkové vrstvy směrem do pevného dna. Hmotu nemaže. Není to validace nárazového tlaku P7. Výchozí volba ostatních scén zůstává vypnutá.

UFluidJendaVolumeComponent poskytuje jednotlivé i dávkové dotazy v souřadnicích UE nad jedním snímkem. Rychlost a tlak vrací v m/s a Pa. IsCurrent ověřuje platnost po resetu. Soubor v1 ukládá krok, pole buněk, plyn, uzávěry a rychlosti stěn buněk s kontrolním součtem. Geometrie, událost otevření a čas jsou dané verzí a krokem. Formát platí pro tuto nádrž na stejném PC, neukládá kameru ani minulá diagnostická maxima.

## Ověření

- UE 5.9 Development, FluidJendaSmoke včetně dvou světů, rozdílných měřítek, záporného posunu, hydrostatiky, směru Z, vzduchu a neplatnosti starého snímku.
- Po zjemnění filmu prošlo 41 testů CTest v sadách Volume, Transport a Projection. TankTests kontroluje i odmítnutí poškozeného a zkráceného souboru bez změny snímku. [Protokol filmu](protokoly/Film-nadrze.md) obsahuje porovnání obou režimů a postup ověření kamer.
- `TankTests.exe 6031 60 -1` je reference. Pro opakování použij páry posledních parametrů `30 0`, `60 19`, `120 31`. Jde o virtuální časování snímků v testu jádra, nikoli benchmark renderování UE. Všechny čtyři běhy dosáhly 60,31 s se shodnými kontrolními součty v sekundových intervalech i na konci, jednou událostí a absolutní odchylkou objemu do 10⁻⁹ m³. Každý bod obnovy byl testován při jednom časování. Kompletní matice D10 a celý B4–B5 nejsou certifikované.
