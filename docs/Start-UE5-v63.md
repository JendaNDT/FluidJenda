# FluidJenda v63 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Teplo.html se šesti tepelnými pokusy.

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

## Co ověřit ve v63

Při automatické zkoušce se krátce připojí samostatná nádrž. Pro bod (115, 210, 700) cm očekáváme základ 712 cm, zvlněnou hladinu 712,075 cm a rychlost vlny ve směru Z 1,5 cm/s. Po uložení, posunu a načtení se musí obnovit stejná výška a revize. Součástí stejného testu je obnovení pěny s pokrytím první buňky 50 % a jednoho vzorku vzduchu. Poté se připojí běžné Údolí. V jeho výchozí konfiguraci používej volbu Base. Volba WithWaves vyžaduje kompatibilní vlny.

Po prvním sestavení ověř v Blueprintu uzly Sample Water Detailed a Sample Water Batch. Zkontroluj shodu výsledku pro stejnou pozici, vrstvu a čas. Při měření v Unreal Insights sleduj události FluidJenda_QueryBase, FluidJenda_QueryBatch, FluidJenda_AdvanceValley, FluidJenda_SaveValley, FluidJenda_LoadValley a FluidJenda_HUD. Pro kontrolu snímku GPU bude potřeba skutečná vykreslovaná scéna.

## Tepelná komora v63

Automatická zkouška připraví 100 g ledu při 0 °C. První krok dodá 16 677,5 J, uloží se stav s 50 g ledu, následuje druhý krok a obnova. Po ní musí být průtočný podíl 0,5. Vysoký výkon v této krátké zkoušce slouží pouze k testování.

1. Na samostatného aktéra přidej komponentu Fluid Jenda Thermal. Volitelně přiřaď dynamickou instanci materiálu Surface. Výchozí hra dál používá Údolí. Ukázková mapa komory a materiál pro led v balíčku nejsou.
2. V Blueprintu spusť Reset Chamber s 300 g vody, 60 °C a podílem ledu 0. Volej Step Chamber v pevném kroku 0,05 s, celkem 1 200 kroků. Čas z vykreslování akumuluj. Při chybě zastav smyčku. Heater W a Ambient W nastav na nulu. Zapni Cold Lid. Evaporate zapínej pro prvních 60 kroků z každých 120. S vypnutým Vent očekávej po minutě 19 dopadů. Se zapnutým Vent očekávej 10 dopadů. Pro tuto kontrolu ponech Mist Fraction na nule.
3. Pro pokus s mrazem nastav 100 g, 5 °C a podíl ledu 0. Všechny přepínače ponech vypnuté. Prvních 600 kroků nastav Ambient W na −1 216,5 a Heater W na nulu. Potom na stejnou dobu nastav Ambient W na nulu a Heater W na 1 216,5. Po 30 s zkontroluj −5 °C, 100 g ledu a uzavření průtoku. Po 60 s má být opět 5 °C a volná hladina.
4. Save Chamber vrací bajty samostatné komory. Load Chamber obnoví materiál a nevyšle znovu staré události. On Phase Change hlásí Freeze, Melt, Evaporate, Boil, Condense, Drip a Exhaust. Hmotnosti jsou v gramech a energie v joulech. Události přenosu mohou nastávat každý krok. V64 je bude seskupovat pro zvuk.
5. Materiál přijímá FJTemperatureC, FJOpenFraction, FJIceCm, FJLevelCm, FJCondensateG a FJViscosityPaS. Měřítko vlnek násob průtočným podílem. Kondenzát je na víku, vodní pára samotná je neviditelná. Pro mlhu nastav Mist Fraction na 0,25. FJMistExtinctionPerM udává útlum na metr podle množství kapek v horní zóně. Únosnost ledu nelze odvodit z této komponenty.

Samostatné jádro prošlo testy na Windows s MSVC a na Linuxu s GCC. Sestavení s Unreal Header Tool, spuštění v editoru, funkčnost uzlů a zabalení hry ještě čekají na ověření. Laboratorní nádrže fungují v C++ mimo Chaos.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v63/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v63](https://github.com/JendaNDT/FluidJenda/blob/v63/docs/protokoly/Teplo-v63.md)
