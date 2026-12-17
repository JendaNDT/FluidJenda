"""Compare the wall term with the independent solid contact in Full HD."""
from series import build
from Lab.Pairing.movie import render_movie


def scenes(page,shot):
    for radius in (48,38):
        for direction in ('down','up'):
            for stage in range(5):
                caption = ('Před první korekcí mají obě kopie totožné kontakty.' if stage==0 else
                           'Vpravo blok dál brání průchodu vody. Jeho stěny ale nepřispívají k výpočtu hustoty.' if stage<4 else
                           'Po vypnutí klesá i síla přímého kontaktu. Bílá čára značí klidový vztlak.')
                shot([radius,direction,1,stage,1],(1,1,1,1,3)[stage],caption)
        page.evaluate('togglePairs()')
        shot([radius,'up',1,4,1],3,'Při vypnutém odpuzování dvojic je pokles síly po odebrání příspěvku stěn stále patrný.')
        page.evaluate('togglePairs()')
        shot([radius,'up',0,4,0],3,'Kontrolní pokus s vypnutou gravitací vody na jediný krok. Odpuzování je opět zapnuté.')


if __name__=='__main__':
    render_movie(build,'Steny',scenes)
