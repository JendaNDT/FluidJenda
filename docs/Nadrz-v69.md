# Nádrž 01 · v69

Po [sestavení projektu](../START.md) spusť v PowerShellu `.\Tools\Play-Tank69.ps1`. Druhou možností je otevřít v editoru `/Game/Tank69/Tank69` a stisknout `Play` (spustit hru). Dvě statické hladiny ukazují výchozí stav před spuštěním. Výchozí mapa a Údolí zůstávají beze změny. Skript `Tools/Tank69.py` je určen pro jednorázovou tvorbu mapy v prázdné složce obsahu.

## Ovládání

Po spuštění se výpočet zastaví v čase 0,31 s s mezerou pod proudem. Simulace míří na čtvrtinovou rychlost, při zatížení může běžet pomaleji. Kroky nepřeskakuje.

| Klávesa | Funkce |
|---|---|
| Mezerník / N | Běh nebo pauza / krok 10 ms |
| G / R | Opakovat od otevření / vrátit uzavřenou nádrž |
| C / PgUp / PgDn | Řez XZ / vybrat jednu ze 12 vrstev v ose Y |
| B / F | Šikmý nebo čelní pohled |
| Šipky / kolečko | Obíhání a přiblížení |
| V / Tab | Přepnout zobrazení vody / panel |
| K / L | Pozastavit a uložit nebo obnovit `Saved/Tank69.fj69` |
| P | Snímek `Saved/Tank69View.png` |

## Rozsah a meze

Nádrž 3 × 0,9 × 1,5 m obsahuje 891 litrů. Voxel má hranu 7,5 cm. CPU počítá prostorovou volnou hladinu v režimu FreeSurface. Stavidlo se otevře skokem o 30 cm při prvním kroku. Průhledná síť spojuje průsečíky podílu vody 0,5. Jde o diagnostiku, drobné kapky mohou být pod prahem. Řez ukazuje výplň buněk, přetlak 0 až 7 kPa a projekci rychlosti do XZ. Osvětlení vody je stylizované. Scéna zatím nemá pěnu, opticky přesný lom ani ozvučení.

Volba settleTraces pouze pro tuto nádrž tlumí rychlost mezi sousedními buňkami s podílem vody do 0,0001 a brání zrychlování zbytkové vrstvy směrem do pevného dna. Hmotu nemaže. Není to validace nárazového tlaku P7. Výchozí volba ostatních scén zůstává vypnutá.

UFluidJendaVolumeComponent poskytuje jednotlivé i dávkové dotazy v souřadnicích UE nad jedním snímkem. Rychlost a tlak vrací v m/s a Pa. IsCurrent ověřuje platnost po resetu. Soubor v1 ukládá krok, pole buněk, plyn, uzávěry a rychlosti stěn buněk s kontrolním součtem. Geometrie, událost otevření a čas jsou dané verzí a krokem. Formát platí pro tuto nádrž na stejném PC, neukládá kameru ani minulá diagnostická maxima.

## Ověření

- UE 5.9 Development, FluidJendaSmoke včetně dvou světů, rozdílných měřítek, záporného posunu, hydrostatiky, směru Z, vzduchu a neplatnosti starého snímku.
- 39 testů CTest v sadách Volume, Transport, Projection. TankTests kontroluje i odmítnutí poškozeného a zkráceného souboru bez změny snímku.
- `TankTests.exe 6031 60 -1` je reference. Pro opakování použij páry posledních parametrů `30 0`, `60 19`, `120 31`. Jde o virtuální časování snímků v testu jádra, nikoli benchmark renderování UE. Všechny čtyři běhy dosáhly 60,31 s se shodnými kontrolními součty v sekundových intervalech i na konci, jednou událostí a absolutní odchylkou objemu do 10⁻⁹ m³. Každý bod obnovy byl testován při jednom časování. Kompletní matice D10 a celý B4–B5 nejsou certifikované.
