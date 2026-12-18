# Laboratoř kapalin v Blenderu · v56

[Stáhnout přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Makro.html) · [Kapky a spojení ve videu](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Kapky.mp4) · [Video přelévání](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Prelevani.mp4) · [Měření a obrázky](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Makro-data.zip)

![Povrch kapky na skle, kovu a vosku](../media/Makro-v56.jpg)

## Jak otevřít scény

Soubory stačí otevřít v Blenderu 4.3.2. V horním seznamu scén vyber pokus. Mezerníkem spustíš časovou osu, F12 vykreslí snímek v Cycles. Všechny sítě jsou uložené uvnitř souboru. Není potřeba povolit skripty ani připojovat externí mezipaměť. Pro plynulé porovnání na pomalejším PC použij video.

- [Kapky.blend](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Kapky.blend) obsahuje tři podložky a dvě volné kapky. Na snímcích 1 až 81 uběhne 38 ms. U spojení přepínej mezi snímky 1, 2 a 3. První souvislý povrch vidíme po 0,475 ms. Přesný okamžik spojení mezi vzorky neznáme.
- [Prelevani.blend](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Prelevani.blend) obsahuje tři pokusy po 61 snímcích za dvě sekundy fyzikálního času. Zkus snímek 43 (1,4 s) a 61 (2 s). Soubor ukazuje samostatné kapaliny. Vzájemné mísení nebo oddělení vody a oleje vyžaduje další model.
- [Optika.blend](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Optika.blend) využívá první snímek volných kapek. V nastavení směrového světla přepni Shadow Caustics a znovu vykresli stejný pohled. Srovnávací snímky v přehrávači ukazují, jak se mění rozložení světla ve stínu. Ostatní zdroje, tvar i kamera zůstávají stejné.

## Měření FluidJendy

U [kapek z v55](Kapky-v55.md) odpovídá šířka stopy očekávanému pořadí. Při cílech 40°, 75° a 115° jsme po 38 ms odhadli 69,8°, 89,3° a 101,0°. Hodnoty pro sklo, kov a vosk představují zvolené příklady povrchů. Úhel v přehrávači pochází z částic, nikoli z vyhlazené sítě. Při spojení zůstává v jádře dohromady 0,53125 µl vody.

Pro [viskozitu z v54](Viskozita-v54.md) se znovu vypočítaly všechny tři souřadnice částic. Naměřené hodnoty CSV i původní souřadnice XZ se přesně shodují se starším během. Nádoba se začíná naklánět po 0,1 s rychlostí 90° za sekundu, nejvýš na 110°. Do spodní oblasti započítáváme částice se středem pod 8 cm.

| Kapalina | První záznam dole | V nádobě po 2 s | Mezi oblastmi | Dole po 2 s |
|---|---:|---:|---:|---:|
| Voda | 1,333 s | 0 ml | 0 ml | 400 ml |
| Olej | 1,300 s | 0 ml | 0 ml | 400 ml |
| Med | 1,767 s | 270 ml | 61 ml | 69 ml |

Rozdíl v prvním přítoku oleje a vody odpovídá jedinému intervalu vzorkování. Obecné pořadí rychlosti proudění z něj určit nelze. Přelévání používá fyzikální viskozitu a předepsaný pohyb nádoby bez kapilárních sil. Jedna částice představuje 1 ml. Vznik malých kapek a trhání proudu silně závisí na tomto rozlišení.

## Od částic k obrazu

Polohy se převádějí na pole hustoty. Po vyhlazení volíme hladinu pro marching cubes tak, aby objem uzavřené sítě odpovídal součtu objemů částic. Geometrii u stěn omezuje tvar nádoby a dna. Počáteční dvě oddělené kapky zpracováváme zvlášť, aby je vyhlazení předčasně nespojilo. U všech 507 sítí jsme kontrolovali uzavřenost hran a objem, u prvních čtyř scén také počet souvislých částí. Největší relativní rozdíl objemu činil 0,0999 %. Jde o kontrolu převodu s cílenou korekcí objemu. Nevypovídá o přesnosti fyzikálního modelu ani o každé jednotlivé kapce ve sprše.

Po opětovném otevření obou souborů jsme prošli všechny časy, ověřili správnou viditelnost a porovnali vrcholy i natočení nádoby se vstupem. Videa používají výběr skutečných snímků, čas v obrazu ukazuje fyzikální čas. V části o spojení podržíme první okamžiky déle. Barvy a indexy lomu 1,333 pro vodu, 1,47 pro olej a 1,49 pro med jsou vizuální nastavení. Náhledy mají nižší počet vzorků a používají odšumění. V Blenderu lze počet vzorků zvýšit.

## Kontrolní běh Blender FLIP

Samostatné ověření vody v pohybující se nádobě **neprošlo**. V prvních pokusech s 8mm stěnou se kapalina objevila mimo nádobu ještě před nakloněním. Další pokus s mezerou mezi výchozí kapalinou a stěnou ukázal únik při malém náklonu. Zkusili jsme proto silnější 21mm stěnu při stejném vnitřním průřezu 10 × 10 cm a 60 buňkách na nejdelší straně oblasti. Výchozí blok 8 × 8 × 6,25 cm má 400 ml.

V prvních 21 snímcích se objem **sítě FLIP** změnil ze 491,7 ml na 143,9 ml během 0,667 s. V tomto úseku ještě nic nedopadlo do spodní oblasti. Porovnání časů přelévání by bylo zavádějící. Bez samostatné bilance částic FLIP nelze rozlišit chybu povrchu od chyby simulace. Data jsou v souboru flip-60.csv. Další kontrolu je vhodné začít s nehybnou nádobou a nezávislým měřením množství kapaliny uvnitř. Do zveřejněných záběrů vstupují pouze polohy z FluidJendy.

[Opakování pokusů](../../Lab/Macro/README.md) · [První sestavení v UE5](../Start-UE5-v55.md)

Tato verze rozšiřuje laboratorní nástroje. Sestavení na Windows, chování materiálů v Unreal Enginu a výkon na novém počítači zbývá ověřit.
