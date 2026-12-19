# FluidJenda v61 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Prepad.html s bočním řezem a pohledem shora.

## Postup

1. Rozbal celý archiv například do C:\Dev. Ve složce FluidJenda vedle souboru FluidJendaLab.uproject otevři PowerShell.
2. Pokud máš jedinou standardní instalaci z Epic Games Launcheru, spusť následující příkaz.

```powershell
.\Tools\Start-FluidJenda.ps1 -Play
```

Při více instalacích přidej parametr `-UnrealRoot` s cestou ke složce obsahující adresář Engine. Skript vypíše verzi enginu, sestaví cíl editoru pro Win64, spustí zkoušku bez grafiky a při úspěchu otevře hru. Pokud Windows blokuje spuštění staženého skriptu, můžeš místo něj vytvořit projektové soubory přes nabídku .uproject a zvolit ve Visual Studiu `Development Editor` pro `Win64` (vývojové sestavení editoru pro 64bitová Windows).

3. Při automatické zkoušce očekávej návratový kód 0 a řádek `FluidJendaSmoke PASS` v novém souboru Saved\Logs\Smoke-*.log. Při chybě sestavení zaznamenej první chybu s názvem souboru a verzí UE.
4. V okně spusť klávesou P výpust, klávesou K ulož stav, klávesou F zkus brod, klávesou L načti stav a klávesou G zkus objížďku. Mezerník pozastavuje a obnovuje běh. Klávesou R obnovíš scénu.

Automatická zkouška ověřuje výběr oleje a předání viskozity, povrchového napětí, smáčivosti a kontaktního úhlu do nastavení částic, odmítnutí neplatné hustoty, vodu v Údolí, přetlak 23 544 Pa při hloubce 240 cm, průtok, bilanci a obnovu stavu. Údolí používá vodu. Klávesy K a L v této scéně dál používají původní formát Údolí.

## Co ověřit ve v61

Při automatické zkoušce se krátce připojí samostatná nádrž. Pro bod (115, 210, 700) cm očekáváme základ 712 cm, zvlněnou hladinu 712,075 cm a rychlost vlny ve směru Z 1,5 cm/s. Po uložení, posunu a načtení se musí obnovit stejná výška a revize. Součástí stejného testu je obnovení pěny s pokrytím první buňky 50 % a jednoho vzorku vzduchu. Poté se připojí běžné Údolí. V jeho výchozí konfiguraci používej volbu Base. Volba WithWaves vyžaduje kompatibilní vlny.

Po prvním sestavení ověř v Blueprintu uzly Sample Water Detailed a Sample Water Batch. Zkontroluj shodu výsledku pro stejnou pozici, vrstvu a čas. Při měření v Unreal Insights sleduj události FluidJenda_QueryBase, FluidJenda_QueryBatch, FluidJenda_AdvanceValley, FluidJenda_SaveValley, FluidJenda_LoadValley a FluidJenda_HUD. Pro kontrolu snímku GPU bude potřeba skutečná vykreslovaná scéna.

## Volitelná vizualizace v61

Zdrojový projekt obsahuje třídu `UFluidJendaWhitewaterComponent` a závislost na pluginu Niagara. Údolí dál používá svou původní scénu. Vlastní mapu nádrže, materiál a Niagara System je potřeba připravit v editoru. Tyto binární assety balíček neobsahuje.

1. Přidej komponentu k aktéru pro jednu oblast a přiřaď jí dynamickou instanci materiálu Surface a komponentu Niagara Effects. Po každém potvrzeném kroku na herním vlákně zavolej z C++ `Observe(Area)`. Jednou na zobrazený snímek zavolej `Present(Area, WorldOriginCm)`. Po načtení nebo změně oblasti použij `ClearWhitewater()`.
2. Připoj lineární texturu `FJWhitewater` na UV oblasti, od jihozápadní buňky po severovýchodní. Červená složka je pokrytí, zelená zákal, modrá zesvětlení. Násob intenzitu parametrem `FJWhitewaterEnabled`. Nejprve ověř orientaci jedinou obarvenou buňkou.
3. V Niagaře vytvoř pole Position `User.AirPositions`, `User.SprayPositions` a pole Float `User.AirRadii`, `User.SprayRadii`. Polohy jsou světové, délky v centimetrech. Systém má zobrazit nejvýše jeden vzorek na index a při zkrácení pole přebytečné částice skrýt. Neodesílej z nich události dopadu zpět do simulace.
4. Výchozí společný limit pro jednu komponentu je 1 024 optických vzorků. Nejprve se omezuje tříšť, potom vzduch. Vyzkoušej i limit 3 a 0. Porovnej objem, počet skutečných dopadů, časy CPU a GPU, změnu počtu částic a úklid při zrušení mapy. Při nulovém limitu se výstup vyčistí. V Unreal Insights sleduj také FluidJenda_Whitewater.

Samostatné jádro prošlo testy na Windows s MSVC a na Linuxu s GCC. Sestavení s Unreal Header Tool, spuštění v editoru, funkčnost uzlů a zabalení hry ještě čekají na ověření. Laboratorní nádrže fungují v C++ mimo Chaos.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v61/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v61](https://github.com/JendaNDT/FluidJenda/blob/v61/docs/protokoly/Prepad-v61.md)
