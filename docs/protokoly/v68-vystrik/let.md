# v68 · Pohyb výstřiku a zatížení horní stěny

[Výklad a omezení](../Vystrik-v68.md) · [Průběh řezu](let.html)

Krok 1 ms. Výška z od dna v metrech. Vrchol je maximum v řezu do 1,4 s. Rychlosti u a w při stoupání v 0,56 s jsou v m/s. Spodní okraj je nad sloupcem P7 v 1,10 s. Poloha sestupu x je vážená průtokem od 0,9 do 1,2 s. Menší x míří za překážku. Nástup je konec prvního intervalu 10 ms s průměrným tlakem P7 alespoň 86,3 Pa v okně nárazu. Poslední čtyři sloupce jsou impulsy v Pa·s od 0,9 do 1,4 s. Pomlčka označuje chybějící údaj.

| Y | Varianta | Vrchol | u | w | Spodní okraj | x sestupu | Nástup P7 [s] | P5 | P6 | P7 | P8 |
|---:|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| – | Měření | – | – | – | – | – | 1,07 | 96,64 | 81,48 | 92,98 | 47,09 |
| 20 | [Původní](drive/marin-20-1000.csv) | 1,23 | -0,53 | 2,64 | 0,23 | 0,55 | 1,28 | -9,66 | 1,63 | 25,49 | 118,96 |
| 20 | [Odpor](odpor/marin-20-1000.csv) | 0,70 | -0,57 | 2,45 | 0,20 | 0,58 | 1,35 | -4,95 | 15,63 | 45,57 | 153,32 |
| 20 | [Odpor a let](rezy/marin-20-1000.csv) | 0,70 | -0,58 | 2,47 | 0,20 | 0,57 | 1,36 | -4,54 | 27,08 | 41,36 | 133,68 |
| 24 | [Původní](mezisite/drive/marin-24-1000.csv) | 1,23 | -0,52 | 2,66 | 0,23 | 0,55 | 1,38 | -14,39 | 0,00 | 5,70 | 96,20 |
| 24 | [Odpor](mezisite/odpor/marin-24-1000.csv) | 0,89 | -0,56 | 2,44 | 0,23 | 0,57 | 1,28 | 20,06 | 5,96 | 85,35 | 171,88 |
| 24 | [Odpor a let](mezisite/rezy/marin-24-1000.csv) | 0,67 | -0,55 | 2,43 | 0,20 | 0,57 | 1,32 | 23,04 | 14,88 | 79,89 | 168,13 |
| 30 | [Původní](drive/marin-30-1000.csv) | 1,23 | -0,53 | 2,65 | 0,23 | 0,55 | 1,32 | 4,67 | 5,49 | 34,40 | 59,73 |
| 30 | [Odpor](odpor/marin-30-1000.csv) | 0,77 | -0,57 | 2,45 | 0,20 | 0,57 | 1,27 | 16,25 | 9,59 | 92,89 | 179,13 |
| 30 | [Odpor a let](rezy/marin-30-1000.csv) | 0,67 | -0,57 | 2,46 | 0,20 | 0,57 | 1,31 | 31,75 | 15,78 | 90,86 | 169,49 |
| 36 | [Původní](drive/marin-36-1000.csv) | 0,88 | -0,95 | 2,42 | 0,21 | 0,51 | 1,35 | 0,00 | 8,87 | 60,21 | 73,95 |
| 36 | [Odpor](odpor/marin-36-1000.csv) | 1,24 | -0,92 | 2,34 | 0,21 | 0,52 | 1,32 | 0,00 | 32,94 | 100,45 | 104,27 |
| 36 | [Odpor a let](rezy/marin-36-1000.csv) | 0,65 | -0,91 | 2,31 | 0,18 | 0,53 | 1,32 | 0,00 | 28,67 | 98,61 | 108,80 |
| 40 | [Původní](drive/marin-40-1000.csv) | 1,24 | -0,56 | 2,69 | 0,24 | 0,54 | 1,36 | 2,18 | 13,28 | 46,85 | 19,32 |
| 40 | [Odpor](odpor/marin-40-1000.csv) | 0,81 | -0,61 | 2,52 | 0,24 | 0,55 | 1,33 | 6,78 | 55,79 | 104,72 | 72,52 |
| 40 | [Odpor a let](rezy/marin-40-1000.csv) | 0,79 | -0,64 | 2,55 | 0,24 | 0,55 | 1,31 | 7,85 | 66,53 | 123,61 | 91,58 |
