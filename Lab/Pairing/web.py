"""Pack the matched v46 and v47 measurements for a self-contained offline page."""
from series import archive, audit, build, cases, gravity
from player import payload, render


if __name__=='__main__':
    render(build/'Dvojice.html',payload(audit(archive),cases,gravity.keys),version=47,
           title='Odpuzování dvojic částic',subject='Odpuzování',
           intro='Porovnáváme dva výpočty ze stejných poloh částic. Pouze vpravo jsme na jediný krok vypnuli odpuzování dvojic bližších než 9 mm. Obě větve dál upravují hustotu a brání průchodu vody stěnami. Gravitaci lze na tento krok vypnout v obou větvích současně.')
