"""Both pair settings share the same scale across all wall variants."""
from series import archive, audit, build, cases, gravity
from Lab.Pairing.player import payload, render


if __name__=='__main__':
    data = {mode:payload(branches,cases,gravity.keys) for mode,branches in audit(archive).items()}
    render(build/'Steny.html',data,version=48,title='Stěny bloku a hustota vody',
           subject='Doplnění hustoty',pairs=True,
           intro='Vpravo jsme na jeden krok vypnuli příspěvek stěn bloku k hustotě vody i jeho gradient. '
                 'Částice dál narážejí do bloku a vzájemně upravují hustotu. '
                 'Tlačítko Odpuzování nebo klávesa P mění odpuzování dvojic v obou kopiích. '
                 'Pod mapami se změna výsledku dělí na přímý úbytek reakce stěn a změnu kontaktu. '
                 'Hodnoty zaokrouhlujeme až po výpočtu.')
