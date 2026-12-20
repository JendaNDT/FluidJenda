# FluidJenda · První spuštění

Pro pokračování ve vývoji otevři [stav v68 a nejbližší úkol](docs/Plan-3D.md#navazat-v68). Pokus s tlakem P7 se spouští v [laboratoři](Lab/Volume3D/README.md). Otevření ukázkové nádrže v69 jej nezapíná.

**[Nádrž v69](docs/Nadrz-v69.md)** · [Údolí](docs/Udoli-3D.md) · [Plán po v69](docs/Plan-3D.md#dva-rezimy) · [Čeština pluginu](docs/Cestina-pluginu.md)

**Pokračování s asistentem** · [Společná pravidla](AGENTS.md) · [ChatGPT a Codex](docs/asistenti/ChatGPT-Codex.md) · [Claude Code](docs/asistenti/Claude-Code.md) · [Google Antigravity](docs/asistenti/Google-Antigravity.md) · [Kontrola připojení](docs/asistenti/Pripojeni.md)

## Aktuální projekt v UE 5.9

Pokud už máš sestavený projekt, otevři [návod k nádrži](docs/Nadrz-v69.md). První sestavení na Windows vyžaduje Unreal Engine 5.9 a Visual Studio s nástroji pro vývoj her v C++ a sadou Windows SDK. Ve složce se souborem `FluidJendaLab.uproject` otevři PowerShell. Před sestavením ověř, že v editoru nezůstala neuložená práce ani spuštěná hra využívající tyto knihovny.

```powershell
$ue = '<CESTA_KE_SLOZCE_UE_5.9>'
.\Tools\Start-FluidJenda.ps1 -UnrealRoot $ue
.\Tools\Play-Tank69.ps1 -UnrealRoot $ue
```

Zástupnou hodnotu nahraď cestou ke složce obsahující adresář `Engine`. První skript sestaví editorovou část a spustí základní zkoušku bez grafiky. Další příkaz použij až po úspěchu. V nádrži mezerník spustí vodu a `C` ukáže řez. Pro Údolí použij místo druhého skriptu následující postup. Starší balíčky níže mají vlastní ovládání.

**[Údolí ve 3D pro UE 5.9](docs/Udoli-3D.md)** · Spuštění z tohoto repozitáře, volný let a pozorování vody od hráze až k brodu.

## v64 · Zvuk vody

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk.mp4) · [Stereo WAV](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk.wav) · [Data a podklady pro MetaSounds](https://github.com/JendaNDT/FluidJenda/releases/download/v64/Zvuk-data.zip) · [Výsledky](docs/protokoly/Zvuk-v64.md)

Stáhni Zvuk.html, otevři ho v aktuálním Edge nebo Chromu a stiskni Přehrát. Zkus nejprve **Ponor** a potom **Déšť**. V prvním pokusu uslyšíš změnu barvy pod hladinou, v druhém uvidíš, kolik kapek sdílí jeden zvuk. Celkem sedm pokusů, 56 sekund, bez instalace a připojení k síti.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v64/FluidJenda-UE5-v64.zip) · [Návod pro Windows](docs/Start-UE5-v64.md) · [Opakování testů](Lab/Sound/README.md). V hostitelské hře je připravené ovládání J a H. Sestavení v UE5, poslech přes zařízení a volitelné grafy ještě čekají na ověření.

## v63 · Voda, led a pára

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v63/Teplo.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v63/Teplo.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v63/Teplo.blend) · [Data](https://github.com/JendaNDT/FluidJenda/releases/download/v63/Teplo-data.zip) · [Výsledky](docs/protokoly/Teplo-v63.md)

Stáhni Teplo.html a otevři ho v aktuálním Edge nebo Chromu. Přepínej mezi uzavřenou a otevřenou komorou a porovnej ve stejném čase množství vrácené vody a únik energie. V pokusu **Mráz a obleva** sleduj výšku ledu a volnou hladinu. Přehrávač používá šest minutových pokusů ve dvou časových krocích a funguje offline.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v63/FluidJenda-UE5-v63.zip) · [Návod pro Windows](docs/Start-UE5-v63.md) · [Opakování testů](Lab/Thermal/README.md). Samostatná komora používá čistou vodu při atmosférickém tlaku. Sestavení komponenty a materiál v editoru zbývá ověřit.

## v62 · Voda s olejem a medem

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v62/Smesi.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v62/Smesi.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v62/Smesi.blend) · [Data](https://github.com/JendaNDT/FluidJenda/releases/download/v62/Smesi-data.zip) · [Výsledky](docs/protokoly/Smesi-v62.md)

Stáhni Smesi.html a otevři ho v aktuálním Edge nebo Chromu. Spusť přehrávání od začátku a sleduj, jak olej stoupá nad vodu. U medu porovnej ve stejném čase klid a míchání. Záložka **Optika** ukazuje pruhovanou tyčku v šesti prostředích. Přehrávač funguje offline a používá deset záznamů samostatného jádra.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v62/FluidJenda-UE5-v62.zip) · [Návod pro Windows](docs/Start-UE5-v62.md) · [Opakování testů](Lab/Mixtures/README.md). Směsi jsou laboratorní modely při 20 °C. Skutečné časy oddělení a rozpouštění vyžadují kalibraci. Materiál pro UE5 a ověření v editoru zbývá dokončit.

## v61 · Přepad do tůně

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad.blend) · [Data](https://github.com/JendaNDT/FluidJenda/releases/download/v61/Prepad-data.zip) · [Výsledky](docs/protokoly/Prepad-v61.md)

Stáhni Prepad.html a otevři ho v aktuálním Edge nebo Chromu. Při čase 1 s přepni mezi 10 a 5 mm. Boční řez ukazuje rozpad proudu a stoupající bubliny. Shora uvidíš, kam proud odnáší pěnu. Přes hranu přeteče 90 ml vody. Tříšť můžeš vypnout bez změny bilance.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v61/FluidJenda-UE5-v61.zip) · [Návod pro Windows](docs/Start-UE5-v61.md) · [Reprodukce v C++](Lab/Spillway/README.md). Přepad je samostatný laboratorní pokus. Materiál a efekt Niagara vyžadují dokončení v editoru.

## v60 · Obnova simulace a výkon

**[Stáhnout report pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz.html)** · [Data a uložené stavy](https://github.com/JendaNDT/FluidJenda/releases/download/v60/Provoz-data.zip) · [Výsledky](docs/protokoly/Provoz-v60.md)

Otevři Provoz.html v Edge nebo Chromu. Vyber **U stěny**, přepni měrku na **Vlna u levé stěny** a spusť přehrávání. Plná čára ukazuje souvislý běh, přerušovaná pokračování po načtení. Po celé minutě se obě křivky překrývají. Záložka **Výkon CPU** ukazuje náklady fyziky, dotazů i přípravy hladiny. Report funguje offline bez instalace.

[Zdrojový projekt UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v60/FluidJenda-UE5-v60.zip) · [První sestavení na Windows](docs/Start-UE5-v60.md) · [Opakování testů v C++](Lab/Operations/README.md). Nové dotazy a ukládání jsou ověřené v samostatném jádře. Integrace s Unreal Enginem čeká na první sestavení.

## v59 · Tělesa ve vodě

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v59/Telesa.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v59/Telesa.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v59/Telesa.blend) · [Data](https://github.com/JendaNDT/FluidJenda/releases/download/v59/Telesa-data.zip) · [Výsledky](docs/protokoly/Telesa-v59.md)

Stáhni Telesa.html, otevři ho v aktuálním Edge nebo Chromu a vyber loď. Klikni na Začátek a Přehrát. Po 0,60 s se odpojí tah. Sleduj, jak brázda rozhoupe oranžovou bednu. Pak porovnej pomalejší průjezd nebo se podívej v podélném řezu na pád kamene.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v59/FluidJenda-UE5-v59.zip) · [Návod pro Windows](docs/Start-UE5-v59.md) · [Reprodukce v C++](Lab/Bodies/README.md). Mapa Údolí a samostatná laboratoř jsou oddělené. Napojení těles na Chaos zatím čeká na ověření v UE5.

## v58 · Dopad vody na hladinu

**[Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v58/Dopad.html)** · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v58/Dopad.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v58/Dopad.blend) · [Měření](https://github.com/JendaNDT/FluidJenda/releases/download/v58/Dopad-data.zip) · [Výsledky](docs/protokoly/Dopad-v58.md)

Stáhni Dopad.html a otevři ho v aktuálním Edge nebo Chromu. Vyber deset zásahů, klikni na číslo dopadu a v nabídce vrstev přepni na bilanci. Sleduj vodu ve vzduchu, přírůstek v nádrži a odezvu plováku. Bez instalace UE5.

[Zdrojový projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v58/FluidJenda-UE5-v58.zip) · [Postup pro Windows](docs/Start-UE5-v58.md) · [Automatické testy jádra](https://github.com/JendaNDT/FluidJenda/actions/workflows/core.yml). Projekt v UE otevírá Údolí. Nová nádrž je zatím samostatná [laboratoř C++](Lab/Impact/README.md).

## v57 · Vlnění hladiny

- **Bez UE** stáhni [Vlny.html](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.html) a otevři v aktuálním Edge nebo Chromu. Přesuň měřicí bod kliknutím do mapy nebo vyber jiný čas v grafu. [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.mp4) · [Scény pro Blender a výsledky](docs/protokoly/Vlny-v57.md)
- **Po instalaci UE5** rozbal [projekt v57](https://github.com/JendaNDT/FluidJenda/releases/download/v57/FluidJenda-UE5-v57.zip) a postupuj podle [návodu pro Windows](docs/Start-UE5-v57.md). Údolí zatím používá původní vodní mřížku.

## v56 · Laboratoř kapalin

- **Bez Blenderu a UE** si stáhni [Makro.html](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Makro.html) a otevři v aktuálním Edge nebo Chromu. Přehrávač pracuje offline.
- **S Blenderem 4.3.2** otevři [Kapky](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Kapky.blend), [Přelévání](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Prelevani.blend) nebo [Optiku](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Optika.blend). [Návod, měření a omezení](docs/protokoly/Makro-v56.md)
- **Po instalaci UE5** platí [postup z v55](docs/Start-UE5-v55.md). Změny v56 jsou v laboratoři mimo editor.

## v55 · Kapky na PC

- **Bez UE a Visual Studia** stáhni [Kapky.html](https://github.com/JendaNDT/FluidJenda/releases/download/v55/Kapky.html) a otevři v Edge nebo Chromu. Přepni podložku, porovnej běh se zapnutým a vypnutým napětím nebo přehraj spojení kapek. V záložce Ideální kapka můžeš měnit objem, úhel i napětí. [Výsledky pokusů](docs/protokoly/Kapky-v55.md)
- **Po instalaci UE5 a Visual Studia** rozbal [projekt v55](https://github.com/JendaNDT/FluidJenda/releases/download/v55/FluidJenda-UE5-v55.zip) a spusť [zkoušku Údolí](docs/Start-UE5-v55.md). Předání parametrů kapek ověřuje automatická zkouška, samotné pokusy s kapkami najdeš v přiloženém HTML.

## v54 · Viskozita na PC

- **Bez UE a Visual Studia** stáhni [Viskozita.html](https://github.com/JendaNDT/FluidJenda/releases/download/v54/Viskozita.html) a otevři v Edge nebo Chromu. Přehrávač začíná uprostřed přelévání. Klikni na **Na začátek** a **Přehrát**. Kdykoli přepni viskozitu nebo vyber jiný pokus. [Naměřené hodnoty](docs/protokoly/Viskozita-v54.md)
- **Po instalaci UE5 a Visual Studia** rozbal [projekt v54](https://github.com/JendaNDT/FluidJenda/releases/download/v54/FluidJenda-UE5-v54.zip). Podle [návodu pro Windows](docs/Start-UE5-v54.md) spusť automatickou zkoušku a Údolí. Čtyři pokusy s kapalinami jsou samostatná měření mimo Unreal.

## v53 · Co otevřít na PC

- **Bez UE a Visual Studia** stáhni [Materialy.html](https://github.com/JendaNDT/FluidJenda/releases/download/v53/Materialy.html). Otevři v Edge nebo Chromu, stiskni Přehrát nebo klikni do grafu. Tři nádrže ukazují vliv hustoty na stejnou nádobu. [Popis a omezení](docs/protokoly/Materialy-v53.md)
- **S UE5 a Visual Studiem** rozbal [zdrojový projekt v53](https://github.com/JendaNDT/FluidJenda/releases/download/v53/FluidJenda-UE5-v53.zip) a postupuj podle [návodu pro Windows](docs/Start-UE5-v53.md). Úvodní scéna Údolí používá vodu.

## v52 · Co otevřít na PC

- **Bez Unrealu** stáhni [Tempo.html](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.html) a otevři ho dvojklikem v Edge nebo Chromu. **T** přepne sílu a tlak na spodní stěnu. **1**, **2**, **3** změní dobu jedné cesty. **Z** přepne celý pohyb a detail po návratu. [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.mp4) · [Závěr měření](docs/protokoly/Tempo-v52.md)
- **Na počítači s UE5 a Visual Studiem** rozbal [zdrojový projekt](https://github.com/JendaNDT/FluidJenda/releases/download/v52/FluidJenda-UE5-v52.zip) a postupuj podle [návodu k prvnímu spuštění](docs/Start-UE5-v52.md). Úvodní scéna v enginu je Údolí. Měření bloku běží samostatně mimo engine.

## Vychýlení a návrat bloku na PC

1. Stáhni [Vychyleni.html](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač funguje offline bez Unreal Enginu a Visual Studia. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.mp4) a [graf](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.jpg).
2. Stiskni **Z** pro celý pohyb a **mezerník** pro přehrání. Oranžový blok se nejdřív zvedne, modrý klesne. Zelená kontrola zůstane na místě.
3. Dalším stiskem **Z** přibliž dobu po návratu. **1**, **2** a **3** přepínají mezi výchylkami 0,5, 1 a 2,5 mm. Šipky **↑** a **↓** přepnou původní příjezd, **R** odstup částic.
4. V tabulce porovnej první a poslední interval. Každý sloupec se změnou vychází ze stejné nehybné kontroly. [Výsledky v51](docs/protokoly/Vychyleni-v51.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Vliv přípravy vody na vztlak na PC

1. Stáhni [Priprava.html](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač funguje offline bez Unreal Enginu a Visual Studia. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.mp4) a [graf](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.jpg).
2. **Mezerníkem** spusť oba grafy. Vlevo se příspěvek stěn přepnul na začátku měření, vpravo zůstal od naplnění nádrže stejný. Zelená kontrola při 50 % se v obou grafech shoduje.
3. **Z** upraví měřítko pravého grafu. Dalším stiskem se vrátíš ke společné stupnici. **D** ukáže rozdíl mezi příjezdy shora a zdola. **R** přepne odstup částic.
4. V tabulce je vlevo od šipky původní hodnota, vpravo nová. Interval mění jen tabulku. [Výsledky v50](docs/protokoly/Priprava-v50.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Kalibrace příspěvku stěn na PC

1. Stáhni [Kalibrace.html](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač funguje offline bez Unreal Enginu a Visual Studia. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.mp4) a [graf](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.jpg).
2. **Mezerníkem** spusť přehrávání. Bílá přerušovaná čára značí teoretický vztlak v klidné vodě. Barevné čáry ukazují, jak se mění síla při 40, 50 a 60 % příspěvku stěn k výpočtu hustoty.
3. **D** zobrazí velikost rozdílu mezi příjezdy shora a zdola. **R** přepne odstup částic od bloku. Šipky **←** a **→** posunou čas o jeden krok.
4. V tabulce vyber **50–100 ms**. Při 60 % se průměrná síla blíží teoretickému vztlaku, ale stále výrazně kolísá. [Výsledky v49](docs/protokoly/Kalibrace-v49.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Stěny bloku a hustota vody na PC

1. Stáhni [Steny.html](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač pracuje offline bez Unreal Enginu a Visual Studia. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.mp4) a [graf sil](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.jpg).
2. Vlevo přispívají stěny bloku k výpočtu hustoty, vpravo jsme tento příspěvek vypnuli. Voda dál naráží do bloku v obou kopiích. Porovnej síly s bílou čárou klidového vztlaku.
3. **P** přepne odpuzování dvojic, **G** gravitaci a **R** odstup od bloku. Šipkami nahoru a dolů zvol příjezd shora či zdola. **Mezerník** přehraje fáze výpočtu. [Výsledky v48](docs/protokoly/Steny-v48.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Vliv odpuzování dvojic částic na PC

1. Stáhni [Dvojice.html](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač pracuje offline bez Unreal Enginu a Visual Studia. K dispozici je i [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.mp4) a [graf sil](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.jpg).
2. Vyber **4,8 mm** a **Shora**. V grafu vlevo dole porovnej zelený a oranžový pruh s bílou čárou klidového vztlaku. Stiskni **↓** pro příjezd zdola. Vpravo jsme na jediný krok vypnuli odpuzování částic.
3. **R** přepne odstup částic a **G** gravitaci. **Mezerník** přehraje jednotlivé korekce. Najeď myší na mapu pro porovnání stejného políčka v obou kopiích. [Výsledky v47](docs/protokoly/Dvojice-v47.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Síly na ponořený blok na PC

1. Stáhni [Gravitace.html pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač funguje offline bez Unreal Enginu a Visual Studia. K dispozici je také [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.mp4) a [přehled impulsů](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.jpg).
2. Vyber **Rozdíl**, stiskni **0** a potom **mezerník**. Přehrávač ukáže, jak se liší reakce vody po příjezdu zdola a shora během čtyř korekcí v jediném kroku. Vpravo jsme na tento krok vypnuli gravitaci.
3. Najeď myší na mapu spodní stěny. Modrá označuje slabší kontakt po příjezdu zdola, oranžová silnější. Pod mapami najdeš hodnotu zvoleného políčka pro oba pokusy.
4. Klávesou **R** přepni odstup částic. Tlačítko **Síla** po čtvrté korekci zobrazí průměrnou sílu vody v newtonech. [Výsledky v46](docs/protokoly/Gravitace-v46.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Vliv počáteční rychlosti vody na PC

1. Stáhni [Rychlosti.html pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.html) a otevři ho dvojklikem v Edge nebo Chromu. Přehrávač pracuje offline i bez Unreal Enginu a Visual Studia. K dispozici je také [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.mp4) a [přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.jpg).
2. Zvol **Proudění**, stiskni **U** a procházej snímky šipkou doprava. Původní voda se pohybuje. V kopii jsme její pohyb při uvolnění zastavili a od dalšího kroku se může opět rozproudit. V obou případech zůstává stejná výchozí poloha všech částic.
3. Vyber **Posun** a klávesou **R** zvětši rozdíl v grafu. Oranžová čára teď ukazuje změnu polohy bloku v mikrometrech. Stiskni **2** a **mezerník** pro zpomalenou první sekundu, **1** vrátí celých deset sekund.
4. Přepínej mezi příjezdy shora a zdola a oběma odstupy. Pod grafem můžeš samostatně projít prvních osm impulsů. [Výsledky a omezení v45](docs/protokoly/Rychlosti-v45.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Vliv směru příjezdu na PC

1. Stáhni [Prijezd.html pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.html). Otevři soubor dvojklikem v Edge nebo Chromu. Přehrávač pracuje offline i bez Unreal Enginu a Visual Studia. K dispozici je také [video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.mp4) a [přehled všech posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.jpg).
2. Vyber **Bez vychýlení**, ponech odstup **3,8 mm** a stiskni **mezerník**. Příjezd shora ukazuje levý řez a plná zelená křivka, příjezd zdola pravý řez a přerušovaná oranžová křivka. Oba záznamy mají čas 0 s při uvolnění.
3. Přepínej mezi **Nahoru a zpět** a **Dolů a zpět**. Klávesou **R** odečteš pro každý příjezd zvlášť pohyb bloku bez vychýlení. Kliknutím do grafu nebo tažením myší vybereš čas. **←** a **→** procházejí snímky. **U** skočí k uvolnění.
4. Klávesy **1** až **4** přepínají celý záznam, vychýlení, držení a volný pohyb. Stiskni **5** pro detail první sekundy s desetinovou rychlostí. Pod grafem můžeš samostatně projít všech osm kroků prvního volného snímku. [Výsledky a omezení v44](docs/protokoly/Prijezd-v44.md) · [Příprava Windows pro Unreal Engine](#nový-počítač-s-windows-a-ue-5)

## Návrat do stejné hloubky na PC

1. Stáhni [Navrat.html pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.html). Ve složce Stažené soubory ho otevři dvojklikem v Edge nebo Chromu. Přehrávač má všechna data uvnitř a funguje offline. K dispozici je i [42sekundové video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.mp4) a [přehled výsledků](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.jpg).
2. Vlevo jsou tři řezy pod blokem, vpravo společný graf. Stiskni **2** a **mezerník**. Desetkrát zpomaleně uvidíš vychýlení nahoru a dolů a návrat na stejné místo. Blok vlevo zůstává při přípravě na místě.
3. Klávesou **4** zvol volný pohyb a stiskni **R**. V grafu teď vidíš rozdíly proti kontrole. Přepínej mezi odstupy **4,8 mm** a **3,8 mm**. Kliknutím do grafu nebo tažením myší vybereš čas. V části **Prvních 16,67 ms** můžeš samostatně projít všech osm kroků prvního volného snímku.
4. [Protokol a omezení v43](docs/protokoly/Navrat-v43.md) popisují výpočet mimo Unreal Engine. Pro spuštění samostatné ukázky Údolí v UE použij [postup pro Windows a UE 5](#nový-počítač-s-windows-a-ue-5).

| Klávesa v přehrávači | Činnost |
|---|---|
| Mezerník | Přehrát nebo pozastavit |
| ← / → | O jeden snímek zpět nebo vpřed |
| Shift + ← / → | O sekundu zpět nebo vpřed v rámci vybraného úseku |
| Home / End | Začátek nebo konec úseku |
| 1 / 2 / 3 / 4 | Celý pokus / vychýlení / držení / volný pohyb |
| U / R | Přejít na uvolnění / přepnout rozdíl proti kontrole |

## Tři hmotnosti pod vodou

1. Na telefonu si pusť [video v42](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.mp4) nebo otevři [přehled všech 12 výsledků](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.jpg). Pro ovládání záznamu si stáhni [Hmotnost.html](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.html) a otevři ho v prohlížeči.
2. V přehrávači uvidíš polohu po deseti sekundách. Klepni na **Přehrát**. Každý sloupec ukazuje samostatný pokus. Prostřední blok váží stejně jako voda, kterou vytlačil. Čárkovaná linka označuje výchozí polohu spodní stěny.
3. Zvol **2 s** a přepínej mezi **Shora** a **Zdola**. Sleduj prostřední blok. Potom změň odstup středu částic od bloku ze **4,8 mm** na **3,8 mm**. Vybraný čas se zachová.
4. Klepni na **Síla** a vyber **0–1 s**. V části **Prvních 16,67 ms** si můžeš samostatně projít osm kroků, ze kterých vznikl první snímek. [Výsledky a omezení v42](docs/protokoly/Hmotnost-v42.md)

## Deset sekund pod hladinou

1. Na telefonu si pusť [video v41](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.mp4) nebo otevři [přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.jpg). Pro ovládání měření si stáhni [Klesani.html](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.html) a otevři ho v prohlížeči.
2. Záznam začíná ve **2 s**, kde končila v40. Klepni na **Přehrát**. Horní řez ukazuje příjezd shora, dolní zdola. Přepnutím na **3,8 mm** změníš kontaktní odstup částic od bloku.
3. V grafu vyber **8–10 s**. Přepínej mezi **Posun**, **Rychlost** a **Proudění**. V tabulce **Posun po sekundách** klepni na řádek a uvidíš polohu na konci vybrané sekundy.
4. Klepni na **Síla** a **Odečíst tíhu bloku**. Nad nulou působí výsledná síla vzhůru, pod nulou dolů. Tlačítkem **0 s** se vrať k uvolnění. [Výsledky a omezení v41](docs/protokoly/Klesani-v41.md)

## Vliv hloubky nádrže

1. Na telefonu si pusť [video v40](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.mp4) nebo otevři [přehled posunů](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.jpg). Pro ovládání času si stáhni [Hloubka.html](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.html) a otevři ho v prohlížeči.
2. Vyber **Shora** a **4,8 mm**. Záznam se otevře při uvolnění v čase 5 s. Zvol **Přehrát**. V horním řezu je původní dno, ve spodním je o 30 mm níž. Graf ukazuje, o kolik se blok od uvolnění zvedl nebo klesl.
3. Přepni na **Zdola** nebo **3,8 mm**. Čas zůstane stejný. Pro přímé porovnání všech posunů na jedné stupnici použij závěr videa.
4. Klepni na **Síla** a **Uvolnění**. Porovnej řádky **Zdola** a **Shora** v tabulce. Zde označují síly na stěny bloku. Modrá čára značí klidový vztlak a bílá tíhu bloku. [Výsledky a omezení v40](docs/protokoly/Hloubka-v40.md)

## Dosah od počátku

1. Na telefonu si pusť [video v39](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.mp4) nebo si prohlédni [přehled čtyř pokusů](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.jpg). Pro ovládání času si stáhni [OdPocatku.html](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.html) a otevři ho v prohlížeči.
2. Záznam začíná u **Uvolnění** v čase 5 s. Zvol **Přehrát** a sleduj mezeru pod blokem. Nahoře je původní dosah 9 mm, dole 8 mm.
3. Na konci přepni ze **Shora** na **Zdola** a změň odstup na **3,8 mm**. Graf při přepnutí přizpůsobí měřítko. Posuny ve společném měřítku uvidíš na konci videa.
4. Klepni na **Síla** a **Uvolnění**. Bílá čára značí tíhu bloku, modrá klidový vztlak. Tlačítkem **Příjezd** se vrátíš k začátku pětisekundového držení. [Výsledky a omezení v39](docs/protokoly/OdPocatku-v39.md)

## Dosah odpuzování

1. Na telefonu si pusť [video v38](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.mp4) nebo stáhni [Dosah.html](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.html) a otevři ho v prohlížeči.
2. Vyber odstup **3,8 mm** a příjezd **Zdola**. Klepni na **Start**, pak na **1. krok** a nakonec na **Konec**. U kratšího dosahu je síla vody nejdřív blíž klidovému vztlaku, na konci už je dál.
3. Přepni na **Rozestupy** a **Rychlost**. Oranžové body mají blízkého souseda. Zvol **Shora** a porovnej výsledek ve stejném čase. [Výsledky a omezení v38](docs/protokoly/Dosah-v38.md)

## Co změní zastavení vody?

1. Na telefonu si pusť [zpomalené video v37](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.mp4) nebo stáhni [Restart.html](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.html) a otevři ho v prohlížeči.
2. Klepni na **Start** a pak na **1. krok**. Vlevo vidíš původní pohyb částic, vpravo jejich pohyb po jednorázovém zastavení. Horní řada odpovídá příjezdu bloku shora, dolní zdola.
3. Přepni na **Rychlost** a zvol **Přehrát**. Pak v záložce **Síla** porovnej obě křivky. [Výsledky a omezení v37](docs/protokoly/Restart-v37.md)

## Pět sekund nad dnem

1. Na telefonu si pusť [zpomalené video v36](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.mp4) nebo stáhni [Vydrz.html](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.html) a otevři ho v prohlížeči.
2. V záložce **Síla** porovnej **0,45 s** (původní konec zastávky) s okamžikem **Uvolnění** v čase 5 s. Záložka **Proudění** ukazuje, jak rychle se ještě pohybuje voda pod blokem.
3. Přepni na **Mezera** a stiskni **Přehrát**. Sleduj, co po uvolnění udělají oba bloky. Tlačítka **4,8 mm** a **3,8 mm** mění kontaktní odstup částic při zachování času. [Výsledky a omezení v36](docs/protokoly/Vydrz-v36.md)

## Mezera pod ponořeným blokem

1. Na telefonu si pusť [zpomalené video v35](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.mp4) nebo stáhni [Mezera.html](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.html) a otevři ho v prohlížeči.
2. V přehrávači vyber **Síla**. Záznam začíná v čase 3,0 s. Posuň jezdec na 6,6 s a porovnej sílu při stejné mezeře 17,5 mm. Záložka **Tlak** ukazuje, jak na blok působí voda zdola a shora.
3. Zvol **Uvolnění** a **Přehrát**. Od 8,4 s se blok pohybuje svisle vlastní vahou a působením vody. [Protokol v35](docs/protokoly/Mezera-v35.md) vysvětluje, proč je jeho pomalé klesání podezřelé.

## Zaplavování bez postrčení

1. Na telefonu si pusť [video v34](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.mp4) nebo stáhni [Zaplaveni.html](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.html) a otevři ho v prohlížeči.
2. Záložka **Ponor** začíná v čase **8,1 s**, kde končilo předchozí měření. Klepni na **Přehrát** a sleduj, kdy se obě nádoby dostanou pod přerušovanou čáru odhadu hladiny.
3. Přepni na **Přítok** nebo **Objem** a zvol **Na konec**. [Protokol v34](docs/protokoly/Zaplaveni-v34.md) vysvětluje, proč může celkové množství vody souhlasit i při odchylce síly.

## Vrstvy pod dnem

1. Na telefonu si pusť [video v33](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.mp4) nebo stáhni [Vrstvy.html](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.html) a otevři ho v prohlížeči.
2. V části **Vrstvy** začínáš ve výšce 42,5 mm. Posuvníkem změň výšku a porovnej síly po spuštění a po zvednutí. V části **Čekání** sleduj stejnou výšku dalších 2,4 s.
3. V části **Plnění** vyber **10 mm** a stiskni **Na konec**. Porovnej objem přiteklé vody při odstupu částic 4,8 a 3,8 mm. [Podrobnosti a omezení](docs/protokoly/Vrstvy-v33.md)

## Odpuzování částic

1. Na telefonu si pusť [video v32](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.mp4) nebo stáhni [Odpuzovani.html](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.html) a otevři ho v prohlížeči.
2. V části **756 ml** ponech **Dosah 12 mm** a postrčení **0,80 m/s**. Stiskni **Výsledek**. Žlutá čára označuje pomocný doraz 15 mm nad podlahou.
3. Vyber **Bez postrčení** a potom **12 mm od startu**. Sleduj, jestli se nádoba potopí sama. V části **Vztlak** porovnej spouštění a zvedání. [Podrobnosti a omezení](docs/protokoly/Odpuzovani-v32.md)

## Směr pohybu a vztlak

1. Na telefonu si pusť [video v31](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.mp4) nebo stáhni [Cyklus.html](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.html) a otevři ho v prohlížeči.
2. V části **Impulz** vyber **Náplň 405 ml** a rychlost 0,80 m/s. Stiskni **Výsledek**. Porovnej výšku dna s postrčením a bez něj. Zopakuj pokus se 756 ml a sleduj modré částice z nádrže.
3. V části **Směr** vyber rozteč 15 mm. Ve volbě **Po návratu nádoby** vyzkoušej vynulování rychlostí. V části **Klid** porovnej obě varianty stěny při nehybné nádobě. [Podrobný postup a závěry](docs/protokoly/Cyklus-v31.md)

## Vztlak a voda pod dnem

1. Na telefonu si pusť [video v30](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.mp4) nebo stáhni [Tlak.html](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.html) a otevři ho v prohlížeči.
2. V záložce **Vztlak** porovnej tři sloupce se žlutou značkou pro Archimédův zákon. Změň výšku dna, rozteč částic a příspěvek vnější stěny k hustotě vody. Graf ukazuje sílu během pohybu, sloupce průměr za posledních 0,30 s.
3. V záložce **Mezera** spusť přehrávání. Zeleně uvidíš vodu, která zbývá pod dnem. Zkus mezi sebou přepnout 50 a 100 % na posledním snímku.
4. V záložce **Plnění** sleduj, co se stane při překročení 425 ml. [Protokol v30](docs/protokoly/Tlak-v30.md) shrnuje všech 45 zkoušek a omezení tohoto modelu.

## Potápění a volný pohyb

1. Na telefonu si pusť [video v29](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.mp4). Pro vlastní procházení 32 záznamů stáhni [Plneni.html](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.html) a otevři ho v prohlížeči.
2. V záložce **Srovnání** zvol **Přehrát**. Při cíli 432 ml porovnej polohu okraje v obou výpočtech po třech sekundách. Volba **Výsledek** přeskočí na poslední snímek.
3. V záložce **Plnění** porovnej dávku 424 ml při 20 a 180 ml/s. V grafu můžeš prstem najít okamžik, kdy množství vody uvnitř překročilo 425 ml.
4. V záložce **Pohyb 3D** pusť pád s náplní. Posuvníkem pod výběrem pokusu otoč pohled. Při dalších pokusech porovnej plování a dosednutí na rošt. [Protokol v29](docs/protokoly/Volnost-v29.md) vysvětluje, proč má částicový výpočet zatím příliš malý ponor.

## Náplň a zaplavení

1. Stáhni [Napln.html](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.html) a otevři ho v prohlížeči. Pokud telefon zobrazí jen náhled, otevři [video obou pokusů](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.mp4).
2. V záložce **Ponor** spusť **Pustit nádobu**, pak stiskni **Výsledek**. Porovnej 0, 432 a 864 ml. Žlutý kosočtverec ukazuje společné těžiště nádoby a vody v ní.
3. V záložce **Přelití** zvol 45° nebo 55°. Sleduj původní zelenou náplň a modrou vodu, která přitéká z nádrže.
4. V záložce **Zaplavení** zvol **Výsledek** a porovnej při náplni 432 ml rozteče 15 a 10 mm při 480 Hz. [Protokol v28](docs/protokoly/Napln-v28.md) vysvětluje, proč výpočet zatím neurčuje přesnou hranici zatopení. Ukázka přehrává 21 pokusů bez připojení.

## Plování a odtok

1. Stáhni [Plovani.html](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.html) a otevři ho v prohlížeči. V mobilním náhledu souboru můžeš místo toho použít [video obou pokusů](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.mp4).
2. V záložce **Plování** stiskni **Pustit nádobu**. První přehrání je čtyřikrát zpomalené. Zvol **Výsledek** a přepínej mezi 450 a 950 g. Čárkovaná čára ukazuje rovnovážnou výšku dna nádoby.
3. V záložce **Odtok** zvol **Výsledek** a měň dobu naklánění z 1 na 3 a 6 s. Porovnej rozteče 5 a 10 mm. Všechny pokusy končí 1,60 s po zastavení náklonu.
4. Ukázka přehrává [16 měření](docs/protokoly/Plovani-v27.md) bez připojení. Vlastní pohyb posuvníkem umožňuje režim **Naživo** ve v26 níže.

## Odtok a volné kývání

1. Stáhni [Odtok.html](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.html) a otevři ho v prohlížeči. Pokud telefon zobrazí jen náhled souboru, otevři [video se dvěma nádobami](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.mp4).
2. V záložce **Puštění** stiskni **Pustit nádobu**. Vrať se posuvníkem na 4,00 s a přepínej počáteční náplň. Všechny pokusy začaly kývání ve stejném okamžiku z náklonu 45°.
3. V záložce **Odtok** stiskni **Výsledek**. Porovnej původní a upravený okraj při stejném úhlu. Zelená voda je uvnitř, oranžová na cestě a modrá dole v nádrži.
4. V záložce **Naživo** změň náklon posuvníkem. Pusť nádobu během pohybu, potom ji zachyť. Živý výpočet potřebuje WebAssembly a podle výkonu může běžet pomaleji než skutečný čas. [Protokol v26](docs/protokoly/Odtok-v26.md) vysvětluje, proč v nádobě zůstává víc vody, než odpovídá klidné hladině.

## Nabírání pod úhlem

1. Ve [vydání v25](https://github.com/JendaNDT/FluidJenda/releases/tag/v25) stáhni `Naklon.html` a otevři ho v prohlížeči. Pokud telefon zobrazí jen náhled, použij [video porovnávající svislou a nakloněnou nádobu](https://github.com/JendaNDT/FluidJenda/releases/download/v25/Naklon.mp4).
2. Spusť **Přehrát ponor** a potom zvol **Výsledek**. Přepínej mezi **0°** a **45°**. Zeleně je voda uvnitř. Oranžově jsou vyznačeny částice nad otvorem. Přerušovaná čára ukazuje nejvyšší klidnou hladinu po vytažení.
3. Pro svislou nádobu přepni **Stěny nádoby** na **Pouze kontakt** a zpět na **Kontakt a tlak**. Sleduj změnu množství vody i zatížení. [Protokol v25](docs/protokoly/Naklon-v25.md) popisuje rozdíl mezi počtem částic a silou na stěnách. Ukázka přehrává předpočítané pokusy. Vlastní rychlost ponoření a volné puštění vyzkoušíš níže ve v24.

## Ponor a vztlak

1. Ve [vydání v24](https://github.com/JendaNDT/FluidJenda/releases/tag/v24) stáhni `Ponor.html` a otevři ho v prohlížeči s WebAssembly. Pokud telefon zobrazí jen náhled souboru, otevři [video pokusu](https://github.com/JendaNDT/FluidJenda/releases/download/v24/Ponor.mp4).
2. Nech okraj na **0 mm** a stiskni **Spustit ponor**. Sleduj hladinu vůči přerušované čáře. Na konci zvol **Vylít zpět do nádrže**. V nádrži je po návratu opět 20,48 l.
3. Přepni na **Pustit** a spusť ponor. Po uvolnění úchopu klesne síla ruky na nulu. Klepnutím na graf se můžeš vracet v čase. Zkus také **+50 mm** a **−30 mm**. [Výsledky měření](docs/protokoly/Ponor-v24.md) vysvětlují rozdíl mezi prázdnou a plnou nádobou.

## Přenos mezi nádržemi

Ve [vydání v23](https://github.com/JendaNDT/FluidJenda/releases/tag/v23) stáhni `Prenos.html` a otevři ho v prohlížeči s WebAssembly. Vyber **500 ml**, **120°** a **Nabrat a přenést**. Vpravo se objem zvýší ze 3 500 na 4 000 ml. Pokud se na telefonu ukáže jen náhled souboru, použij `Prenos.mp4`. V [návodu a výsledcích](docs/protokoly/Prenos-v23.md) najdeš také postup pro částečné přelití a srovnání vln ve žlabu.

## Přelévání a potok ve 3D

1. V [balíčku v22](https://github.com/JendaNDT/FluidJenda/releases/tag/v22) vyber `Prelevani.html`. Otevři ho v prohlížeči a zvol **60°**, potom **0°**. Sleduj rozdělení litru vody. Pokud telefon zobrazí jen náhled souboru, vyber `Prelevani.mp4`.
2. V `Potok-3D.html` přepínej v prvním okně výpočet 3D a 2D. Druhé okno ukazuje Blender FLIP. Zkus snímky 18 až 22 u měřicí latě. Na telefonu lze stáhnout také `Potok-3D.mp4`.
3. V Blenderu otevři `FluidJenda-Potok-3D.blend`. Zvol **Render → Render Image**. [Návod s výsledky](docs/protokoly/Castice-v22.md) vysvětluje rozdíly v hladinách. [Návod pro UE](Lab/Blender/IMPORT.md) popisuje přenos geometrie a záznamů, který ještě čeká na zkoušku v editoru.

## Starší ukázky

Pro **Potok v21** otevři [návod k Blenderu a srovnání obou simulací](docs/protokoly/Potok-v21.md). Níže jsou pokyny k Údolí, podjezdu a kolejím z [balíčků v20](https://github.com/JendaNDT/FluidJenda/releases/tag/v20).

## Telefon nebo notebook

V distribučním ZIPu otevři `FluidJenda.html` v prohlížeči s WebAssembly. Pokud prohlížeč telefonu místo spuštění nabízí jen náhled souboru, otevři hostovaný odkaz z konverzace.

| Ukázka | Co vyzkoušet | Koncovka odkazu |
|---|---|---|
| Déšť a podjezd | Přepni přítok ze 180 na 90 l/s. Objem na konci je stejný, špička se liší. | `#podjezd` |
| Koleje v blátě | Ulož 150 l v levé koleji, propoj koleje a znovu načti. | `#koleje` |
| Údolí s průrvou | Porovnej pevný a proměnný krok při odjezdu v 59,1 s. | `#krok` |

V podjezdu a kolejích se ukládají parametry a u podjezdu také čas. Výpočet se při obnově zopakuje. Každá ukázka má vlastní pozici v úložišti prohlížeče. Pokud ho prohlížeč zakáže, uložení vydrží jen do zavření nebo obnovení stránky. Soubor Údolí obsahuje stav buněk a používá dosavadní formát.

## Nový počítač s Windows a UE 5

[Projekt](FluidJendaLab.uproject) používá pro Údolí vestavěnou mapu `/Engine/Maps/Entry` a pro nádrž samostatnou mapu `/Game/Tank69/Tank69`. Aktuální postup pro UE 5.9 je nahoře. Následující pokyny popisují spuštění Údolí z archivu. Na novém počítači ověř sestavení, běh a případné balení zvlášť.

1. Rozbal malý nebo plný ZIP například do `C:\Dev`. Otevři PowerShell v adresáři `FluidJenda`, ve kterém leží soubor `FluidJendaLab.uproject`.
2. Pro jednu standardní instalaci z Epic Games Launcheru spusť následující příkaz. Skript vyhledá UE, vypíše verzi, sestaví cíl editoru a spustí zkoušku hry bez grafiky. Při úspěchu otevře hru v okně.

```powershell
.\Tools\Start-FluidJenda.ps1 -Play
```

Při více instalacích nebo jiném umístění přidej `-UnrealRoot` s cestou ke složce, která obsahuje adresář `Engine`. Sestavení můžeš zahájit také vytvořením projektových souborů z místní nabídky `.uproject` a volbou `Development Editor | Win64` ve Visual Studiu. Jde o vývojové sestavení editoru pro 64bitová Windows.

3. [Skript](Tools/Start-FluidJenda.ps1) kontroluje měrku nádrže 240 cm, odmítnutí nesprávné vrstvy a starého vzorku, průtok, bilanci a krok po obnově. Úspěch vyžaduje návratový kód 0 a řádek `FluidJendaSmoke PASS` v novém souboru `Saved/Logs/Smoke-*.log`. Při chybě sestavení ulož první chybu překladače včetně jména souboru a verze UE. Test ukončí svůj proces, pokud po deseti minutách stále čeká.
4. V okně spusť výpust, zastav, ulož, projeď brodem, znovu načti a projeď objížďkou. Zopakuj v editoru a ve hře zabalené příkazem `.\Tools\Start-FluidJenda.ps1 -Package`. Výstup směřuje do `build/Win64`. Zapiš verzi UE, OS, CPU, GPU, ovladače, časy otevření tras a případné chyby.

| Klávesa | Činnost |
|---|---|
| Mezerník / N | Pauza nebo běh / jeden krok 0,1 s v pauze |
| P / C / B | Výpust na 20 s / zavření výpusti / průrva |
| V | Přepnutí profilu 20 nebo 30 cm mimo jízdu |
| F / G | Jízda brodem nebo po objížďce |
| K / L | Uložení do `Saved/Udoli.fjv` / načtení do pauzy |
| R | Nové Údolí se sítí 50 cm |

## Dotaz v Blueprintu

V běžícím světě hostitele použij **Get Fluid Jenda Subsystem** a **Sample Water**. Pro měrku A zadej pozici (1900, 3200, 0) cm, vrstvu 0, čas z **Get Simulation Seconds** a povolené stáří 0,1 s. Čas se vztahuje k simulaci vody. Každý svět má vlastní zdroj. Po jeho zániku vrací systém neplatný odečet.

Pouze `Wet` a `Dry` jsou platné výsledky. Výšku hladiny používej jen u `Wet`. Výstupy jsou v cm a cm/s, jádro počítá v m a m/s. `Outside`, `Stale` a `Invalid` nesmí otevřít trasu. Samotný plugin neobsahuje Údolí. V jiném projektu poskytne hostitel zdroj implementující `FFluidJendaSource` a připojí ho pomocí `Attach`. Vlastníka zdroje musí po celou dobu držet hostitel.

## Samostatné ověření bez enginu

CMake 3.20+, C++17 a Python 3.10+ postačí pro výpočetní testy. Skript pracuje v `build/preflight`. Na Linuxu lze místo `py -3` použít `python3`.

```powershell
py -3 Tools/verify.py --benchmark
```

Přepínač `--measurements` ověří ze čtyř posledních sad měření v plném ZIPu polohu sítě, referenci, okolí hráze a pevný krok. Přepínač `--web` navíc vyžaduje Python balíčky `ziglang==0.14.1`, `playwright` a Chromium dostupné jako `chromium`. Výsledky viz [protokol v20](docs/protokoly/Laborator-v20.md) a [měření pevného kroku](docs/protokoly/E04-pevny-krok.md).
