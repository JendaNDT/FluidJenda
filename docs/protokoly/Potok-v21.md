# Potok · zkouška povrchu vody v Blenderu

**[Otevřít vydání v21](https://github.com/JendaNDT/FluidJenda/releases/tag/v21)** · [Stáhnout scénu pro Blender](https://github.com/JendaNDT/FluidJenda/releases/download/v21/FluidJenda-Potok.blend) · [Video do telefonu](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok.mp4) · [Interaktivní měření](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok.html) · [Podklady pro UE](https://github.com/JendaNDT/FluidJenda/releases/download/v21/Potok-UE.zip)

V krátkém korytě leží jeden velký balvan. Zleva přijde vlna, po stranách kámen obteče a proud se za ním opět spojí. Obě scény používají stejnou kameru, reliéf, štěrk, vegetaci, osvětlení i materiál vody. Liší se geometrií vody vypočtenou dvěma metodami.

| FluidJenda · rovnice mělké vody | Blender · Mantaflow FLIP |
|---|---|
| ![Vlna obtékající balvan ve FluidJendě](../media/Potok-FJ.jpg) | ![Stejný záběr z prostorové simulace](../media/Potok-FLIP.jpg) |

*Snímek 18. Všimni si vody vlevo od kamene a polohy hladiny u měřicí latě. Záběry vznikly v Cycles. Štěrk, rostliny, lať i materiály jsou vytvořené procedurálně bez externích knihoven modelů nebo textur.*

## Jak scénu otevřít na Macu

1. Stáhni soubor `FluidJenda-Potok.blend`. Stačí sám o sobě. Ověřená verze Blenderu je 4.3.2 na Linuxu. Na Macu začni v Blenderu 4.3.2 nebo novějším. Soubor nevyžaduje externí textury, spuštění Pythonu ani nový výpočet kapaliny.
2. Otevři scénu v Blenderu. Začíná na snímku 18 v rychlém zobrazení **Solid**, kde je voda neprůhledná. Pro hotový obrázek zvol **Render → Render Image**. Pro pohyb v pracovním náhledu stiskni mezerník. Snímek 1 je začátek, 49 je konec. Při opakování se vlna vrátí na začátek.
3. V horní liště přepínej scény **01 • FluidJenda** a **02 • Blender FLIP**. Mají vlastní časovou osu, proto při ručním srovnání zvol stejné číslo snímku. V obou je hlavní kamera, nízký pohled z boku a půdorys.
4. V první scéně je hladina uložená jako 49 tvarů téže sítě. Ve druhé se přepíná 49 sítí s proměnlivým počtem vrcholů. Tvar vody lze prohlížet i bez původních mezivýsledků simulace. Přesunutí kamene v hotovém souboru výpočet nezopakuje.
5. Při prvním vlastním renderu zůstává nastavený procesor. Na podporovaném Macu lze v nastavení Cycles zvolit Metal a ve scéně přepnout zařízení na GPU. Tuto kombinaci jsme zatím netestovali.

Na telefonu je nejjednodušší otevřít MP4. Přehrává stejných 49 snímků čtyřikrát pomaleji a uvádí stav u latě. V samostatném HTML lze také měnit měřicí bod, klikat do grafu a posouvat snímky. Vyžaduje prohlížeč s JavaScriptem, v pouhém náhledu stažených souborů nemusí fungovat.

## Co jsme měřili

Uzavřená oblast 4 × 2 m má počáteční hladinu 46 cm nalevo od souřadnice x = −0,85 m a 16,5 cm napravo. Voda se po spuštění vyrovnává. Na koncích se může odrážet. Je to krátká izolovaná zkouška vlny, nikoli ustálený průtok v otevřené řece.

| Svislý odečet | FluidJenda | Blender FLIP |
|---|---:|---:|
| Lať ve snímku 1 | 16,50 cm | 17,32 cm |
| Lať ve snímku 18 | 17,02 cm | 18,31 cm |
| První snímek nad 20 cm u latě | 20 | 19 |
| Nejvyšší povrch vedle kamene | 30,79 cm ve snímku 14 | 36,86 cm ve snímku 15 |
| Nejvyšší povrch za kamenem | 29,97 cm ve snímku 32 | 32,73 cm ve snímku 34 |

Jde o výšku vůči společné nule, nikoli o hloubku nade dnem. V každém snímku vyhledáme nejvyšší průsečík se sítí vody v daném místě. Výsledek u FLIP může ovlivnit i oddělená kapka. Snímek 1 označuje u FluidJendy přesně výchozí stav. U FLIP už Blender z částic vytvořil povrch.

- **FluidJenda** používá stejné [jádro](../../Plugins/FluidJenda/Source/FluidJendaCore/Private/Flow.cpp) jako Údolí. [Nová scéna](../../Lab/Blender/Brook.cpp) má 160 × 80 buněk po 2,5 cm. V kontrolním běhu se během dvou sekund objem 1,294877219 m³ od počáteční hodnoty odchýlil nejvýše o 1,03 × 10⁻¹⁴ m³ ve vzorkovaných okamžicích. Tato bilance patří k výpočtu, nikoli k objemu vykreslovací sítě.
- **Mantaflow** používá prostorovou mřížku s 112 dílky na nejdelší straně, částice a dvojnásobné rozlišení pro tvorbu povrchu. Výchozí hranice vody a vstupní reliéf jsou společné. Převod na prostorovou mřížku, vzorkování času a rekonstrukce povrchu se liší. Stejný objem obou modelů ani přesnou časovou shodu tím nezaručujeme. Výsledky FLIP nepředstavují terénní měření.
- **Optika** používá rozhraní s indexem lomu 1,333, barevné pohlcování a jemné nerovnosti normál. Pro snížení šumu se stínové paprsky šíří přímo. Soustředění světla do kaustik na dně, víření sedimentu, pěna a fyzické působení drobných oblázků zde modelované nejsou.

[Odečty obou hladin](potok/levels.csv) · [Bilance FluidJendy](potok/balance.csv) · [Kamery a světla](potok/shot.json) · [Postup pro Unreal](../../Lab/Blender/IMPORT.md) · [Opakování výpočtu](../../Lab/Blender/README.md)

## Co bylo ověřeno a co následuje

Po znovuotevření souboru kontrola porovnala geometrii všech 98 stavů s původními daty, viditelnost správného snímku a sdílení kamery i materiálu. Oba exporty Alembic byly znovu načteny. V každém snímku jsme porovnali počty vrcholů, krajní hodnoty, průměry a druhé momenty souřadnic. GLB se do Blenderu načetl jako osm sítí s 279 384 trojúhelníky. Kompatibilita se samotným Unreal Enginem čeká na zkoušku.

Dalším krokem je na novém počítači ve stejné kameře porovnat živou hladinu FluidJendy se záznamem a proměřit cenu vykreslování. Pro fyzikálně přísnější srovnání obou metod je potřeba nejprve sladit skutečnou počáteční zásobu a ověřit časy na jednoduché vlně bez kamene. Zkouška nezavádí do pluginu prostorový výpočet FLIP.
