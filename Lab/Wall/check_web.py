"""Audit the map, both pair settings and the contact/density decomposition."""
from series import archive, audit, build, cases, gravity
from Lab.Pairing.check_web import check_page, check_player, number


def validate(page):
    branches = audit(archive)
    for mode,(on,off) in branches.items():
        page.evaluate("mode=>{if(pairs!==(mode==='pairs'))togglePairs()}",mode)
        check_page(page,(on,off),cases,gravity.keys)
        for d,r in cases:
            for n,(g,i) in enumerate(gravity.keys):
                a,b = [t[0][d,r][n] for t in (on,off)]
                contact = lambda row: row['bottom_contact_Ns']-row['top_contact_Ns']
                expected = [a['top_density_Ns']-a['bottom_density_Ns'],
                            contact(b)-contact(a),b['water_Ns']-a['water_Ns']]
                for unit in (0,1):
                    text = page.evaluate("args=>{choose(...args);return el('#cell').textContent}",
                                         [r,d,g,i,unit])
                    shown = [number(v) for v in text.split() if any(c.isdigit() for c in v)]
                    for actual,value in zip(shown,expected,strict=True):
                        assert abs(actual-value*(480 if unit else 1000))<.000501
    page.evaluate('togglePairs()')


if __name__=='__main__':
    check_player(build/'Steny.html',validate,wall=True)
    print('72000 contact values, 160 views and decompositions verified')
