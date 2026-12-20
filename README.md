# FluidJenda

**[Kde pokračovat ve v68](docs/Plan-3D.md#navazat-v68)** · V laboratorní variantě `--rim` vyhověl impuls P7 v okně nárazu ve všech 28 případech. Celý náraz splnil 24/28 a původní zkouška D05 0/28. Zbývá ověřit, proč se zatížení šíří přes horní plochu v jiném pořadí než v měření. Výchozí simulace v nádrži v69 je beze změny.

[Výsledky a omezení](docs/protokoly/Koruna-v68.md) · [Tabulka P5 až P8](docs/protokoly/v68-koruna/porovnani.csv) · [Interaktivní graf ke stažení](docs/protokoly/v68-koruna/porovnani.html) · [Jak zopakovat testy](Lab/Volume3D/README.md)

## Předchozí pokusy v68

**[v68 · Let vody nad překážkou](docs/protokoly/Vystrik-v68.md)** · [Výška, místo sestupu a tlak](docs/protokoly/v68-vystrik/let.html) · [Čidla P5 až P8](docs/protokoly/v68-vystrik/let.md) · Samostatná zkouška vrhu a dopadu prošla. Při přelití kvádru splnilo mez chyby impulsu P7 šest z deseti hlavních běhů. Tlak nastupuje pozdě a zatížení se soustředí příliš blízko zadní hrany. Obě úpravy zůstávají volitelné. **D05 je stále otevřené.**

**[v68 · Přesné průřezy a dopad kapek](docs/protokoly/Prurezy-v68.md)** · [Porovnání tlaků](docs/protokoly/v68-prurezy/porovnani.md) · [Graf a řez](docs/protokoly/v68-prurezy/marin.html) · Volitelné oříznutí buněk zachovává polohu a objem kvádru. V okně nárazu P7 překročilo všech deset hlavních běhů mez chyby 15 %. Předchozí výsledek na zaokrouhlené překážce se tedy nepotvrdil. D05 zůstává otevřené.

**[v68 · Kapky a vzduchová mezera](docs/protokoly/Rozstrik-v68.md)** · [Graf a řez nad P7](docs/protokoly/v68-rozstrik/marin.html) · Při směrovém zjemnění a zapnuté volbě `--spray` splnilo všech pět původních hrubších běhů mez chyby impulsu 15 %. První zatížení má zpoždění 110–120 ms. Další sítě ukázaly i podhodnocení tlaku. D05 zůstává otevřené.

**[v68 · Rozlišení hrany překážky](docs/protokoly/Hrana-v68.md)** · [Graf zatížení P7](docs/protokoly/v68-hrana/marin.html) · Při příčném kroku 5 cm, podélném a svislém kroku 3,125 cm a časovém kroku do 0,5 ms klesla chyba impulsu P7 z 258 % na 5,2 %. Začátek zatížení zůstává opožděný o 110 ms. Laboratorní volba `--crest` je nepovinná.

**[Nádrž v69](docs/Nadrz-v69.md)** · [Údolí](docs/Udoli-3D.md) · [Plán po v69](docs/Plan-3D.md#dva-rezimy) · [Čeština pluginu](docs/Cestina-pluginu.md)

**Pokračování s asistentem** · [Společná pravidla](AGENTS.md) · [ChatGPT a Codex](docs/asistenti/ChatGPT-Codex.md) · [Claude Code](docs/asistenti/Claude-Code.md) · [Google Antigravity](docs/asistenti/Google-Antigravity.md) · [Kontrola připojení](docs/asistenti/Pripojeni.md)

V aktuální pracovní verzi můžeš otevřít stavidlo, sledovat proud v řezu a obnovit uložený stav. [Začni tady](START.md). Vlastní rozhraní FluidJendy má být celé česky i v anglickém editoru. Část popisků a chyb zatím čeká na překlad. Starší záznamy níže popisují stav při vydání příslušné verze.

**[v68 · Tlakové špičky a čas nárazu](docs/protokoly/Naraz-v68.md)** · [Porovnání s měřením MARIN](docs/protokoly/v68-celo/marin.html) · [Laboratoř](Lab/Volume3D/README.md) · V laboratoři na sítích 2,78 a 2,5 cm klesly špičky P7 o 83–93 %. Impulsy i hladiny splnily meze, náraz na horní plochu je stále opožděný. Nová volba je v jádře výchozím nastavením vypnutá.

**[v67 · Tlaková projekce na CPU](docs/protokoly/Projekce-v67.md)** · [Minuta klidné vody](docs/protokoly/v67/D02.csv) · [Dvě oddělené dutiny](docs/protokoly/v67/D03.csv) · [Spuštění zkoušek](Lab/Volume3D/README.md)

**[v66 · Objemová mřížka a testy](docs/protokoly/Objem-v66.md)** · [Řez nádrží a profil tlaku](docs/protokoly/v66/section.svg) · [Spuštění laboratoře](Lab/Volume3D/README.md)

**[v65 · Opravy fyzikálního jádra a výsledky testů](docs/protokoly/Jadro-v65.md)** · 255 testů, kontrola obnovy a průlet Údolím v UE 5.9 na Windows.

**[Audit fyzikálního jádra v64](docs/protokoly/Audit-jadra-v64.md)** · **[Plán prostorové simulace v65–v76](docs/Plan-3D.md)** · [Ovládání 3D Údolí](docs/Udoli-3D.md)

FluidJenda je vyvíjený doplněk pro Unreal Engine 5. Cílem je společná fyzika vody pro libovolnou hru. Grand Tour Pilsen, rallye a budovatelská strategie slouží jako příklady použití. Samostatné jádro lze sestavit bez Unrealu.

**[Číst dokument na GitHubu](docs/FluidJenda.md)** · **[Otevřít PDF se schématy a grafem](docs/FluidJenda.pdf)** · **[Stáhnout PDF](https://github.com/JendaNDT/FluidJenda/raw/refs/heads/main/docs/FluidJenda.pdf)**

**[Plán vývoje v58 až v64](docs/Plan-v58-v64.md)** · V samostatné laboratoři lze měřit i odezvu těles a brázdu. [První sestavení na Windows](docs/Plan-v58-v64.md#ue) popisuje původní postup pro tyto verze.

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

[Stáhnout přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.html) · [Video](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.mp4) · [Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v57/Vlny.blend) · [Projekt pro UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v57/FluidJenda-UE5-v57.zip) · [Měření a omezení](docs/protokoly/Vlny-v57.md)

Nový modul jádra počítá malé gravitační a kapilární vlny v nádrži se stálou hloubkou. Osm pokusů ukazuje šíření, skládání, odraz, mělčinu, poryv, útlum a odezvu plováku. Proměnlivou hloubku řeší původní Flow. Prošlo 177 testů mimo Unreal.

## v56 · Laboratoř kapalin v Blenderu

[Stáhnout přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v56/Makro.html) · [Scény, videa a data](https://github.com/JendaNDT/FluidJenda/releases/tag/v56) · [Výsledky](docs/protokoly/Makro-v56.md)

Blender Cycles vykresluje pohyb částic z FluidJendy. Porovnej smáčivost tří povrchů, spojení dvou kapek a přelévání vody, oleje a medu. Posuvníkem v části Optika můžeš porovnat světlo pod kapkami. Nezávislá zkouška Blender FLIP neprošla kontrolou objemu sítě.

## v55 · Kapky a povrchové napětí

[Stáhnout přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v55/Kapky.html) · [Projekt pro Windows a UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v55/FluidJenda-UE5-v55.zip) · [První spuštění](docs/Start-UE5-v55.md) · [Výsledky](docs/protokoly/Kapky-v55.md) · [Vydání v55](https://github.com/JendaNDT/FluidJenda/releases/tag/v55)

V částicovém jádře můžeš zapnout povrchové napětí a přilnavost k vodorovné podložce. Dvě blízké kapky se v pokusu spojily při zachování objemu 0,53125 µl. Na třech podložkách odpovídá pořadí rozlití očekávání, odhad úhlu se v základním běhu od cíle liší až o 29,8°. Prošlo všech 170 testů mimo Unreal.

## v54 · Viskozita vody, oleje a medu

[Stáhnout offline přehrávač](https://github.com/JendaNDT/FluidJenda/releases/download/v54/Viskozita.html) · [Projekt pro Windows a UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v54/FluidJenda-UE5-v54.zip) · [První spuštění](docs/Start-UE5-v54.md) · [Výsledky a omezení](docs/protokoly/Viskozita-v54.md) · [Vydání v54](https://github.com/JendaNDT/FluidJenda/releases/tag/v54)

Částicový model nově umí počítat viskozitu a přenos hybnosti u pohyblivých stěn. V přehrávači vyber přelévání, výtok, svah nebo zastavení a přepínej viskozitu ve stejném okamžiku. V každém pokusu je 400 ml jedné kapaliny. Výtok zůstává citlivý na rozlišení. Prošlo všech 165 samostatných testů. Scéna Údolí v Unrealu dál používá původní vodní mřížku.

## v53 · Voda, olej a med

[Porovnat vztlak bez instalace](https://github.com/JendaNDT/FluidJenda/releases/download/v53/Materialy.html) · [Projekt pro Windows a UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v53/FluidJenda-UE5-v53.zip) · [První spuštění](docs/Start-UE5-v53.md) · [Fyzika a rozhraní](docs/protokoly/Materialy-v53.md) · [Vydání v53](https://github.com/JendaNDT/FluidJenda/releases/tag/v53)

Nádoba o hmotnosti 950 g vytlačí litr kapaliny. Ve vodě začne stoupat, v oleji klesat. Hustotu lze nastavit i pro vlastní kapalinu. Každá oblast používá jeden materiál. Viskozita je zatím referenční údaj. Vrstvení oleje a rozpouštění medu ve vodě čekají na implementaci. Všech 159 samostatných testů prošlo. Další krok je sestavení Údolí v Unrealu.

## v52 · Závěr zkoušek vztlaku

[Projekt pro Windows a UE5](https://github.com/JendaNDT/FluidJenda/releases/download/v52/FluidJenda-UE5-v52.zip) · [První spuštění](docs/Start-UE5-v52.md) · [Přehrávač bez UE](https://github.com/JendaNDT/FluidJenda/releases/download/v52/Tempo.html) · [Výsledky](docs/protokoly/Tempo-v52.md) · [Vydání v52](https://github.com/JendaNDT/FluidJenda/releases/tag/v52)

Při čtyřikrát pomalejším pohybu ponořeného bloku stoupl průměrný rozdíl sil po návratu z 0,565 na 1,326 N. Sérii kalibrací uzavíráme s dosavadním nastavením. Přesný neutrální vztlak zůstává omezením prototypu. Další milník je první sestavení a spuštění Údolí v UE5 na Windows.

## v51 · Vychýlení a návrat bloku

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v51/Vychyleni.mp4) · [Výsledky a omezení](docs/protokoly/Vychyleni-v51.md) · [Vydání v51](https://github.com/JendaNDT/FluidJenda/releases/tag/v51)

Ponořený blok jsme posunuli o 2,5 mm nahoru nebo dolů a vrátili ho na stejné místo. Po pěti sekundách se síly mezi opačnými pohyby lišily v průměru o 0,565 N. Přibližně 93 % rozdílu připadalo na spodní stěnu. V přehrávači přepínej výchylky klávesami **1**, **2** a **3**. Zelená čára ukazuje sílu na blok bez pohybu.

## v50 · Vliv přípravy vody na vztlak

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v50/Priprava.mp4) · [Výsledky a omezení](docs/protokoly/Priprava-v50.md) · [Vydání v50](https://github.com/JendaNDT/FluidJenda/releases/tag/v50)

Jak moc záleží na tom, kdy nastavíme příspěvek stěn k hustotě vody? Při 60 % nastavených už před naplněním nádrže kleslo kolísání síly z 3,880 na 0,003 N. Rozdíl mezi příjezdy shora a zdola přesto dosáhl 3,931 N. Přehrávač ukazuje oba pokusy vedle sebe. Stiskni **Z** pro přiblížení nového měření.

## v49 · Kalibrace příspěvku stěn

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v49/Kalibrace.mp4) · [Výsledky a omezení](docs/protokoly/Kalibrace-v49.md) · [Vydání v49](https://github.com/JendaNDT/FluidJenda/releases/tag/v49)

Jak se během prvních 100 ms mění síla vody na ponořený blok? Při 50 % příspěvku stěn k výpočtu hustoty síla nejméně kolísala. Přesto se po příjezdu shora a zdola lišila v průměru o 3,949 N. Všechny výchozí stavy vznikly při 50 %, takže u 40 a 60 % měříme i reakci na změnu nastavení. V přehrávači stiskni **D** pro porovnání příjezdů.

## v48 · Stěny bloku a hustota vody

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v48/Steny.mp4) · [Výsledky a omezení](docs/protokoly/Steny-v48.md) · [Vydání v48](https://github.com/JendaNDT/FluidJenda/releases/tag/v48)

Po vypnutí příspěvku stěn bloku k výpočtu hustoty klesla při běžné gravitaci a zapnutém odpuzování dvojic průměrná síla vody z 18,589 na 8,304 N. Klidový vztlak by byl 19,865 N. Příspěvek stěn proto ponecháváme zapnutý. Průměry zahrnují čtyři výchozí stavy a jediný krok dlouhý 2,083 ms. V přehrávači lze klávesou **P** přepnout odpuzování částic.

## v47 · Vliv odpuzování dvojic částic

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.mp4) · [Výsledky a omezení](docs/protokoly/Dvojice-v47.md) · [Vydání v47](https://github.com/JendaNDT/FluidJenda/releases/tag/v47)

Vypnutí odpuzování na jediný krok zmenšilo rozdíl mezi příjezdy při běžné gravitaci o 6,7 až 7,1 %. Průměrná absolutní odchylka od klidového vztlaku ale vzrostla z 1,975 na 2,304 N. Výchozí nastavení ponecháváme. V přehrávači přepínej příjezd šipkami nahoru a dolů. Bílá čára v grafu ukazuje teoretický vztlak v klidné vodě.

## v46 · Síly na ponořený blok

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v46/Gravitace.mp4) · [Výsledky a omezení](docs/protokoly/Gravitace-v46.md) · [Vydání v46](https://github.com/JendaNDT/FluidJenda/releases/tag/v46)

Po příjezdu zdola působila voda na blok slaběji směrem vzhůru. Při odstupu 4,8 mm byl rozdíl impulsů 8,184 mN·s s gravitací a 6,736 mN·s bez ní. Při odstupu 3,8 mm jsme naměřili 8,276 a 7,111 mN·s. Největší rozdíl je v přímém kontaktu vody se spodní stěnou. Blok jsme drželi pevně, vynulovali rychlosti částic a změnili gravitaci pouze na poslední krok dlouhý 2,083 ms. V přehrávači stiskni **D** pro mapu rozdílů mezi příjezdy.

## v45 · Vliv počáteční rychlosti vody

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v45/Rychlosti.mp4) · [Výsledky a omezení](docs/protokoly/Rychlosti-v45.md) · [Vydání v45](https://github.com/JendaNDT/FluidJenda/releases/tag/v45)

Samotná rychlost vody při uvolnění bloku nevysvětluje rozdíl mezi příjezdy shora a zdola. Po deseti sekundách se jejich konečné polohy i po zásahu lišily o 3,144 mm při odstupu 4,8 mm a o 3,445 mm při odstupu 3,8 mm. V přehrávači stiskni **R** pro detail rozdílu poloh v mikrometrech.

## v44 · Vliv směru příjezdu

[Přehrávač pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.html) · [Video Full HD](https://github.com/JendaNDT/FluidJenda/releases/download/v44/Prijezd.mp4) · [Výsledky a omezení](docs/protokoly/Prijezd-v44.md) · [Vydání v44](https://github.com/JendaNDT/FluidJenda/releases/tag/v44)

Při odstupu částic 3,8 mm se blok bez dalšího vychýlení po příjezdu shora za deset sekund zvedl o 0,306 mm. Po příjezdu zdola o 3,125 mm klesl. Konečné polohy se lišily o 3,431 mm. Přehrávač ukazuje oba příjezdy vedle sebe. Klávesou **R** odečteš od každé dráhy její vlastní kontrolní pokus.

## v43 · Návrat do stejné hloubky

[Interaktivní měření pro Windows](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.html) · [Video na šířku](https://github.com/JendaNDT/FluidJenda/releases/download/v43/Navrat.mp4) · [Výsledky a omezení](docs/protokoly/Navrat-v43.md) · [Vydání v43](https://github.com/JendaNDT/FluidJenda/releases/tag/v43)

V každé trojici začíná neutrální blok ve stejné vodě. Zůstane na místě, nebo se vychýlí o 2,5 mm nahoru či dolů a vrátí se. Pět sekund ho držíme a pak ho uvolníme. Po vychýlení nahoru a návratu vystoupal blok za deset sekund o 0,535 mm. Po vychýlení dolů a návratu o 0,166 mm klesl. Obojí platí pro odstup částic 3,8 mm. Přehrávač pro PC zobrazuje řezy a graf vedle sebe. Klávesou **R** odečteš průběh bez vychýlení.

## v42 · Tři hmotnosti pod vodou

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v42/Hmotnost.html) · [Výsledky a omezení](docs/protokoly/Hmotnost-v42.md) · [Vydání v42](https://github.com/JendaNDT/FluidJenda/releases/tag/v42)

Při odstupu 3,8 mm lehký blok po příjezdu shora vystoupal za deset sekund o 8,13 mm. Po příjezdu zdola skončil o 0,24 mm pod výchozí polohou. Předchozí pohyb tedy ovlivnil i směr výsledného posunu. V přehrávači lze porovnat všechny tři bloky ve stejném čase a projít prvních osm kroků výpočtu.

## v41 · Deset sekund pod hladinou

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v41/Klesani.html) · [Výsledky a omezení](docs/protokoly/Klesani-v41.md) · [Vydání v41](https://github.com/JendaNDT/FluidJenda/releases/tag/v41)

Po deseti sekundách byl blok o 5,62 až 7,95 mm níž než při uvolnění. Nad dnem zůstalo 39,55 až 41,88 mm vody. Při kontaktním odstupu 3,8 mm se kolem času 4,8 s protnuly křivky polohy po příjezdu shora a zdola. V přehrávači lze přiblížit poslední dvě sekundy a zobrazit výslednou sílu po odečtení tíhy.

## v40 · Vliv hloubky nádrže

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v40/Hloubka.html) · [Výsledky a omezení](docs/protokoly/Hloubka-v40.md) · [Vydání v40](https://github.com/JendaNDT/FluidJenda/releases/tag/v40)

Ovlivní pohyb ponořeného bloku vzdálenost ode dna? Při stejném ponoření jsme zvětšili mezeru pod blokem ze 17,5 na 47,5 mm. Po příjezdu shora s kontaktním odstupem 4,8 mm se blok v původní nádrži zvedl o 0,97 mm, v hlubší klesl o 3,72 mm. Přehrávač porovnává posuny od okamžiku uvolnění a síly na obě stěny bloku.

## v39 · Dosah odpuzování od počátku

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v39/OdPocatku.html) · [Výsledky a omezení](docs/protokoly/OdPocatku-v39.md) · [Vydání v39](https://github.com/JendaNDT/FluidJenda/releases/tag/v39)

V osmi výpočtech jsme nechali dosah 9 nebo 8 mm od naplnění až do konce volného pohybu. Po pěti sekundách držení se těžší blok po příjezdu shora zvedl a po příjezdu zdola mírně klesl. Kratší dosah zvětšil rozdíl mezi konečnými polohami při obou kontaktních odstupech.

## v38 · Dosah odpuzování

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v38/Dosah.html) · [Výsledky a omezení](docs/protokoly/Dosah-v38.md) · [Vydání v38](https://github.com/JendaNDT/FluidJenda/releases/tag/v38)

Zkrácení dosahu odpuzování částic z 9 na 8 mm snížilo ve třech ze čtyř pokusů odchylku síly vody od klidového vztlaku. Voda pod blokem se ale po změně pohybovala rychleji. Přehrávač ukazuje vedle sebe obě nastavení včetně vzdáleností mezi částicemi.

## v37 · Co změní zastavení vody?

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v37/Restart.html) · [Výsledky a omezení](docs/protokoly/Restart-v37.md) · [Vydání v37](https://github.com/JendaNDT/FluidJenda/releases/tag/v37)

Po pěti sekundách držení bloku jsme ze čtyř stavů vytvořili vždy dvě kopie se stejnými polohami částic. V jedné jsme jednorázově vynulovali rychlosti vody. Rozdíl sil mezi příjezdy shora a zdola se v celosekundovém průměru změnil o méně než 0,01 N. Další pokusy lze spustit přímo z uložených stavů.

## v36 · Pět sekund nad dnem

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v36/Vydrz.html) · [Výsledky a omezení](docs/protokoly/Vydrz-v36.md) · [Vydání v36](https://github.com/JendaNDT/FluidJenda/releases/tag/v36)

Ve čtyřech pokusech držíme ponořený blok pět sekund ve výšce 17,5 mm a potom jej uvolníme. Vedle síly vody sledujeme rychlost proudění v mezeře a rozložení částic u obou stěn. Přehrávač porovnává příjezd shora a zdola ve stejném čase od zastavení.

## v35 · Co drží blok nad dnem?

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v35/Mezera.html) · [Výsledky a omezení](docs/protokoly/Mezera-v35.md) · [Vydání v35](https://github.com/JendaNDT/FluidJenda/releases/tag/v35)

Uzavřený blok s pevnou hmotností jsme spustili k podlaze, zvedli a uvolnili. Při mezeře 17,5 mm se síla vody po příjezdu z opačných směrů lišila o 6,20 až 6,77 N. Na konci volného pohybu byla síla asi o 3,25 N vyšší než klidový vztlak. Nové měření odděluje tlak zdola a shora a příspěvky kontaktu a hustoty. Nastavení fyziky se nemění.

## v34 · Zaplavování bez postrčení

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v34/Zaplaveni.html) · [Výsledky a omezení](docs/protokoly/Zaplaveni-v34.md) · [Vydání v34](https://github.com/JendaNDT/FluidJenda/releases/tag/v34)

V obou dvacetisekundových bězích klesla nádoba pod odhadovanou hladinu bez postrčení. Při menším kontaktním odstupu překročil obsah jeden litr o 8,32 s dříve. Celkový objem vody souhlasí. Síla vody na plášť v poslední sekundě překračuje klidový odhad přibližně o 6 N. Příčinu dál prověřujeme.

## v33 · Vrstvy pod dnem

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v33/Vrstvy.html) · [Výsledky a omezení](docs/protokoly/Vrstvy-v33.md) · [Vydání v33](https://github.com/JendaNDT/FluidJenda/releases/tag/v33)

V šesti měřeních s celkem 192 zastávkami porovnáváme reakci vody pod nádobou. Ve výšce 42,5 mm klesl rozdíl sil po spuštění a zvednutí z 3,94 na 1,19 N po dalších 2,4 s čekání. Při plnění na jemnější rozteči a s menším odstupem přiteklo bez postrčení 173 ml vody z nádrže. Na konci záznamu nádoba stále klesala. Výchozí nastavení se nemění.

## v32 · Odpuzování částic

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v32/Odpuzovani.html) · [Výsledky a omezení](docs/protokoly/Odpuzovani-v32.md) · [Vydání v32](https://github.com/JendaNDT/FluidJenda/releases/tag/v32)

V pokusu s pevným ponorem snížil kratší dosah odpuzování rozdíl sil po opačném pohybu z 1,304 na 0,260 N. Při plnění od začátku se přetížená nádoba bez postrčení stále nepotopila. Výchozí nastavení zůstává stejné. Přehrávač obsahuje všech 40 pokusů včetně osmi zastavených kvůli shlukování.

## v31 · Směr pohybu a vztlak

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v31/Cyklus.html) · [Výsledky a omezení](docs/protokoly/Cyklus-v31.md) · [Vydání v31](https://github.com/JendaNDT/FluidJenda/releases/tag/v31)

Při stejné výšce dna působila v simulaci na nádobu po spouštění o 0,62 až 2,65 N větší síla než po zvedání. Při náplni 405 ml zůstala nádoba 2,4 s po silném postrčení o 10,03 mm níž než bez něj. Přes okraj nepřešla žádná částice. Série 42 pokusů zkoumá příčinu tohoto rozdílu, fyzika z v30 zůstává beze změny.

## v30 · Vztlak a voda pod dnem

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v30/Tlak.html) · [Výsledky a omezení](docs/protokoly/Tlak-v30.md) · [Vydání v30](https://github.com/JendaNDT/FluidJenda/releases/tag/v30)

Jak silně tlačí voda na nádobu v pevné hloubce? Vyber rozteč částic a zkus tři způsoby výpočtu příspěvku vnější stěny. U držené nádoby klesla průměrná absolutní chyba síly z 1,645 na 0,481 N. V úzké mezeře přesněji odhadl objem vody původní model. Při plnění zůstává nádoba na hladině i přes překročení nosnosti.

## v29 · Potápění a volný pohyb

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.mp4) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v29/Plneni.html) · [Výsledky a omezení](docs/protokoly/Volnost-v29.md) · [Vydání v29](https://github.com/JendaNDT/FluidJenda/releases/tag/v29)

Přidej do plovoucí nádoby 432 ml a porovnej dva výpočty. Ve svislém modelu přeteče dovnitř dalších 648 ml a nádoba dosedne na dno. Částicový model při postupném plnění zatím nadhodnocuje nosnost. V záložce **Pohyb 3D** můžeš otáčet pohled kolem nádoby, která se volně pohybuje a při dopadu vystříkne část vody.

## v28 · Náplň a zaplavení

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.mp4) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v28/Napln.html) · [Výsledky a omezení](docs/protokoly/Napln-v28.md) · [Vydání v28](https://github.com/JendaNDT/FluidJenda/releases/tag/v28)

Pusť na hladinu nádobu s vodou. Zeleně uvidíš původní náplň, modře vodu z nádrže. Při náklonu 45° skončilo za okrajem 60,75 ml původní vody a v nádobě přibylo 6,75 ml okolní vody. Zkus také těžší nádobu a sleduj, kdy se pod hladinu dostane celý okraj. V blízkosti meze zaplavení je výsledek citlivý na rozteč částic.

## v27 · Plování a odtok

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.mp4) · [Interaktivní záznamy](https://github.com/JendaNDT/FluidJenda/releases/download/v27/Plovani.html) · [Výsledky a omezení](docs/protokoly/Plovani-v27.md) · [Vydání v27](https://github.com/JendaNDT/FluidJenda/releases/tag/v27)

Sleduj, jak se po dopadu na hladinu nádoba ponoří a narovná. Voda ovlivňuje její svislý pohyb i otáčení kolem jedné osy. Přepínej hmotnost a porovnej výšku dna s předpovědí podle Archimédova zákona. V samostatném pokusu s odtokem můžeš měnit rychlost náklonu, rozteč částic a způsob tlumení.

## v26 · Odtok a volné kývání

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.mp4) · [Interaktivní pokus](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.html) · [Výsledky a omezení](docs/protokoly/Odtok-v26.md) · [Vydání v26](https://github.com/JendaNDT/FluidJenda/releases/tag/v26)

Nakloň nádobu a pusť ji. Voda se přelévá přes okraj a síly na stěnách mění pohyb nádoby kolem pevné osy. V režimu **Naživo** běží výpočet v prohlížeči. V záznamech můžeš porovnat tři počáteční náplně a různé modely okraje. Při držení na 45° zůstalo po pěti sekundách uvnitř 875 ml oproti původním 920 ml. Geometrická mez je 800 ml.

## v25 · Nabírání pod úhlem

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v25/Naklon.mp4) · [Interaktivní srovnání](https://github.com/JendaNDT/FluidJenda/releases/download/v25/Naklon.html) · [Výsledky včetně chyb](docs/protokoly/Naklon-v25.md) · [Vydání v25](https://github.com/JendaNDT/FluidJenda/releases/tag/v25)

Celou nádrž včetně vody v nádobě tentokrát simulují 3D částice. Přepínej mezi náklony 0°, 15°, 30° a 45° nebo porovnej oba modely stěn ve stejném čase. Záznam ukazuje, kolik vody se zachytí uvnitř, co zůstává nad otvorem a jakou silou voda působí na nádobu. U nakloněné nádoby po vytažení stále zůstává víc vody, než předpovídá geometrie klidné hladiny.

## v24 · Ponor a vztlak

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v24/Ponor.mp4) · [Interaktivní pokus](https://github.com/JendaNDT/FluidJenda/releases/download/v24/Ponor.html) · [Výsledky a omezení](docs/protokoly/Ponor-v24.md) · [Všechny soubory v24](https://github.com/JendaNDT/FluidJenda/releases/tag/v24)

Spusť nádobu k hladině, zkus ji pustit nebo ji vytáhni a vylij zpět. Uvidíš, kdy musíš tlačit dolů a jakou sílu potřebuješ ke zvednutí. V základním pokusu se nabere 972 ml, i když se okraj zastaví už ve výšce původní hladiny. Při ponoření se totiž hladina zvedá. Plnění počítá model přepadu, při vylévání se voda pohybuje jako 3D částice.

## v23 · Nabrat, přenést a vylít

[Interaktivní ukázka](https://github.com/JendaNDT/FluidJenda/releases/download/v23/Prenos.html) · [Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v23/Prenos.mp4) · [Výsledky](docs/protokoly/Prenos-v23.md) · [Sestavení](Lab/Hybrid/README.md)

Přenes 300, 500 nebo 700 ml vody mezi dvěma nádržemi. Plošný výpočet a prostorové částice si předávají objem i vodorovnou hybnost. Záložka **Vlna ve žlabu** porovnává útlum a periodu před úpravou výpočtu u stěn i po ní. Ukázka běží mimo Unreal Engine.

## v22 · Přelévání a první vlastní simulace vody ve 3D

[Vyzkoušet přelévání](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Prelevani.html) · [Přehrát video na telefonu](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Prelevani.mp4) · [Porovnat tři výpočty potoka](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-3D.html) · [Stáhnout scénu pro Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v22/FluidJenda-Potok-3D.blend)

Náklonem nádoby přeliješ až litr vody. Každá z 1 000 částic představuje mililitr. Výpočet běží přímo v prohlížeči. Větší pokus s vlnou kolem kamene je předpočítaný. Na stejném snímku můžeš porovnat plošnou a prostorovou FluidJendu s Blenderem FLIP.

[Výsledky, návod a omezení](docs/protokoly/Castice-v22.md) · [Sestavení z kódu](Lab/Particles/README.md) · [Podklady pro UE](https://github.com/JendaNDT/FluidJenda/releases/download/v22/Potok-UE-3D.zip) · [Všechny soubory v22](https://github.com/JendaNDT/FluidJenda/releases/tag/v22)

[![Vlna vypočtená z 42 474 částic](docs/media/Potok-PBF.jpg)](docs/protokoly/Castice-v22.md)

## v21 · Vlna v potoce

[Scéna pro Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v21/FluidJenda-Potok.blend) · [Zpomalené video](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok.mp4) · [Porovnání v prohlížeči](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok.html) · [GLB a Alembic pro UE](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok-UE.zip)

Jeden balvan, dvě metody výpočtu. V Blenderu přepni mezi scénami **01 • FluidJenda** a **02 • Blender FLIP**. Pro porovnání zvol na obou časových osách snímek 18 a vykresli obrázek. [Návod, měření a omezení](docs/protokoly/Potok-v21.md) · [Sestavení z kódu](Lab/Blender/README.md)

[![Vlna obtéká kámen ve FluidJendě](docs/media/Potok-FJ.jpg)](docs/protokoly/Potok-v21.md)

## v20 · Údolí a webová laboratoř

**[První spuštění na telefonu a PC](START.md)** · **[Co je ověřeno a co zbývá](docs/protokoly/Laborator-v20.md)** · [Projekt UE 5](FluidJendaLab.uproject)

Pod mapou jsou dvě samostatné ukázky. **Déšť a podjezd** (`#podjezd`) porovnává příval, vsak, kapacitu potrubí a vzdutí řeky. **Koleje v blátě** (`#koleje`) ukazují oporu kola, objem vody a propojení obou stop. Obě se počítají v prohlížeči a jejich uložené pozice jsou oddělené od Údolí.

V přehledu **Profily → Spojení → Pevný krok** (`#krok`) přepínej krok vody mezi 2,5 ms a proměnnou délkou. [Všech 61 jízd na třech sítích](docs/protokoly/E04-pevny-krok.md) dopadlo při obou časováních shodně pro danou síť. Mezi sítěmi přetrvávají rozdíly.

## Vyzkoušet Údolí bez Unreal Enginu

Samostatné jádro C++17 počítá rozliv na dvourozměrné mřížce. Webová laboratoř používá stejný výpočet přes WebAssembly. Otevři v distribučním balíčku **FluidJenda.html**, zvol **Otevřít na 20 s** a sleduj brod a objížďku. Kolem 11. sekundy dej pauzu, ulož stav a v záložce **Jízda** vyzkoušej brod. Načti stejný stav a zkus objížďku. Záložka **Brod** mění výšku cesty a ovládá propustek. Ze zdrojů se stránka vytváří pomocí `Lab/build.py`.

Před odjezdem klepni na **Jízda → Předpovědět průjezd · 12 s**. Výpočet na kopii scény zkusí obě trasy pro oba vozy. Ukáže, kde vůz zastaví nebo zda dojede, i hloubku pod nejvíc ponořeným kolem. Po změně hráze, cesty nebo času spusť nový výpočet. [Ověření předpovědi](docs/protokoly/E04-predpoved.md) vysvětluje, proč výsledek závisí na velikosti buňky.

V **Jízda → Porovnat odjezdy na čtyřech sítích** zvol **Průrva**, nízký vůz a **25 a 12,5 cm**. První rozdíl uvidíš při odjezdu v 57,6 s. Rozbal **Hloubky a výkon výpočtu**. [Test celého Údolí na 12,5 cm](docs/protokoly/E04-udoli-125.md) přidal 7 212 jízd a ověřil všech 24 sporných odjezdů z [původního porovnání](docs/protokoly/E04-spolehlivost.md). Na mobilu se 12,5 cm zobrazuje ze záznamu. Úplný přepočet spustíš cílem `CheckRefinement`.

V **Porovnat sítě → Údolí → Objížďka** prozkoumej [měření pod všemi koly po průrvě](docs/protokoly/E04-objizdka.md). Přepni z jedné buňky na interpolaci nebo stejnou plochu 25 × 25 cm. Volba **Stejný okamžik** ukáže obě sítě ve stejné poloze vozu i za místem, kde by běžná jízda skončila.

Na objížďce zvol **Rozlišení dna** a klepni na **59,3 s**. Oba výpočty používají pro vodu buňky 12,5 cm. Při změně dna se liší výsledek pěti jízd. V [protokolu o vlivu dna na celé Údolí](docs/protokoly/E04-dno-udoli.md) najdeš časový průběh vlny a postup ověření měření ze ZIPu.

V **Objížďka → Šíření vlny** se za hrází přehrává stejný přítok se stejnou hybností. Zvol **Stejný krok** a odjezd **57,6 s**. Vůz na síti 25 cm projede, na jemnější zastaví. Rozbal **Průběh vlny na objížďce** a porovnej časy poklesu pod 20 cm. [Pokus se společným přítokem](docs/protokoly/E04-sireni-vlny.md) vysvětluje, proč zůstává sporných 13 z 61 odjezdů.

V **Porovnat sítě → Údolí → Profily** vyber **61,1 s** a **Max. rozdíl**. V okolí objížďky najdeš největší odchylku v zatáčce 54 m od hráze. Klepni na **Objížďka** a porovnej hloubku u kola, v ose koryta i zásobu vody v metrovém úseku. [Měření ústupu vlny](docs/protokoly/E04-profily.md) zahrnuje 92 profilů na obou sítích.

V **Profilech → Posun vstupu** (odkaz s koncovkou `#posun`) porovnej odchylku na vstupu a o metr dál. Klepni na **Most** a rozbal **Průjezdy objížďkou**. [Posun o čtyři metry](docs/protokoly/E04-posun-vstupu.md) změnil výsledek jediného odjezdu v 58,9 s.

V **Porovnat sítě → Údolí → Profily → Přítok** (odkaz s koncovkou `#pritok`) porovnej pevný tok s [výpočtem pomocí vnějších buněk](docs/protokoly/E04-pomocne-bunky.md). Rozbal **Průjezdy objížďkou**, zvol **Hraniční odjezd · 58,4 s** a přepni z 2,5 na 10 ms. Řidší měření pod koly mine krátké překročení limitu 20 cm.

V **Porovnat sítě → Údolí → Profily → Spojení** (odkaz s koncovkou `#spojeni`) uvidíš, kolik vody se mezi sítěmi přeneslo v obou směrech. V **Průjezdech** porovnej odjezdy v 58,9 a 59,0 s. Při druhém z nich zbývá do limitu pouhých 0,03 mm. [Měření na propojených sítích](docs/protokoly/E04-spojeni-siti.md) zahrnuje nádrž, průrvu i odtok z mapy.

Ve **Spojení** zvol **Poloha sítě** (odkaz s koncovkou `#zjemneni`). Přepni mezi **Výkonem** a **Průjezdy**. [Zjemnění od 48 m za hrází](docs/protokoly/E04-poloha-site.md) zkrátilo výpočet o 37,7 %. Při odjezdu v 57,8 s však nová varianta dovolí průjezd a původní vůz zastaví.

Ve **Spojení** vyber **Reference** (odkaz s koncovkou `#reference`). V **Průjezdech** klepni na proužek odjezdů u času **59,0 s**. Obě smíšené sítě pustí auto, na celé jemné síti zastaví. [Srovnání všech 61 jízd](docs/protokoly/E04-reference.md) používá stejné dno a počáteční hladinu i v nádrži.

Ve **Spojení** otevři **Okolí hráze** (odkaz s koncovkou `#hraz`). Při odjezdu v **59,0 s** pustí auto jen síť zjemněná za hrází. Klepni na **Další neshoda** a pak na **Výkon**. [Posun začátku jemné sítě před hráz](docs/protokoly/E04-okoli-hraze.md) odstranil jednu z pěti neshod s referencí a prodloužil výpočet o 7,7 %.

Pod mapou otevři **Porovnat sítě**. Na telefonu si tak prohlédneš předem změřené časy uzavření obou tras, hloubky, průtoky a dobu výpočtu. **Buňka** mění živou simulaci a vrací ji na začátek. Pro mobil zůstává výchozí 1 m, pro vývoj doporučujeme 50 cm a pro kontrolu rozdílů 25 cm.

V přehledu zvol **Brod** a nízký vůz. V čase 44,4 s ukáže každá síť jiný stav brodu. Posuvníkem si projdi příchod i ústup vlny. [Měření ve výřezu koryta](docs/protokoly/E04-brod.md) lze přepočítat přímo v prohlížeči bez změny uložené scény.

V záložce **Vliv dna** porovnej dvě sítě s buňkami 12,5 cm. Jedna přebírá výšky dna z původní sítě 25 cm, druhá je vypočítá znovu. [Výsledky pokusu](docs/protokoly/E04-dno.md) ukazují, proč se při stejném přítoku liší čas otevření brodu.

V **Porovnat sítě → Průjezdy** si vyber čas odjezdu a vůz. Tlačítko **Další rozdíl** najde okamžiky, kdy se sítě liší v tom, zda vůz projede. Klepnutím na řádek zobrazíš hloubku pod každým kolem. [Protokol automatických jízd](docs/protokoly/E04-prujezdy.md) obsahuje postup, jak spustit všech 7 212 jízd příkazem `cmake --build build/core --target CheckDrives` po konfiguraci projektu.

**[Porovnání sítí 1 m, 50 cm a 25 cm](docs/protokoly/E04-site.md)** · **[Ovládání, uložení a měření E04](docs/protokoly/E04.md)** · **[Sestavení a testy E02–E04](docs/protokoly/E02-E04.md)** · [První měrka E01](docs/protokoly/E01.md) · [Zdroj výpočtu](Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp)

## Vývoj pluginu

**[Implementační plán E01–E13](docs/Implementacni-plan.md)** rozepisuje úkoly, jejich závislosti a podmínky převzetí. Začíná [měrkou známé hladiny v E01](docs/Implementacni-plan.md#e01). První hratelnou zkouškou je [volba mezi brodem a objížďkou v E04](docs/Implementacni-plan.md#e04).

Plán zachovává původních 15 testů, rozšiřuje T05 o měření času příchodu vody a přidává sedm scénářů T16–T22. Viz [přehled testů](docs/Implementacni-plan.md#testy) a [srovnání obou metod v Pythonu](docs/Implementacni-plan.md#mereni).

## Kde začít

| Zajímá mě | Kapitoly |
|---|---|
| Princip a první hratelná zkouška | [01–05 · Údolí s hrází a brodem](docs/FluidJenda.md#k01) |
| Jak počítat proudění a hlídat objem | [06–13 · Fyzika vody](docs/FluidJenda.md#k06) |
| Déšť, bahno, koleje, kanalizace a sníh | [14–20 · Počasí a půda](docs/FluidJenda.md#k14) |
| Grand Tour Pilsen a Anglické nábřeží | [21–22 · Reliéf a pilotní lokalita](docs/FluidJenda.md#k21) |
| Rallye a jízda v brodu | [23–24 · Kola, karoserie a průjezdy](docs/FluidJenda.md#k23) |
| Budovatelská strategie | [25 · Hospodaření s vodou](docs/FluidJenda.md#k25) |
| Propojení s Unreal Engine | [26–34 · Grafika, moduly, výkon a ukládání](docs/FluidJenda.md#k26) |
| Jak poznat správný výsledek | [35–38 · Přejímací testy a opakovatelný výpočet](docs/FluidJenda.md#k35) |
| Jak začít s vývojem pomocí AI | [39–43 · Etapy E01–E13 a zadání](docs/FluidJenda.md#k39) |
| Význam pojmů a ověřené podklady | [44–46 · Slovníček a zdroje](docs/FluidJenda.md#k44) |

## Stav projektu

**Návrh 1.0 z 14. prosince 2026** obsahuje 46 kapitol, 13 vývojových etap a 15 přejímacích testů. Součástí dokumentu je provedený jednorozměrný pokus s rozlivem vody a jeho zdrojový kód v Pythonu. Vývoj pluginu v Unreal Engine, ověření herních scén a měření výkonu na cílovém hardwaru teprve následují.

Prvním cílem je malá zkušební mapa, kde otevření hráze změní průjezdnost brodu a každou změnu objemu vody lze vysvětlit.
