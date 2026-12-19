# v67 · Tlaková projekce na CPU

**19. 12. 2026 · Windows x64 · D02 a D03 splněny v referenčním režimu**

[Plán](../Plan-3D.md) · [Laboratoř a příkazy](../../Lab/Volume3D/README.md) · [Data D02](v67/D02.csv) · [Data D03](v67/D03.csv) · [Veřejné API](../../Plugins/FluidJenda/Source/FluidJendaCore/Public/FluidJenda/Volume3D.h)

V testu s klidnou vodou vznikl tlak působením gravitace a tlakovou korekcí rychlostí. Vstupem byl **nulový přetlak a nulová rychlost**. Druhá zkouška oddělila složku rychlosti odpovídající tlakovému gradientu od víření, které má zůstat zachované.

## D02 · Klidná voda

Uzavřený box 1 × 1 × 1 m, hladina ve výšce 0,5 m, hustota 1 000 kg/m³, gravitace 9,81 m/s². [ProjectionLab](../../Lab/Volume3D/ProjectionLab.cpp) přebírá z v66 pouze rozměry a materiál. Každý běh zahrnuje 60 s dynamiky. Výpočet postupuje všemi 3 600 nebo 7 200 podkroky. V každém z nich se vyhodnotí také stav u dna ve všech sloupcích pomocí `1,5 p₀ − 0,5 p₁`. Rychlost je shora omezena normou složenou z největších absolutních složek na stěnách jednotlivých os.

| Mřížka | Frekvence | Největší chyba u dna v Pa | Horní mez rychlosti v m/s | Největší Δt × chyba divergence |
|---|---:|---:|---:|---:|
| 20³ | 60 Hz | 1,123 × 10⁻⁶ | 2,376 × 10⁻¹⁰ | 8,99 × 10⁻¹¹ |
| 20³ | 120 Hz | 1,123 × 10⁻⁶ | 1,188 × 10⁻¹⁰ | 2,25 × 10⁻¹¹ |
| 40³ | 60 Hz | 6,539 × 10⁻⁷ | 2,751 × 10⁻¹⁰ | 1,46 × 10⁻¹⁰ |
| 40³ | 120 Hz | 1,254 × 10⁻⁶ | 2,209 × 10⁻¹⁰ | 3,86 × 10⁻¹¹ |
| 80³ | 60 Hz | 4,303 × 10⁻⁷ | 3,982 × 10⁻¹⁰ | 2,13 × 10⁻¹⁰ |
| 80³ | 120 Hz | 2,047 × 10⁻⁶ | 2,219 × 10⁻¹⁰ | 5,49 × 10⁻¹¹ |

Mez pro přetlak je 49,05 Pa (1 % ze 4 905 Pa), pro rychlost 0,001 m/s. Největší chyba tlaku nastala v čase 39,9333 s u 80³ při 120 Hz. Odchylka zásoby od 500 kg byla ve všech bězích 1,14 × 10⁻¹³ kg a během kroku se nezměnila. Pevné okraje mají nulovou průchozí plochu a nulovou normálovou rychlost. Podíl vody je v této etapě pevný. Zachování hmoty při transportu přes stěny bude měřit až D04 ve v68.

## D03 · Buzení, uzavřené dutiny a opakovaná projekce

[ProjectionTests](../../Tests/Core/ProjectionTests.cpp) předepisuje rychlost jako součet tlakového gradientu a diskrétního oběhu 0,03125 m/s. Přepážka v polovině osy X dělí nádrž na dvě nepropojené oblasti s různým tlakovým polem. V každé je přesné řešení s nulovým průměrem tlaku. Gravitace je vypnutá. Testy jsou deterministické bez náhodného generátoru.

| Veličina přes šest kombinací sítě a kroku | Nejhorší výsledek | Mez |
|---|---:|---:|
| Relativní L2 reziduum včetně druhé projekce | 9,77 × 10⁻¹⁰ | 10⁻⁷ |
| Maximum Δt × absolutní chyba divergence | 1,09 × 10⁻¹² | 10⁻⁵ |
| Poměr norem divergence po a před první projekcí, nezávislý odečet ze stěn | 9,66 × 10⁻¹⁰ | 10⁻⁷ |
| Chyba tlaku proti předepsanému řešení | 5,70 × 10⁻⁹ Pa | 10⁻⁵ Pa |
| Odchylka rychlosti od předepsaného oběhu | 7,23 × 10⁻¹³ m/s | 10⁻⁸ m/s |
| Změna rychlosti další projekcí | 7,23 × 10⁻¹³ m/s | 10⁻⁸ m/s |

Poslední čtyři meze jsou dodatečné kontroly v testech. Všechny výsledky jsou zaokrouhlené nahoru. Počet iterací první projekce rostl ze 106 přes 215 na 423. Jde o shodu s diskrétním řešením. Řád konvergence pro pohybující se hladinu z těchto dat nelze odvodit.

## Jak řešič funguje

[PressureProjection](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Volume/Projection.cpp) sestavuje symetrickou tlakovou soustavu z ploch průchozích stěn. Stěna se vzduchem má nulový přetlak ve vzdálenosti poloviny kroku mřížky od středu vody. U pevné přepážky se nepřenáší průtok. V každé uzavřené souvislé oblasti se nejprve ověří bilance zdrojů. Poté se odstraní zaokrouhlovací odchylka průměru pravé strany a zvolí se nulový průměr tlaku.

Řešič používá double a metodu sdružených gradientů s Jacobiho předpodmíněním. Při dalším kroku může využít předchozí tlak jako počáteční odhad. Výchozí limit je 1 600 iterací. Před přijetím se znovu spočítá `‖b − Ap‖₂ / ‖b‖₂`, při nulovém `b` absolutní norma. Další průchod skutečnými rychlostmi nezávisle kontroluje `Δt |D u − s|` v každé aktivní buňce. Výchozí tolerance jsou 10⁻⁹ a 10⁻⁶. Naměřené hodnoty patří poslednímu potvrzenému dynamickému intervalu.

Všechny oblasti sdílejí časy podkroků. Výpočet probíhá v samostatných polích. Pro mřížku 80³ je třeba 49 612 800 B na každý ze dvou stavů a 139 264 000 B na pracovní pole. Při dalších držených snímcích je potřeba započítat i jejich pole. V rámci jednoho intervalu se pracovní pole používají opakovaně. Běhy probíhaly při další zátěži PC, časy v CSV slouží pro orientaci.

## Další ověření a omezení

- Vynucené ukončení po jediné iteraci ve druhé oblasti vrátilo `RetrySmallerDt` s identifikací oblasti, buňky a reziduem. Nepotvrdila se ani první oblast. Původní čas, tlaky, události a počet držených bajtů zůstaly zachované.
- Nulová pravá strana, prázdná nádrž a izolovaná buňka prošly s nulovým reziduem. Ověřen je také plný uzavřený sloupec, jiná gravitace a hustota, dělená plocha stěny, recirkulace, překročení rozpočtu a opakování nepravidelné geometrie.
- Regresní test s hloubkou 0,3 m při rozteči 0,1 m původně selhal. Inicializace boxu nyní rozezná celočíselnou vrstvu v mezích zaokrouhlení double. Test s hloubkou 0,3000001 m i nadále vrací `Unsupported`. Uživatelská maska se při této opravě neupravuje.
- Kladný zdroj zadává průtok a vstupní rychlost. Odběr používá rychlost v buňce. Evidence zahrnuje hmotnost, impuls a kinetickou energii vstupujícího a odcházejícího proudu. V67 dovoluje vyrovnanou recirkulaci v rámci každé vodní oblasti. Při přebytku v uzavřené části je úloha nekompatibilní. Přebytek s volnou hladinou vyžaduje změnu objemu.
- **Hranice v67** jsou pevné stěny a rozhraní na stěnách buněk. Pohyb hladiny, advekce, viskozita a otevření stavidla patří do v68. Při překročení limitu se pokus odmítá a volající může použít kratší krok. Údolí nadále používá dosavadní fyziku. Integrace s UE v tomto kroku ověřuje běh jádra bez grafiky.

## Sestavení a opakování

Základ `b0b991f` s lokálními změnami v65–v67. Windows x64, MSVC 19.52.37032, Windows SDK 10.0.28000.0, CMake s generátorem Visual Studio 18 2026. Výsledky pocházejí z adresáře `build/v67`.

| Zkouška | Výsledek |
|---|---|
| CTest Release a porovnání s inventářem | 274/274, žádný vynechaný test, 152,10 s |
| CTest Debug pro Volume a Projection | 19/19 včetně minutového běhu 20³ |
| MSVC s `/W4 /WX /fsanitize=address` | Všech osm skupin v ProjectionTests prošlo bez hlášení AddressSanitizeru |
| Dvě série D02 a D03 | Všech 12 kombinací scény, sítě a kroku mělo stejné číselné výsledky v exportované přesnosti. Lišila se doba výpočtu. V obou sériích bylo u těchto běhů nula odmítnutí. |
| UE 5.9, Win64 Development | Dvě úspěšná sestavení a spuštění `-game -FluidJendaSmoke -NullRHI -NoSound`. Vždy `FluidJendaVolume67 PASS`, `FluidJendaSmoke PASS`, kód 0. |

Pro zopakování z kořene repozitáře s CMake a Pythonem v PATH lze použít standardní složku ověřovacího skriptu.

```powershell
python Tools/verify.py --inventory --profile-smoke
cmake --build build/preflight --config Debug --target ProjectionTests ProjectionLab VolumeTests VolumeLab
ctest --test-dir build/preflight -C Debug -R 'FluidJenda[.](Volume|Projection)[.]' --output-on-failure
foreach ($n in 20,40,80) {
    foreach ($hz in 60,120) {
        & ./build/preflight/Release/ProjectionLab.exe $n $hz 60
        if ($LASTEXITCODE) { throw "D02 $n $hz" }
    }
}
& ./build/preflight/Release/ProjectionTests.exe Convergence
```

UBT nadále upozorňuje na chybějící deklaraci závislosti Fab na ToolsetRegistry. Při sestavení původního nástroje v Lab/Flooding se objevilo varování C4805. Vícekonfigurační generátor Visual Studio ignoroval proměnnou `CMAKE_BUILD_TYPE`, konfigurace byla vybraná pomocí `--config`.
