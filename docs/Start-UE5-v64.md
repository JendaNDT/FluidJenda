# FluidJenda v64 · První spuštění na Windows

Tento balíček obsahuje zdrojový projekt FluidJendaLab, plugin FluidJenda a skript pro sestavení a zkoušku Údolí. Počítá s instalací Unreal Engine 5 a Visual Studia s nástroji pro vývoj her v C++ a Windows SDK odpovídajícími verzi enginu. Na počítači bez nich lze otevřít přiložený soubor Zvuk.html se sedmi poslechovými pokusy.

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

## Co ověřit ve v64

Při automatické zkoušce se krátce připojí samostatná nádrž. Pro bod (115, 210, 700) cm očekáváme základ 712 cm, zvlněnou hladinu 712,075 cm a rychlost vlny ve směru Z 1,5 cm/s. Po uložení, posunu a načtení se musí obnovit stejná výška a revize. Součástí stejného testu je obnovení pěny s pokrytím první buňky 50 % a jednoho vzorku vzduchu. Poté se připojí běžné Údolí. V jeho výchozí konfiguraci používej volbu Base. Volba WithWaves vyžaduje kompatibilní vlny.

Po prvním sestavení ověř v Blueprintu uzly Sample Water Detailed a Sample Water Batch. Zkontroluj shodu výsledku pro stejnou pozici, vrstvu a čas. Při měření v Unreal Insights sleduj události FluidJenda_QueryBase, FluidJenda_QueryBatch, FluidJenda_AdvanceValley, FluidJenda_SaveValley, FluidJenda_LoadValley a FluidJenda_HUD. Pro kontrolu snímku GPU bude potřeba skutečná vykreslovaná scéna.

## Zvuk vody v64

1. Automatická zkouška připraví prvních 61 kroků deště v paměti. Při prvním dopadu čeká jeden hlas a 400 stereo vzorků. Výstup na reproduktory vyžaduje spuštěnou hru.
2. V Údolí stiskni J. Každý další stisk spustí další osmivteřinovou ukázku v pořadí déšť, chůze, potok, vodopád, přelévání, ponor a var. H přehrávání ukončí. Pokusy mají vlastní čas i polohu posluchače. Mezerník řídí Údolí samostatně. Při běhu zkontroluj název a čas pod mapou, při chybě zprávu nad mapou.
3. Nech Meta Sound Sources prázdné pro přímé stereo z C++. V editoru i balíčku Development Win64 zkontroluj první kapku po půl sekundě, ticho při zastavení, přechod pod hladinu bez opakovaného přepínání a konec každého pokusu. Active Voices má zůstat do 32 a na konci klesnout na nulu. Sleduj Underwater Mix a Queue Resets. Při nahromadění více než čtvrt sekundy se fronta vyprazdňuje. Jakýkoliv takový výpadek zaznamenej.
4. Pro připojení herního světa v C++ volej ObserveRegion po každém úspěšném kroku na herním vlákně. Používá pozici zvukového posluchače prvního místního ovladače, převod centimetrů na metry a dotaz do mřížky oblasti. Pro více zdrojů nebo jiného posluchače sestav jednu společnou kopii SoundFrame a zavolej Submit. Při načtení nastav bRestored a předej nynější trvající zdroje. Ověř Pause Water Sound, Stop Water Sound, přechod mapy i zakrytí zdroje.
5. Pro volitelnou variantu sestav [dva typy grafu](https://github.com/JendaNDT/FluidJenda/blob/v64/Lab/Sound/README.md) ze [zvukových podkladů](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk-data.zip). Před spuštěním vyplň všech šest položek Meta Sound Sources v pořadí Drop, Foot, Brook, Fall, Pour, Boil. Ponor filtruje stávající zdroje. Assetům vyhraď obsah hostitelského projektu. Ověř jejich zahrnutí do balíčku.
6. Zapiš verzi UE, CPU, zvukové zařízení, vzorkování, velikost vyrovnávací paměti a FPS. Při 30, 60 a 120 FPS sleduj v Insights FluidJenda_WaterSound. Na společné časové ose zaznamenej potvrzení prvního dopadu, předání bloku a první nenulový vzorek ve smyčce výstupu zvukového zařízení. Odečti zvlášť zpoždění zvukové cesty změřené přímým impulzem. Zbytek má být do jednoho kroku (8,33 ms). Bez synchronní reference vykazuj jen časy, které mají společné hodiny.

Samostatné jádro prošlo testy na Windows s MSVC a na Linuxu s GCC. Sestavení s Unreal Header Tool, spuštění v editoru, funkčnost uzlů a zabalení hry ještě čekají na ověření. Laboratorní nádrže fungují v C++ mimo Chaos.

[Podrobný postup a ovládání](https://github.com/JendaNDT/FluidJenda/blob/v64/START.md#nový-počítač-s-windows-a-ue-5) · [Výsledky v64](https://github.com/JendaNDT/FluidJenda/blob/v64/docs/protokoly/Zvuk-v64.md)
