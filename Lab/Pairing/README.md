# E05 · Vliv odpuzování dvojic částic

[Protokol v47](../../docs/protokoly/Dvojice-v47.md) · [Síly](../../docs/protokoly/dvojice/forces.csv) · [Rozdíly](../../docs/protokoly/dvojice/difference.csv) · [Přehrávač pro PC](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice.html)

## Ovládání

Otevři stažený soubor `Dvojice.html` v prohlížeči. Vlevo jsou původní hodnoty, vpravo výsledky po vypnutí odpuzování na jediný krok. Klávesou **R** změníš odstup částic od bloku, **↑** a **↓** přepnou příjezd shora a zdola. **G** vypne nebo zapne gravitaci vody pro obě kopie.

**Mezerník** přehraje fáze výpočtu. **0** ukazuje první kontakt po předpovědi polohy, **1 až 4** vybírají postupné korekce. Mapy přímo porovnáš najetím myší nebo klávesou Tab a šipkami. Graf s pruhy vždy ukazuje celý krok. Tabulky sledují vybranou fázi.

## Výpočet

V kořeni repozitáře s Pythonem 3.10+, CMake 3.20+ a překladačem C++17 spusť následující příkazy. První kontroluje uložené tabulky bez kompilace. Pro druhý ulož [Dvojice-data.zip](https://github.com/JendaNDT/FluidJenda/releases/download/v47/Dvojice-data.zip) do kořene repozitáře nebo uveď vlastní cestu. Ve Windows můžeš místo `python3` psát `py -3`.

```sh
python3 Lab/Pairing/series.py --audit
python3 Lab/Pairing/series.py --states Dvojice-data.zip
```

Parametr `--states` přijímá také původní archiv `Gravitace-data.zip` z v46 nebo složku se čtyřmi soubory `*.csv.state`. Bez parametru se použije `build/gravity/series`. Přípravu od naplnění nádrže popisuje [v46](../Gravity/README.md). Výsledky vznikají v `build/pairing/series`. Předem sestavený program lze předat přes `--probe`.

`GravityProbe STAV VÝSTUP` přehraje kontrolu z v46. Volitelný poslední parametr `no-pairs` po kontrole stavu změní pouze `separation.strength` z 0,42 na nulu. Všechny pokusy proběhnou s gravitací vody a bez ní. Pro každou fázi se vychází ze stejných poloh a nulových rychlostí. Nulový příspěvek odpuzování nevyřadí dvojice z výpočtu hustoty.

Kontrolujeme shodu všech referenčních impulsů a map s v46, stejné počáteční kontakty a stejný příspěvek stěn ke korekci hustoty v první iteraci. Rozdíly v hustotě od další iterace už mohou vzniknout následkem změny poloh. Test `FluidJenda.Pairing.Fresh` nezávisle připraví dva krátké stavy a po vypnutí znovu přehraje výchozí režim. Test `FluidJenda.Pairing.Archive` přepočítá tabulky z uložených dat.

## Data

- [impulses.csv](../../docs/protokoly/dvojice/impulses.csv) a [contacts.csv](../../docs/protokoly/dvojice/contacts.csv) obsahují měření s vypnutým odpuzováním v N·s. Výchozí režim používá [ověřené údaje v46](../../docs/protokoly/gravitace). Formát map i znaménka odpovídají v46.
- V `difference.csv` znamená každý sloupec s příponou `_mNs` rozdíl zdola minus shora v mN·s. Výjimkou je `spread_reduction_mNs`, tedy velikost původního rozdílu minus velikost rozdílu po zásahu. Kladné číslo znamená zmenšení rozdílu.
- `forces.csv` obsahuje průměrné síly vody za celý krok v N. `change_N` je vypnuto minus zapnuto. `gravity=0` označuje vypnutí gravitace na poslední krok. `down` znamená příjezd shora a `up` zdola.

## Přehrávač a video

```sh
python3 Lab/Pairing/web.py
python3 Lab/Pairing/check_web.py
python3 Lab/Pairing/movie.py
```

Přehrávač se sestaví z verzovaných CSV. Kontrola a video potřebují Playwright pro Python a Chromium, video navíc FFmpeg. Výstupy najdeš v `build/pairing`.
