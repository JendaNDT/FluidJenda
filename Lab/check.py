"""Build with Lab/build.py. Use --full-ford or --full-bed for full 60 s replays."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from shutil import which
from threading import Thread
from playwright.sync_api import sync_playwright


class Handler(SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--full-ford', action='store_true')
parser.add_argument('--full-bed', action='store_true')
options = parser.parse_args()
html = Path(__file__).resolve().parents[1] / 'build/web/FluidJenda.html'
with ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=html.parent)) as server, \
        sync_playwright() as driver:
    Thread(target=server.serve_forever, daemon=True).start()
    url = f'http://127.0.0.1:{server.server_port}/{html.name}'
    browser = driver.chromium.launch(executable_path=which('chromium'))
    errors = []

    def open_page(**options):
        tab = browser.new_page(**options)
        tab.on('pageerror', lambda e: errors.append(str(e)))
        tab.goto(url)
        tab.wait_for_selector('body[data-ready="true"]')
        assert tab.locator('#fail').is_hidden()
        return tab

    def advance(ticks):
        return page.evaluate('(n) => {for(let i=0;i<n;++i) run(1);update();return m}', ticks)

    # Departure windows describe the whole valley, independently of the
    # local ford experiment. A paused game and save slot must stay intact.
    page = open_page(is_mobile=True, has_touch=True, viewport=dict(width=320, height=640))
    page.tap('#driveTab')

    def check_view(state):
        page.tap('#forecast')
        page.wait_for_selector('#outlook')
        assert page.get_attribute('#gridAgreement', 'data-state') == state

    check_view('match')
    page.evaluate("by('pulse').click();by('play').click()")
    page.tap('#save')
    check_view('split')
    assert page.inner_text('#forecastChoice') == 'Nejistá volba trasy'
    assert page.locator('#drivePanel .primary').count() == 0
    assert 'jen na síti 1 m' in page.inner_text('#gridAgreement')
    page.tap('#exploreDepartures')
    assert page.input_value('#gridTick') == '0' and page.is_disabled('#gridEarlier')
    assert '45 z 601' in page.inner_text('#gridCount')
    choices = page.locator('#gridResults tr td:last-child')
    assert choices.all_text_contents() == ['B', 'C', 'C', 'C']
    page.locator('#gridPeriods button').last.tap()
    assert page.input_value('#gridTick') == '342' and choices.all_text_contents() == ['C', 'C', 'C', 'B']
    page.tap('#gridEarlier')
    assert page.input_value('#gridTick') == '341' and choices.all_text_contents() == ['C']*4
    page.tap('#gridLater')
    assert page.get_attribute('#gridVerdict', 'data-state') == 'split'
    page.tap('#gridOriginal')
    assert '10 z 601' in page.inner_text('#gridCount') and page.input_value('#gridTick') == '343'
    assert choices.all_text_contents() == ['C', 'C', 'B', 'B']
    assert 'se sítí 25 cm' in page.inner_text('#gridExplanation')
    page.tap('#gridRefined')
    assert page.input_value('#gridTick') == '342' and '1 z 601' in page.inner_text('#gridCount')
    assert page.locator('#gridResults tr.emphasis th').all_text_contents() == ['25 cm', '12,5 cm']
    page.tap('#gridDetails summary')
    assert '20,118' in page.inner_text('#depthB250') and '19,800' in page.inner_text('#depthB125')
    assert page.get_attribute('#depthB125', 'class') == 'pass'
    assert page.get_attribute('#depthB250', 'class') == 'stop'
    assert 'MiB' in page.inner_text('#rss125') and 's' in page.inner_text('#cost125')
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#gridDetails summary')
    page.tap('#gridAll')
    page.select_option('#sampleLimit', value='30')
    assert '28 z 601' in page.inner_text('#gridCount')
    page.select_option('#sampleCase', value='breach')
    page.locator('#gridPeriods button').last.tap()
    assert '39 z 601' in page.inner_text('#gridCount') and page.input_value('#gridTick') == '507'
    assert choices.all_text_contents() == ['Počkat', 'C', 'Počkat', 'Počkat']
    page.tap('#gridLater')
    assert choices.all_text_contents() == ['Počkat', 'C', 'Počkat', 'Počkat']
    page.tap('#gridLater')
    assert choices.all_text_contents() == ['Počkat', 'C', 'C', 'Počkat']
    page.tap('#gridRefined')
    assert page.input_value('#gridTick') == '161' and '5 z 601' in page.inner_text('#gridCount')
    assert choices.all_text_contents() == ['C', 'C', 'Počkat', 'C']
    page.select_option('#sampleLimit', value='20')
    page.locator('#gridPeriods button').first.tap()
    assert '22 z 601' in page.inner_text('#gridCount') and page.input_value('#gridTick') == '576'
    assert choices.all_text_contents() == ['Počkat', 'Počkat', 'C', 'Počkat']
    # Unlike the stopped car, the probe continues to the end of the road.
    # It must not mutate the paused departure comparison or the game.
    page.tap('#showBypass')
    assert page.input_value('#bypassTick') == '576' and page.is_hidden('#sampleCase')
    assert '19,967' in page.inner_text('#bpMax250') and '57,6' in page.inner_text('#bpFirst250')
    assert '19,963' in page.inner_text('#bpOriginal') and '20,112' in page.inner_text('#bpOriginal')
    assert page.inner_text('#bpPass250') == 'Projede' and page.inner_text('#bpPass125') == 'Zastaví'
    assert page.locator('#bypassWheels tbody tr').count() == 4
    page.tap('#bpMatched')
    assert 'Pravé přední' in page.inner_text('#bypassWheels tr.focus')
    assert page.is_visible('#bypassBreakdown')
    moment = page.inner_text('#bypassMoment')
    page.tap('[data-method=area]')
    assert '19,967' in page.inner_text('#bpMax250')
    assert page.inner_text('#bypassMoment') == moment
    # Both bed variants keep 12.5 cm water cells and the same 25 cm footprint.
    page.tap('#bpTerrain')
    assert page.inner_text('#bpHeading') == 'Dno' and page.is_hidden('#bypassMethods')
    assert page.inner_text('#bypassMoment') == moment and page.input_value('#bypassTick') == '576'
    assert '20,703' in page.inner_text('#bpMax125') and '59,3' in page.inner_text('#bpFirst125')
    assert '17' in page.inner_text('#bpReference') and '19,967' in page.inner_text('#bpReference')
    page.tap('#bpWave summary')
    page.wait_for_function("by('bpWaveTime').textContent.includes('20,0')")
    assert '24,401' in page.inner_text('#bpWave250') and '25,462' in page.inner_text('#bpWave125')
    page.tap('#bpWaveLater')
    assert page.input_value('#bpWaveTick') == '201' and page.input_value('#bypassTick') == '576'
    page.locator('#bpWaveTick').press('Home')
    assert page.is_disabled('#bpWaveEarlier') and '0,000' in page.inner_text('#bpWave125')
    page.locator('#bpWaveTick').press('End')
    assert page.is_disabled('#bpWaveLater') and page.input_value('#bpWaveTick') == '720'
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    # Identical inflow, impulse, footprint and downstream bed. Keep both
    # cursors in place when switching the coarse grid's integration clock.
    page.tap('#bpPropagation')
    assert page.is_visible('#bpWaveModes') and page.is_hidden('#bypassMethods')
    assert page.inner_text('#bpHeading') == 'Síť' and 'Síť' in page.inner_text('#bpWaveValues')
    assert '19,978' in page.inner_text('#bpMax250') and '20,758' in page.inner_text('#bpMax125')
    assert '13 z 61' in page.inner_text('#bypassDelta') and '22 z 61' in page.inner_text('#bpReference')
    assert '58,9' in page.inner_text('#bpFirst125') and '7,029' in page.inner_text('#bpWave250')
    assert '7,82' in page.inner_text('#bypassBreakdown')
    page.tap('#bpNative')
    assert '19,967' in page.inner_text('#bpMax250') and '7,025' in page.inner_text('#bpWave250')
    assert page.input_value('#bpWaveTick') == '720' and page.input_value('#bypassTick') == '576'
    page.tap('#bpRise250')
    assert page.input_value('#bpWaveTick') == '196' and '18,900' in page.inner_text('#bpWave125')
    page.tap('#bpRise125')
    assert page.input_value('#bpWaveTick') == '197'
    page.tap('#bpFall250')
    assert page.input_value('#bpWaveTick') == '611'
    page.tap('#bpFall125')
    assert page.input_value('#bpWaveTick') == '624' and page.input_value('#bypassTick') == '576'
    page.tap('#bpFirst125')
    assert page.input_value('#bypassTick') == '589' and page.inner_text('#bpPass125') == 'Projede'
    page.tap('#bypassEarlier')
    assert page.inner_text('#bpPass125') == 'Zastaví'
    page.tap('#bpSynced')
    page.tap('#bpFirst250')
    assert page.input_value('#bypassTick') == '576'
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#bpSampling')
    assert page.is_hidden('#bpWaveModes')
    assert page.is_hidden('#bpWave') and page.inner_text('#bpHeading') == 'Buňka'
    assert '19,967' in page.inner_text('#bpMax250')
    page.tap('[data-method=linear]')
    assert '19,590' in page.inner_text('#bpMax250') and page.inner_text('#bypassMoment') == moment
    page.tap('#bpFirst250')
    assert page.input_value('#bypassTick') == '571'
    page.tap('#bypassEarlier')
    assert page.inner_text('#bpPass250') == 'Zastaví'
    page.tap('#bypassLater')
    assert page.inner_text('#bpPass250') == 'Projede'
    page.tap('#bpPeaks')
    assert page.is_hidden('#bypassBreakdown')
    page.locator('#bypassTick').press('Home')
    assert page.is_disabled('#bypassEarlier') and page.input_value('#bypassTick') == '540'
    page.locator('#bypassTick').press('End')
    assert page.is_disabled('#bypassLater')
    # Matched water grids. The zoom and the full valley use the same
    # metre coordinates. Moving the gauge must leave the drive untouched.
    page.tap('#showProfiles')
    assert page.is_hidden('#bypassStudy') and page.is_hidden('#sampleCase')
    assert page.input_value('#reachTime') == '611' and page.input_value('#reachDistance') == '65'
    assert '+7,80' in page.inner_text('#reachValue') and '62,4' in page.inner_text('#reachNote')
    assert '-0,98' in page.inner_text('#reachTable') and '6,70' in page.inner_text('#reachTable')
    page.tap('#reachMax')
    assert page.input_value('#reachDistance') == '54' and '+43,68' in page.inner_text('#reachValue')
    page.tap('#reachLater')
    assert page.input_value('#reachDistance') == '55'
    page.locator('#reachDistance').press('Home')
    assert page.input_value('#reachDistance') == '48' and page.is_disabled('#reachEarlier')
    page.tap('#reachZoom')
    page.tap('#reachMax')
    assert page.input_value('#reachDistance') == '0' and '+371,27' in page.inner_text('#reachValue')
    page.locator('#reachModes button').nth(1).tap()
    assert '0,000' in page.inner_text('#reachValue')
    page.tap('#reachFord')
    assert page.input_value('#reachDistance') == '29' and '+0,099' in page.inner_text('#reachValue')
    page.locator('#reachDistance').press('End')
    assert page.input_value('#reachDistance') == '91' and page.is_disabled('#reachLater')
    page.tap('#reachBypass')
    page.locator('#reachModes button').nth(2).tap()
    assert '-0,024' in page.inner_text('#reachValue')
    page.locator('#reachModes button').nth(3).tap()
    assert '-0,32' in page.inner_text('#reachValue')
    page.select_option('#reachTime', value='624')
    page.locator('#reachModes button').first.tap()
    assert '+8,07' in page.inner_text('#reachValue')
    page.tap('#reachDetails summary')
    assert '59,8' in page.inner_text('#reachTiming')
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#showDepartures')
    page.tap('#showProfiles')
    assert page.get_attribute('#showDepartures', 'aria-pressed') == 'false'
    assert page.get_attribute('#showProfiles', 'aria-pressed') == 'true'
    page.tap('#showDepartures')
    assert page.is_visible('#sampleCase') and page.input_value('#gridTick') == '576'
    page.locator('#gridTick').press('End')
    assert page.is_disabled('#gridLater') and choices.all_text_contents() == ['Počkat', 'C', 'C', 'C']
    assert page.get_attribute('#gridVerdict', 'data-state') == 'match'
    page.tap('#gridAll')
    assert '33 z 601' in page.inner_text('#gridCount')
    page.select_option('#sampleCase', value='closed')
    assert page.locator('#gridPeriods button').count() == 0 and choices.all_text_contents() == ['B']*4
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#dismiss')
    assert page.evaluate('serialize()===saved && !playing') and page.is_visible('#outlook')
    # A history of edits is not a recorded scenario, even after undoing the
    # road edit. A restored reference scene recovers its own eligibility.
    page.evaluate('editRoad(60,true);editRoad(0,false)')
    check_view('unknown')
    page.tap('#restore')
    page.tap('#driveTab')
    # A previous build did not record the scenario. It remains loadable,
    # but a matching gate position alone cannot identify the original wave.
    page.evaluate("""() => {
        const old=JSON.parse(saved.slice(saved.indexOf('{')));
        delete old.referenceCase;
        const data=JSON.stringify(old);
        loadScene('FJ1 '+checksum(data)+String.fromCharCode(10)+data);
    }""")
    page.tap('#driveTab')
    check_view('unknown')
    page.tap('#restore')
    page.tap('#driveTab')
    advance(4)
    check_view('split')
    advance(1)
    check_view('match')
    page.select_option('#profile', index=1)
    assert page.get_attribute('#gridAgreement', 'data-state') == 'split'
    page.select_option('#profile', index=0)
    advance(337)
    check_view('split')
    assert 'jen na síti 12,5 cm' in page.inner_text('#gridAgreement')
    advance(1)
    check_view('split')
    page.tap('#exploreDepartures')
    assert page.input_value('#gridTick') == '343'
    page.tap('#dismiss')
    advance(257)
    check_view('match')
    advance(1)
    check_view('unknown')
    assert '60,0' in page.inner_text('#gridAgreement')
    page.evaluate("reset();run(1);by('pulse').click();by('play').click()")
    check_view('unknown')
    page.evaluate("reset();by('break').click();by('play').click()")
    advance(154)
    check_view('split')
    assert 'Objížďka C' in page.inner_text('#gridAgreement')
    page.close()

    # Stop exactly one second into the pulse. The ford is still open, but
    # a departing vehicle will meet the wave before reaching the far bank.
    page = open_page(is_mobile=True, has_touch=True, viewport=dict(width=320, height=640))
    page.tap('#driveTab')
    page.evaluate("by('pulse').click();by('play').click()")
    advance(10)
    page.tap('#save')
    page.tap('#forecast')
    page.wait_for_selector('#outlook')
    assert page.evaluate('serialize()===saved && localStorage.getItem(slot)===saved && m[0]===1 && !playing')
    assert page.evaluate("document.documentElement.scrollWidth<=innerWidth && by('driveC').classList.contains('primary')")
    assert page.inner_text('#statusB') == 'Volno' and page.inner_text('#forecastChoice') == 'Zvolit objížďku C'
    assert '8,40' in page.inner_text('#forecastB') and '26,93' in page.inner_text('#peakB')
    assert 'Projede' in page.inner_text('#forecastC') and '20,0' in page.inner_text('#forecastInfo')
    page.select_option('#profile', index=1)
    assert '8,80' in page.inner_text('#forecastB') and '31,09' in page.inner_text('#peakB')
    page.select_option('#profile', index=0)
    page.evaluate("by('driveB').click();by('play').click()")
    assert page.is_hidden('#outlook') and page.is_disabled('#forecast')
    actual = advance(120)
    assert actual[22] == 3 and abs(actual[25]-41.6) < 1e-8 and actual[27] == 9.4 and actual[28] == 3
    assert page.is_enabled('#forecast')
    # Stale jobs must also disappear on edits made before their first reply.
    page.evaluate("by('forecast').click();by('forecast').click()")
    assert page.is_hidden('#forecastProgress') and page.is_hidden('#outlook')
    for action in ["editRoad(60,true)", "by('gate').dispatchEvent(new Event('input'))",
                   "by('step').click()", "by('reset').click()", "by('restore').click()"]:
        page.evaluate("by('forecast').click();" + action)
        assert page.evaluate("by('forecastProgress').hidden && by('outlook').hidden")
    page.tap('#driveTab')
    page.tap('#forecast')
    page.wait_for_selector('#outlook')
    assert '8,40' in page.inner_text('#forecastB')
    page.evaluate("editRoad(60,false)")
    assert page.is_hidden('#outlook')
    page.evaluate("by('reset').click();by('break').click();by('forecast').click()")
    page.wait_for_selector('#outlook')
    assert 'Průrva' in page.inner_text('#forecastInfo') and page.evaluate('!playing && m[0]===0')
    page.select_option('#res', value='2')
    assert page.is_hidden('#outlook')
    page.evaluate("by('pulse').click();by('forecast').click()")
    page.wait_for_selector('#outlook')
    assert '50 cm' in page.inner_text('#gridSizeLabel') and 'Zastaví' in page.inner_text('#forecastB')
    assert page.get_attribute('#gridAgreement', 'data-state') == 'split'
    page.select_option('#profile', index=1)
    assert 'Projede' in page.inner_text('#forecastB') and 'Nejistá' in page.inner_text('#forecastChoice')
    page.tap('#step')
    assert page.is_hidden('#outlook')
    page.close()

    page = open_page()
    page.click('#step')
    assert page.evaluate('m[0]') == 0.1
    page.click('#reset')
    for index, expected in enumerate([['Zavřeno 9,1 s', 'Otevřeno 50,1 s'],
                                      ['Zavřeno 8,7 s', 'Otevřeno 46,8 s']]):
        page.select_option('#res', index=index)
        page.evaluate("by('pulse').click();by('play').click()")
        advance(50)
        page.click('#save')
        closed = advance(150)
        assert closed[0] == 20 and closed[8] == 0 and closed[10] == 1
        state = advance(350)
        assert page.evaluate('events[0]') == expected
        assert abs(state[4]+state[5]-state[6]) < 1.e-7
        page.reload()
        page.wait_for_selector('body[data-ready="true"]')
        page.click('#restore')
        assert page.evaluate('m[0]===5 && m[17]===20 && !playing')
        assert state == advance(500)
        page.click('#reset')
    # Fine grid uses a non-sequential value (4 cells/m). Exercise both a local
    # save and the larger file with route events containing Czech text.
    page.select_option('#res', value='4')
    assert page.evaluate('nx===512 && ny===256 && m[29]===512')
    page.evaluate("by('pulse').click();by('play').click()")
    fine = advance(100)
    assert fine[10] == 1 and page.evaluate('events[0]') == ['Zavřeno 8,3 s']
    page.click('#save')
    assert page.evaluate('localStorage.getItem(slot)===saved')
    page.click('#storageTab')
    with page.expect_download() as downloaded:
        page.click('#download')
    fine_file = downloaded.value.path().read_bytes()
    assert 4000000 < len(fine_file) < 4400000
    following = advance(1)
    page.select_option('#res', value='1')
    page.set_input_files('#sceneFile', dict(name='fine.fj', mimeType='application/octet-stream',
                                            buffer=fine_file))
    page.wait_for_function('m[29]===512')
    assert page.input_value('#res') == '4' and advance(1) == following
    page.reload()
    page.wait_for_selector('body[data-ready="true"]')
    page.click('#restore')
    assert page.evaluate('m') == fine
    for _ in range(4):
        advance(100)
    assert page.evaluate('events[0]') == ['Zavřeno 8,3 s', 'Otevřeno 44,9 s']
    end = advance(100)
    assert abs(end[4]+end[5]-end[6]) < 1.e-7 and abs(end[5]-207.139301677)<1.e-6
    page.select_option('#res', index=0)
    page.evaluate("by('break').click();by('play').click()")
    advance(15)
    page.click('#save')
    flooded = advance(280)
    assert flooded[10:14] == [1]*4 and page.inner_text('#recommend') == 'Počkat'
    page.click('#restore')
    assert flooded == advance(280)
    page.click('#reset')
    page.click('#mesh')
    page.select_option('#profile', index=1)
    page.click('#roadTab')
    assert page.is_disabled('#pipe')
    page.select_option('#height', value='60')
    page.click('#pipe')
    page.evaluate("by('pulse').click();by('play').click()")
    assert advance(140)[20] > 0
    page.click('#driveTab')
    page.evaluate("by('driveB').click();by('play').click()")
    driving = advance(23)
    assert driving[22:25] == [1, 0, 1]
    page.click('#save')
    page.click('#storageTab')
    with page.expect_download() as downloaded:
        page.click('#download')
    file = downloaded.value.path().read_bytes()
    assert file.startswith(b'FJ1 ')
    stopped = advance(100)
    assert stopped[22] == 3 and stopped[26] >= .30
    page.close()

    # Import the file in an isolated browser context with its own local storage.
    page = open_page(is_mobile=True, has_touch=True, viewport=dict(width=390, height=844))
    assert page.is_disabled('#restore')
    page.tap('#save')
    page.evaluate("by('pulse').click();by('compare').click()")
    before = page.evaluate('m')
    assert not page.evaluate('playing')
    assert '44,9 s' in page.inner_text('#intervals') and '1,9 s' in page.inner_text('#compareMessage')
    page.select_option('#sampleCase', value='breach')
    page.select_option('#sampleRoad', value='C')
    page.select_option('#sampleLimit', value='30')
    assert '58,0 s' in page.inner_text('#intervals') and 'neshodují' in page.inner_text('#compareMessage')
    page.select_option('#sampleCase', value='closed')
    assert page.inner_text('#intervals').count('Stále volno') == 3
    page.tap('#showFord')
    states = page.locator('#fordData td:nth-child(3)')
    assert page.input_value('#fordTick') == '444'
    assert states.all_text_contents() == ['Zavřeno', 'Prodleva', 'Volno']
    page.select_option('#fordLimit', value='30')
    assert page.input_value('#fordTick') == '403'
    page.tap('#rise')
    assert page.input_value('#fordTick') == '84'
    assert states.all_text_contents() == ['Volno', 'Volno', 'Zavřeno']
    assert page.inner_text('#fordEvent') == 'Zavření'
    page.tap('#whole')
    page.locator('#fordTick').press('End')
    assert page.input_value('#fordTick') == '600' and states.all_text_contents() == ['Volno']*3
    page.tap('#compute')
    page.wait_for_function("by('fordProgress').value>0 && !by('fordProgress').hidden")
    page.tap('#compute')
    assert page.is_hidden('#fordProgress') and 'zastaven' in page.inner_text('#computeInfo')
    assert page.inner_text('#computeTime') == ''

    def check_replay():
        page.tap('#compute')
        page.wait_for_function("by('fordProgress').hidden", timeout=360000)
        assert page.evaluate("by('fordProgress').value===600")
        assert 'shoduje' in page.inner_text('#computeInfo') and 'pod 0,001' in page.inner_text('#computeInfo')

    if options.full_ford:
        check_replay()
    page.tap('#showBed')
    assert page.input_value('#fordTick') == '600' and page.is_visible('#bedOptions')
    page.select_option('#fordLimit', value='20')
    page.tap('#fall')
    assert page.input_value('#fordTick') == '444'
    assert states.all_text_contents() == ['Prodleva', 'Prodleva', 'Volno']
    assert '0,3' in page.inner_text('#fordConclusion') and '4,7' in page.inner_text('#bedDelta')
    assert '44,7' in page.inner_text('#fordData')
    page.tap('#rise')
    page.locator('#fordTick').press('ArrowLeft')
    assert page.input_value('#fordTick') == '79'
    assert states.all_text_contents() == ['Volno', 'Zavřeno', 'Volno']
    page.tap('#compute')
    page.wait_for_function("by('fordProgress').value>0 && !by('fordProgress').hidden")
    page.tap('#fixedStep')
    assert page.is_hidden('#fordProgress') and page.inner_text('#computeTime') == ''
    assert page.get_attribute('#fixedStep', 'aria-pressed') == 'true' and page.input_value('#fordTick') == '79'
    if options.full_bed:
        check_replay()
    page.tap('#adaptive')
    page.select_option('#fordLimit', value='30')
    page.tap('#fall')
    assert page.input_value('#fordTick') == '403'
    assert states.all_text_contents() == ['Volno', 'Prodleva', 'Volno']
    page.tap('#showTrips')
    outcomes = page.locator('#tripRows button span:nth-child(3)')
    assert page.is_hidden('#fordStudy') and page.input_value('#departure') == '342'
    assert outcomes.all_text_contents() == ['Zastavil', 'Zastavil', 'Projel']
    assert '19,87' in page.inner_text('#wheel0') and '34,2' in page.inner_text('#tripConclusion')
    page.tap('#jumpTrip')
    assert page.input_value('#departure') == '343'
    assert outcomes.all_text_contents() == ['Projel', 'Zastavil', 'Projel']
    page.tap('#tripRows button:nth-child(2)')
    assert '20,07' in page.inner_text('#wheel0') and 'Zastavil' in page.inner_text('#tripStatus')
    page.tap('#jumpTrip')
    assert page.input_value('#departure') == '342'
    page.select_option('#tripLimit', value='30')
    assert page.input_value('#departure') == '289' and '8 z 601' in page.inner_text('#tripCount')
    assert outcomes.all_text_contents() == ['Projel', 'Zastavil', 'Zastavil']
    page.tap('#earlier')
    assert outcomes.all_text_contents() == ['Zastavil']*3
    page.tap('#later')
    page.locator('#departure').press('Home')
    assert page.is_disabled('#earlier') and 'bylo volno' in page.inner_text('#tripConclusion')
    page.locator('#departure').press('End')
    assert page.is_disabled('#later') and outcomes.all_text_contents() == ['Projel']*3
    page.tap('#showValley')
    assert page.inner_text('#intervals').count('Stále volno') == 3
    page.tap('#dismiss')
    assert page.evaluate('m') == before
    page.tap('#storageTab')
    page.set_input_files('#sceneFile', dict(name='test.fj', mimeType='application/octet-stream',
                                            buffer=file))
    page.wait_for_function('m[22]===1')
    assert page.evaluate('m') == driving and page.evaluate('mesh && !playing')
    assert advance(100) == stopped
    page.tap('#storageTab')
    page.set_input_files('#sceneFile', dict(name='bad.fj', mimeType='application/octet-stream',
                                            buffer=file[:-1]))
    page.wait_for_function("by('notice').textContent.includes('poškozený')")
    assert page.evaluate('m') == stopped
    page.tap('#restore')
    assert page.evaluate('m[0]===0 && m[22]===0 && !mesh')
    page.tap('#driveTab')
    page.evaluate("by('driveC').click();by('play').click()")
    assert advance(120)[22:24] == [2, 1]
    for width in [320, 350, 390, 820, 1024, 1440]:
        page.set_viewport_size(dict(width=width, height=800))
        for button in ['driveTab', 'roadTab', 'storageTab', 'damTab']:
            page.tap('#'+button)
            assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
        assert page.locator('#pulse').bounding_box()['height'] >= 44
        page.tap('#compare')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        page.tap('#showDepartures')
        assert page.is_visible('#gridTable')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        page.tap('#showBypass')
        assert page.is_visible('#bypassPlot') and page.is_hidden('#gridTable')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        page.tap('#showStatus')
        page.tap('#showFord')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        page.tap('#showBed')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        page.tap('#showTrips')
        assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
        assert page.locator('#tripRows button').first.bounding_box()['height'] >= 44
        page.tap('#dismiss')
    page.close()

    page = browser.new_page(is_mobile=True, has_touch=True, viewport=dict(width=320, height=640))
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.goto(url+'#profily')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#profileStudy') and page.input_value('#reachDistance') == '65'
    assert page.locator('#reachTime option').count() == 13
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#posun')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#cutStudy') and page.is_hidden('#reachStudy')
    assert page.input_value('#cutTime') == '611' and page.input_value('#cutSlider') == '4'
    assert '+219,42' in page.inner_text('#cutData') and '-5,44' in page.inner_text('#cutData')
    page.tap('#cutNext')
    assert '+3,99' in page.inner_text('#cutData')
    page.locator('#cutSlider').press('Home')
    assert page.is_disabled('#cutPrev') and '—' in page.inner_text('#cutData tr.emphasis')
    page.locator('#cutRanges button').nth(1).tap()
    assert page.input_value('#cutSlider') == '54' and '+41,08' in page.inner_text('#cutData')
    page.locator('#cutRanges button').nth(2).tap()
    assert page.input_value('#cutSlider') == '65' and '+0,59' in page.inner_text('#cutResult')
    page.select_option('#cutTime', value='624')
    assert '+8,72' in page.inner_text('#cutData')
    page.tap('#cutJourneys summary')
    assert page.input_value('#cutTick') == '589' and '20,014' in page.inner_text('#cutDrive')
    assert page.locator('#cutDrive .stop').count() == 1
    page.tap('#cutLater')
    assert page.locator('#cutDrive .stop').count() == 0
    page.tap('#cutDrive button >> nth=1')
    assert page.input_value('#cutTick') == '589' and page.input_value('#cutTime') == '624'
    page.locator('#cutRanges button').last.tap()
    page.locator('#cutSlider').press('End')
    assert page.input_value('#cutSlider') == '91' and page.is_disabled('#cutNext')
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#reachStandard')
    assert page.is_hidden('#cutStudy') and page.is_visible('#reachStudy')
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#pritok')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#cutStudy') and page.get_attribute('#reachGhost', 'aria-pressed') == 'true'
    assert page.get_attribute('#cutSlider', 'min') == '4' and page.is_disabled('#cutPrev')
    assert '+219,42' in page.inner_text('#cutData') and '+3,04' in page.inner_text('#cutData')
    assert page.locator('#cutTime option').count() == 13
    page.tap('#cutNext')
    assert '+4,26' in page.inner_text('#cutData') and 'zvětšil' in page.inner_text('#cutResult')
    page.locator('#cutRanges button').nth(2).tap()
    assert '+5,25' in page.inner_text('#cutData') and 'zmenšil' in page.inner_text('#cutResult')
    page.tap('#cutJourneys summary')
    page.locator('#cutDrive button').nth(1).tap()
    assert page.input_value('#cutTick') == '590'
    page.tap('#cutEarlier')
    assert '20,014' in page.inner_text('#cutDrive')
    page.tap('#cutEdge')
    assert page.input_value('#cutTick') == '584' and '20,0017' in page.inner_text('#cutDrive')
    assert page.locator('#cutDrive .stop').count() == 2
    page.locator('#cutStrides button').nth(1).tap()
    assert '20,0002' in page.inner_text('#cutDrive') and page.locator('#cutDrive .stop').count() == 2
    page.locator('#cutStrides button').last.tap()
    assert '19,9972' in page.inner_text('#cutDrive') and page.locator('#cutDrive .stop').count() == 1
    assert page.input_value('#cutTick') == '584' and page.input_value('#cutSlider') == '65'
    page.tap('#cutWindow summary')
    assert '225,19' in page.inner_text('#cutWindow') and '3,19' in page.inner_text('#cutWindow')
    page.tap('#cutBudget summary')
    assert page.locator('#cutBudget tbody tr').count() == 7
    assert '1846,351' in ''.join(page.inner_text('#cutBudget tr.emphasis').split())
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#cutHow summary')
    assert page.is_visible('#cutGhostHow') and page.is_hidden('#cutShiftHow')
    page.tap('#reachShift')
    assert page.is_hidden('#cutBudget') and page.get_attribute('#cutSlider', 'min') == '0'
    assert '-5,44' in page.inner_text('#cutData')
    page.tap('#reachGhost')
    assert page.is_visible('#cutBudget') and page.is_hidden('#cutBudget table')
    assert page.locator('#cutTime option').count() == 13 and page.is_disabled('#cutPrev')
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#spojeni')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#joinStudy') and page.is_hidden('#cutStudy') and page.is_hidden('#reachStudy')
    assert page.get_attribute('#reachJoin', 'aria-pressed') == 'true'
    assert page.input_value('#joinCase') == 'mixed' and page.input_value('#joinTick') == '720'
    assert '1843,109' in ''.join(page.inner_text('#joinNet').split())
    assert '1,334' in page.inner_text('#joinBack') and page.is_disabled('#joinNext')
    page.locator('#joinTimes button').first.tap()
    assert page.is_disabled('#joinPrev') and '0,000' in page.inner_text('#joinFwd')
    page.tap('#joinNext')
    assert page.input_value('#joinTick') == '1'
    page.locator('#joinTimes button').nth(2).tap()
    page.tap('#joinPanels [aria-controls="joinGauges"]')
    assert '9,03 mm' in page.inner_text('#joinDelta') and page.is_hidden('#joinVolume')
    page.tap('#joinPanels [aria-controls="joinTrips"]')
    assert page.input_value('#joinStart') == '590' and '19,9970' in page.inner_text('#joinTrips')
    assert '0,030 mm' in page.inner_text('#joinMargin') and '14 z 61' in page.inner_text('#joinDiff')
    page.tap('#joinEarlier')
    assert page.locator('#joinTrips .stop').count() == 1
    page.tap('#joinFirst')
    assert page.locator('#joinTrips .pass').count() == 2
    page.select_option('#joinCase', 'replay')
    assert page.input_value('#joinTick') == '611' and page.input_value('#joinStart') == '590'
    assert page.locator('#joinTrips th').filter(has_text='Záznam').count() == 1
    page.locator('#joinStart').press('Home')
    for _ in range(44):
        page.locator('#joinStart').press('ArrowRight')
    assert '20,0017' in page.inner_text('#joinTrips')
    page.select_option('#joinSample', '2')
    assert '19,9972' in page.inner_text('#joinTrips')
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#joinPanels [aria-controls="joinVolume"]')
    assert 'Přes hráz' in page.inner_text('#joinVolume')
    page.tap('#reachGhost')
    assert page.is_hidden('#joinStudy') and page.is_visible('#cutStudy')
    page.tap('#reachJoin')
    assert page.input_value('#joinCase') == 'mixed' and page.input_value('#joinSample') == '0'
    page.tap('#dismiss')
    assert page.evaluate("!playing && m[0]===0")
    page.goto('about:blank')
    page.goto(url+'#zjemneni')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.input_value('#joinCase') == 'local' and page.is_visible('#placePerf')
    assert page.is_hidden('#joinClock') and page.is_hidden('#joinFlow')
    assert '401408' in ''.join(page.inner_text('#placePerf').split())
    assert '266240' in ''.join(page.inner_text('#placePerf').split())
    assert '33,7 %' in page.inner_text('#placeSummary')
    total = page.inner_text('#placeBase')
    page.select_option('#placePeriod', '72')
    assert page.inner_text('#placeBase') != total
    page.select_option('#placePeriod', '0')
    assert page.inner_text('#placeBase') == total
    page.tap('#joinPanels [aria-controls="joinGauges"]')
    assert page.input_value('#joinTick') == '611' and page.is_visible('#placeTime')
    assert '48 m' in page.inner_text('#joinGauges') and '−7,69 mm' in page.inner_text('#joinDelta')
    page.locator('#joinTimes button').nth(1).tap()
    assert page.input_value('#joinTick') == '175' and '−132,04 mm' in page.inner_text('#joinDelta')
    page.tap('#joinPanels [aria-controls="joinVolume"]')
    page.locator('#joinTimes button').first.tap()
    assert page.is_disabled('#joinPrev') and '0,000' in page.inner_text('#joinNote')
    page.locator('#joinTimes button').last.tap()
    assert '2408,089' in ''.join(page.inner_text('#joinVolume').split())
    page.tap('#joinPanels [aria-controls="joinTrips"]')
    assert page.is_hidden('#joinClock') and page.input_value('#joinStart') == '578'
    assert '20,7572' in page.inner_text('#joinTrips') and '19,9792' in page.inner_text('#joinTrips')
    assert '12 z 61' in page.inner_text('#joinDiff') and '0,208 mm' in page.inner_text('#joinMargin')
    assert page.locator('#joinTrips .pass').count() == page.locator('#joinTrips .stop').count() == 1
    page.tap('#joinLater')
    page.tap('#joinFirst')
    assert page.locator('#joinTrips tbody tr').nth(1).locator('td').last.inner_text() == 'Projede'
    page.tap('#joinEarlier')
    assert page.locator('#joinTrips tbody tr').nth(1).locator('td').last.inner_text() == 'Zastaví'
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.select_option('#joinCase', 'replay')
    assert page.is_visible('#joinClock') and page.is_visible('#joinTrips')
    page.select_option('#joinCase', 'local')
    page.tap('#placePick')
    page.select_option('#joinCase', 'mixed')
    assert page.is_hidden('#placePick') and page.is_visible('#joinVolume') and page.is_visible('#joinFlow')
    page.select_option('#joinCase', 'local')
    assert page.is_visible('#placePerf') and page.is_hidden('#joinVolume')
    page.tap('#joinHow summary')
    assert page.is_visible('#placeHelp') and page.is_hidden('#joinHelp')
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#reference')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.input_value('#joinCase') == 'uniform' and page.is_visible('#refBand')
    assert page.input_value('#joinStart') == '578' and page.is_hidden('#joinClock')
    assert page.locator('#refTracks .refLine i').count() == 183
    assert page.locator('#refTracks .mark').count() == 3
    assert page.evaluate('''() => Array.from(by('refTracks').children).filter(r=>r.childElementCount)
        .every(r=>r.children.length===61 && Array.from(r.children).every((c,j)=>
          c.offsetWidth>1 && (!j || c.getBoundingClientRect().x>r.children[j-1].getBoundingClientRect().x)))''')
    assert '20,9571' in page.inner_text('#joinTrips') and '56 / 61' in page.inner_text('#joinTrips')
    assert '44 / 61' in page.inner_text('#joinTrips') and '12 sporných' in page.inner_text('#joinDiff')
    assert 'dalších 5' in page.inner_text('#joinDiff')
    page.tap('#refNext')
    assert page.input_value('#joinStart') == '579'
    page.locator('#refTracks .refLine').first.locator('i').nth(50).tap()
    assert page.input_value('#joinStart') == '590'
    assert page.locator('#joinTrips .pass').count() == 2 and '3,187 mm' in page.inner_text('#joinMargin')
    page.tap('#joinFirst')
    assert page.input_value('#joinStart') == '595' and '0,257 mm' in page.inner_text('#joinMargin')
    assert page.locator('#joinTrips .pass').count() == 3
    page.tap('#joinEarlier')
    assert '20,0487' in page.inner_text('#joinTrips')
    page.select_option('#joinSample', '2')
    assert '20,0432' in page.inner_text('#joinTrips')
    page.tap('#refNext')
    assert page.input_value('#joinStart') == '578'
    page.tap('#joinPanels [aria-controls="joinGauges"]')
    assert page.input_value('#joinTick') == '611' and '86,06' in page.inner_text('#joinGauges')
    assert '−1,65 mm' in page.inner_text('#joinDelta') and '−9,34 mm' in page.inner_text('#joinDelta')
    page.locator('#joinTimes button').last.tap()
    page.tap('#joinPanels [aria-controls="joinVolume"]')
    assert '1357,40' in ''.join(page.inner_text('#joinVolume').split())
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#joinHow summary')
    assert page.is_visible('#refHelp') and page.is_hidden('#placeHelp') and page.is_hidden('#joinHelp')
    page.select_option('#joinCase', 'local')
    assert page.is_visible('#placePerf') and page.is_hidden('#refBand')
    page.select_option('#joinCase', 'uniform')
    assert page.is_visible('#refBand') and page.is_hidden('#placePerf')
    page.select_option('#joinCase', 'mixed')
    assert page.is_visible('#joinFlow') and page.is_hidden('#refNext') and page.is_hidden('#refHelp')
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#hraz')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.input_value('#joinCase') == 'upstream' and page.is_visible('#approachHeader')
    assert page.input_value('#joinStart') == '590' and page.is_hidden('#joinClock')
    assert page.is_visible('#placePick') and page.is_hidden('#refHeader')
    assert page.locator('#refTracks b').all_text_contents() == ['Za', 'Před', 'Celá']
    assert page.locator('#refTracks .refLine i').count() == 183
    assert '56 / 61' in page.inner_text('#joinTrips') and '3,187 mm' in page.inner_text('#joinMargin')
    assert '57 / 61' in page.inner_text('#joinTrips') and '1 z 5' in page.inner_text('#joinDiff')
    page.tap('#refNext')
    assert page.input_value('#joinStart') == '591'
    page.tap('#joinFirst')
    assert page.input_value('#joinStart') == '595' and '0,257 mm' in page.inner_text('#joinMargin')
    page.select_option('#joinSample', '2')
    assert '57 / 61' in page.inner_text('#joinTrips')
    page.select_option('#joinCase', 'uniform')
    assert page.is_hidden('#placePick') and page.is_hidden('#approachHeader')
    assert page.locator('#refTracks b').all_text_contents() == ['4 m', '48 m', 'Celá']
    assert page.locator('#refTracks .refLine').nth(1).locator('i.halt').count() == 38
    page.select_option('#joinCase', 'upstream')
    assert page.locator('#refTracks .refLine').nth(1).locator('i.halt').count() == 51
    page.tap('#placePick')
    assert page.is_hidden('#joinClock') and 'delší' in page.inner_text('#placeSaving')
    assert '425984' in ''.join(page.inner_text('#placePerf').split())
    assert page.inner_text('#placeB') == 'Před hrází'
    total = page.inner_text('#placeLocal')
    page.select_option('#placePeriod', '12')
    assert total != page.inner_text('#placeLocal')
    page.select_option('#joinCase', 'local')
    assert page.inner_text('#placeB') == 'Od 48 m' and 'kratší' in page.inner_text('#placeSaving')
    page.select_option('#joinCase', 'upstream')
    page.tap('#joinPanels [aria-controls="joinGauges"]')
    assert '85,89' in page.inner_text('#joinGauges') and 'před hrází' in page.inner_text('#joinDelta')
    page.locator('#joinTimes button').nth(1).tap()
    assert '26,15' in page.inner_text('#joinGauges')
    page.tap('#joinPanels [aria-controls="joinVolume"]')
    page.locator('#joinTimes button').last.tap()
    assert '1353,49' in ''.join(page.inner_text('#joinVolume').split())
    page.tap('#joinHow summary')
    assert page.is_visible('#approachHelp') and page.is_visible('#timingHelp') and page.is_hidden('#placeHelp')
    assert page.evaluate("by('comparison').scrollWidth <= by('comparison').clientWidth")
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#krok')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.input_value('#joinCase') == 'fixed' and page.input_value('#clockMode') == 'fixed'
    assert page.input_value('#joinStart') == '590' and '20,0056' in page.inner_text('#joinTrips')
    assert '3,094 mm' in page.inner_text('#joinMargin') and 'žádné z 61' in page.inner_text('#clockDiff')
    page.tap('#refNext')
    assert page.input_value('#joinStart') == '591' and page.locator('#joinTrips .pass').count() == 2
    page.select_option('#clockMode', 'upstream')
    assert '19,9444' in page.inner_text('#joinTrips')
    page.tap('#placePick')
    page.select_option('#placePeriod', '24')
    page.select_option('#clockMode', 'fixed')
    assert page.input_value('#placePeriod') == '24' and page.is_visible('#placePerf')
    assert '28800' in ''.join(page.inner_text('#placePerf').split())
    page.tap('#joinPanels [aria-controls="joinTrips"]')
    page.tap('#joinFirst')
    assert page.input_value('#joinStart') == '595' and '19,9619' in page.inner_text('#joinTrips')
    page.select_option('#joinCase', 'uniform')
    assert page.is_hidden('#waterClock') and '19,9743' in page.inner_text('#joinTrips')
    page.tap('#dismiss')
    page.goto('about:blank')
    page.goto(url+'#podjezd')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#underpass') and page.input_value('#rainTime') == '150'
    assert page.inner_text('#rainVolume') == '18,00 m³' and page.inner_text('#rainFinal') == '9,00 m³'
    assert page.inner_text('#rainDuration') == '150,0 s' and page.inner_text('#rainDepth') == '3,00 cm'
    page.tap('#rainSave')
    page.select_option('#rainCase', '0')
    for rate, total in [('0','27,00'),('30','18,00'),('60','9,00')]:
        page.select_option('#rainPipe', rate)
        assert page.inner_text('#rainFinal') == total+' m³'
    page.select_option('#rainCase', '2')
    dry = page.inner_text('#rainPeak')
    page.select_option('#rainCase', '3')
    assert dry != page.inner_text('#rainPeak')
    page.tap('#rainRiver')
    high = page.inner_text('#rainPeak')
    page.tap('#rainValve')
    assert page.inner_text('#rainPeak') != high
    page.tap('#rainPump')
    page.tap('#rainPlay')
    page.wait_for_function("Number(by('rainTime').value)>150")
    page.tap('#rainLoad')
    assert page.input_value('#rainCase') == '1' and page.input_value('#rainTime') == '150'
    assert page.get_attribute('#rainRiver', 'aria-pressed') == 'false'
    page.tap('#underpass summary')
    assert '0,000 m³' in page.inner_text('#rainLedger')
    assert page.evaluate("by('underpass').scrollWidth <= by('underpass').clientWidth")
    page.tap('#closeRain')
    assert page.evaluate("!playing && m[0]===0 && sim.underpass(42,0,0,0,0)===0")
    page.goto('about:blank')
    page.goto(url+'#koleje')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#tracksLab') and page.inner_text('#trackCapacity') == '400,0 l'
    assert page.inner_text('#trackHeights') == '6,00 / 0,00 cm'
    page.tap('#trackSave')
    page.tap('#trackLink')
    assert page.inner_text('#trackHeights') == '3,00 / 3,00 cm'
    assert page.text_content('#trackLV') == page.text_content('#trackRV') == '75,0 l'
    page.select_option('#trackSoil','0')
    assert page.inner_text('#trackSpill') == '84,0 l'
    page.tap('#trackLoad')
    assert page.inner_text('#trackHeights') == '6,00 / 0,00 cm'
    assert page.evaluate("by('tracksLab').scrollWidth <= by('tracksLab').clientWidth")
    page.tap('#tracksClose')
    assert page.evaluate("!playing && m[0]===0")
    page.goto('about:blank')
    page.goto(url+'#vlna')
    page.wait_for_selector('body[data-ready="true"]')
    assert page.is_visible('#bpWaveModes') and page.get_attribute('#bpSynced', 'aria-pressed') == 'true'
    assert page.input_value('#bypassTick') == '576'
    page.tap('#dismiss')
    assert page.is_hidden('#comparison') and page.evaluate("!playing && m[0]===0")
    page.close()

    # A browser with storage blocked must still support the in-memory slot.
    page = browser.new_page()
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.set_content(html.read_text(encoding='utf-8'))
    page.wait_for_selector('body[data-ready="true"]')
    page.evaluate("by('open').click();by('play').click()")
    moving = advance(5)
    page.click('#save')
    assert 'jen do zavření' in page.inner_text('#notice')
    page.click('#reset')
    page.click('#restore')
    assert page.evaluate('m') == moving and advance(15)[8] == 1
    assert not errors, errors
    browser.close()
    server.shutdown()
    print('OK: gate, breach, three grids, local 12.5 cm, bed and time controls, comparison, budget, drive sweep, forecast, resolution sensitivity, 12.5 cm valley, synchronized bypass readings, terrain comparison, wave replay, reach profiles, shifted inlet, ghost cells, coupled grids, paired placement, uniform reference, upstream dam, fixed clock, underpass, tracks, culvert, storage, files, touch and layout')
