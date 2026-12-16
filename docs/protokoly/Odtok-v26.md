# Odtok a volné kývání nádoby · v26

[Video pro telefon](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.mp4) · [Interaktivní pokus](https://github.com/JendaNDT/FluidJenda/releases/download/v26/Odtok.html) · [Souhrn měření](odtok/summary.csv) · [Reprodukce v C++ a WebAssembly](../../Lab/Spill/README.md)

Když jsme nádobu s počáteční náplní 1 100 ml naklonili na 45° a drželi ji, po pěti sekundách v ní zůstalo **875 ml**. Původní kontakt zadržel 920 ml. Klidná hladina po spodní okraj odpovídá 800 ml. Rozdíl oproti této mezi se zmenšil ze 120 na 75 ml, tedy o 37,5 %. V samostatném pokusu jsme úchop pustili a nechali nádobu kývat. Po 0,40 s byla prázdná nádoba stále nakloněná o 29,8°, zatímco nádoba s nejvyšší počáteční náplní už byla jen 4,6° od svislice.

Jde o výsledky samostatného částicového modelu. Skutečná nádoba ani výkon v Unreal Enginu se dosud neměřily.

## Co jsme změnili na okraji

V původním výpočtu se střed částice musel nad horní hranou zvednout ještě o kontaktní poloměr. Při rozteči 10 mm vznikl práh vysoký dalších 4,8 mm. Porovnali jsme tři volby v `OpenVessel`.

| Okraj | Pohyb středu částice | Příspěvek stěny k hustotě |
| --- | --- | --- |
| `Sphere` | Původní zaoblení do výšky 0,48 rozteče nad okraj | Původní |
| `Flush` | Vrchol zaoblení leží v rovině otvoru | Původní |
| `FlushPressure` | Stejný jako u `Flush` | U okraje posunutý dolů o 0,48 rozteče |

Pro závěs jsme zvolili `Flush`, abychom oddělili změnu kontaktu od změny tlaku. Samostatná třída `OpenVessel` zachovává jako výchozí původní režim. Geometrie dutiny a mez klidné hladiny jsou shodné pro všechny tři varianty. Žádné částice neodebíráme ani nepřemisťujeme podle očekávaného objemu.

## Průběh zkoušky

- Nádoba má uvnitř 100 × 100 × 130 mm, stěny i dno jsou silné 8 mm. Prázdná váží 180 g. Osa Y je 60 mm pod středem otvoru a 270 mm nad dnem nádrže. Výpočetní prostor má rozměry 600 × 240 × 500 mm.
- Nádrž začíná prázdná, voda už je v nádobě. Zkouška izoluje vylévání od předchozího nabírání ve [v25](Naklon-v25.md). Rozdíl mezi verzemi proto vyhodnocujeme ze dvou běhů se shodným počátečním stavem v této sérii.
- Do 0,40 s je nádoba svislá. Další 3 s se otáčí podle křivky `u²(3 − 2u)`, kde `u` je podíl uplynulého času otáčení. Od 3,40 s zůstává v cílové poloze. Řízený pokus končí v 5 s, prodloužený v 8 s. V pokusu s puštěním od 3,60 s úhel počítá závěs až do 7 s.
- Při rozteči 10 mm představuje částice 1 ml. Při 5 mm představuje 0,125 ml a 1 100 ml tvoří 8 800 částic. Nejdelší krok je 1/480 nebo 1/960 s. Při odmítnutí kroku se časový úsek půlí. CSV ukládá 60 vzorků za sekundu.
- Střed v dutině pod rovinou otvoru počítáme do náplně. Dole je vše v nejnižších 50 mm nádrže. Zbytek je na cestě včetně částic právě nad okrajem. Řez v obrázku je široký 30 mm, objemy se měří v celém prostoru.

## Kolik zůstalo v nádobě

Výchozí náplň 1 100 ml, rozteč 10 mm, frekvence 480 Hz. Měřeno v čase 5 s od začátku pokusu, tedy 1,60 s po dokončení náklonu.

| Náklon | Klidná mez | Původní okraj | Upravený okraj | Na cestě po úpravě | Dole po úpravě |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 30° | 1 011,33 ml | 1 095 ml | 1 063 ml | 0 ml | 37 ml |
| 45° | 800 ml | 920 ml | 875 ml | 1 ml | 224 ml |
| 60° | 487,86 ml | 619 ml | 589 ml | 5 ml | 506 ml |

Při 45° dává dodatečná úprava tlaku 871 ml. Vliv samotné úpravy kontaktu je v tomto běhu 45 ml, dodatečného posunu tlaku 4 ml. První střed částice překročil vnější obrys nádoby při 33,87° s původním okrajem a při 27,52° s upraveným. První dotyk dna nastal ve 2,646 a 2,351 s. Při nekonečně pomalém pohybu by hladina dosáhla vnitřní hrany už při arctan(0,4) ≈ 21,80°. Dosažení vnitřní hrany a přelet přes vnější obrys jsou dvě různé události.

### Citlivost na rozteč, časový krok a dobu odtoku

| Náklon 45° | Čas | Původní okraj | Upravený okraj | Rozdíl po úpravě proti 800 ml |
| --- | ---: | ---: | ---: | ---: |
| 10 mm, 480 Hz | 5 s | 920 ml | 875 ml | +75 ml |
| 10 mm, 960 Hz | 5 s | 928 ml | 886 ml | +86 ml |
| 5 mm, 960 Hz | 5 s | 885,25 ml | 868,50 ml | +68,50 ml |
| 10 mm, 480 Hz | 8 s | 910 ml | 874 ml | +74 ml |
| 5 mm, 960 Hz | 8 s | neměřeno | 853,75 ml | +53,75 ml |

Při stejné frekvenci 960 Hz pomohla poloviční rozteč upravenému modelu o 17,5 ml. Jemnější časový krok sám výsledek při 10 mm zhoršil o 11 ml. Ani po delším čekání rozdíl nezmizel. Tyto běhy zatím neprokazují konvergenci ani shodu s reálnou vodou. Geometrická mez předpokládá ustálenou rovnou hladinu bez menisku.

## Co se děje po puštění

`HingedVessel` používá těžiště a moment setrvačnosti homogenního pláště s odečtenou dutinou. Pro zkoušku jsme zvolili vyvážený přídavný moment setrvačnosti 0,004 kg·m² a tlumení ložiska 0,012 N·m·s/rad. Jde o předpoklady modelu. Voda se započítává přes reakce na stěnách, její hmotnost už do pláště nepřičítáme.

Každá kontaktní a tlaková oprava přispívá k momentu impulzu vzhledem k ose. Po puštění je hnací moment nulový. Z počáteční úhlové rychlosti se určí nová poloha stěn, voda na ni zareaguje a její impulz změní rychlost pro další krok. Pro časový krok `dt`, moment setrvačnosti `I`, tíhový moment pláště `M`, úhlový impulz vody `J` a tlumení `b` platí

```text
úhel nový    = úhel + dt × ω
ω nová       = (I × ω + J + dt × M) / (I + dt × b)
```

| Náplň na začátku | Uvnitř při puštění | Úhel za 0,40 s | První vzorek na svislici nebo za ní | Uvnitř v čase 7 s |
| ---: | ---: | ---: | ---: | ---: |
| 0 ml | 0 ml | 29,82° | 0,967 s po puštění | 0 ml |
| 600 ml | 600 ml | −1,66° | 0,400 s po puštění | 600 ml |
| 1 100 ml | 920 ml | 4,56° | 0,450 s po puštění | 909 ml |

V posledním pokusu bylo při puštění dalších 24 ml na cestě a 156 ml dole. V čase 7 s bylo 191 ml dole. Při 960 Hz se při stejné počáteční náplni úhel po 0,40 s změnil na 6,02° a konečná náplň na 921 ml. Vliv kroku je tedy patrný i při volném pohybu.

## Co kontrolují testy

Ve všech 20 pokusech součet tří objemů v každém vzorku odpovídal počáteční náplni. U změn příslušnosti částic se při sousedních krocích neobjevil průchod uzavřenou stěnou. Kontrola je diskrétní. `max_balance_Nms` ověřuje rovnici závěsu v jednotlivých krocích. Nepotvrzuje zachování energie ani úplnou bilanci momentu hybnosti celé kapaliny. V souhrnu znamená −1 u času nebo úhlu události, že nebyla pozorována. `last_half_s_load_g` je průměr svislé síly za poslední půlsekundu přepočtený na gramy při 9,81 m/s².

Těleso se otáčí kolem pevné osy. Volný posun, rotace kolem dalších os a napojení na Chaos zůstávají otevřené. Další zkouška by měla měnit rychlost náklonu a při shodném časovém kroku oddělit zpoždění proudění od vlivu rozteče částic. Pro porovnání se skutečností má smysl natočit nádobu známých rozměrů z boku a zvážit vyteklou vodu.
