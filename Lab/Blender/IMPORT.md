# Potok · Přenos do Unreal Enginu 5

K otevření v Blenderu stačí soubor `FluidJenda-Potok-3D.blend` z v22 nebo `FluidJenda-Potok.blend` z v21. Tento balíček je pro přenos scény a přehrávání záznamů. Sestavení v Unreal Enginu dosud nebylo ověřeno.

## Koryto

1. Do prázdné mapy importuj `Potok.glb` jako scénu přes **File → Import Into Level** (Soubor → Importovat do úrovně). Očekávej 8 statických sítí. [Postup pro glTF](https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-gltf-files-into-unreal-engine).
2. Zkontroluj měřítko. Fyzikální oblast má 400 × 200 cm. Síť dna spojuje středy krajních buněk, takže její rozměry jsou 397,5 × 197,5 cm. Na lati je dílek 1 cm. Číslice jsou decimetry.
3. V Blenderu míří osa Z nahoru a vlna postupuje ve směru +X. Vodočet stojí u vzdálenějšího břehu za kamenem. Zkontroluj orientaci po převodu souřadnic. Nula vodočtu je ve výšce 0 m, nemusí odpovídat dnu.
4. Výpočetní povrch je první síť se jménem začínajícím `Dno`. Obsahuje i středový balvan. Ostatní sítě tvoří vizuální detaily a lať. Pro fyziku vody je vynech. GLB zachovává geometrii a základní barvy. Procedurální materiály a světlo z Cycles zůstávají v souboru Blenderu.

## Pohyb vody

1. Zapni **Alembic Importer** (načtení souborů Alembic) a **Geometry Cache** (přehrávání uložené geometrie v čase), pokud ještě nejsou zapnuté. Dle verze editoru může být potřeba restart.
2. Importuj zvlášť `Voda-FJ.abc` a `Voda-FLIP.abc` jako **Geometry Cache**. Ve v22 stejně přidej i `Voda-PBF.abc` s částicovou simulací FluidJendy. Každý záznam obsahuje 49 snímků při 24 snímcích za sekundu. U FLIP i PBF se mění počet vrcholů. Vyzkoušej přepočítání normál a vyhlazení v importéru. [Postup pro Alembic](https://dev.epicgames.com/documentation/en-us/unreal-engine/alembic-file-importer-in-unreal-engine).
3. Zobraz vždy jen jednu hladinu. Ponech společný počátek a ověř převod metrů na centimetry i osu nahoru. Rozsah hladiny FJ v půdorysu má souhlasit s výpočetní sítí dna. Pokud převodník již jednotky převedl, další násobení stovkou by bylo chybné.
4. Začni s jednoduchým neprůhledným kontrolním materiálem. Na snímku 18 zkontroluj polohu čela vlny u balvanu. Teprve pak nastav lom a odraz světla. Záznam při hraní sám nereaguje na vstup. Pro interakci bude potřeba napojit výstup živého výpočtu.
5. Soubor `shot.json` uvádí transformace kamer a světel v Blenderu, parametry objektivů a expozici. Matice mají řádky zapsané po sobě a transformují lokální bod do světa. Hlavní kamera má ohnisko 58 mm a snímač široký 36 mm. Mezi enginy se liší osy kamery i jednotky světla.

## Měření

- Ve v22 označuje `FJ` původní 2D výpočet, `FLIP` Blender a `PBF` nový 3D výpočet. Varianty `PBF20i4` a `PBF32i4` mají pouze měření v CSV.
- `balance.csv` zachycuje celkový objem 2D výpočtu FluidJendy a výšku ve vybraných buňkách.
- `levels.csv` zachycuje výšku povrchu jednotlivých modelů v metrech nad nulou měřítka. Svislý paprsek shora odečte první zásah do vodní sítě. Trojúhelníky mezi vzorky výšku interpolují. Výsledky tak mohou být odlišné od hodnot v centrech buněk.
- Měrky mají souřadnice v metrech v původním prostoru Blenderu. Před kamenem `(-0.5, 0)`, vedle kamene `(0, -0.4)`, za kamenem `(0.675, 0)` a u latě `(0.59, 0.43)`.
