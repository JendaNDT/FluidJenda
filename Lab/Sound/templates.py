"""Build six mono source waves and declarative wiring recipes for MetaSound Sources."""
import json
import math
from pathlib import Path
import struct
import sys
import wave

root = Path(sys.argv[1])
output = root/'MetaSounds'
output.mkdir(exist_ok=True)
rate = 48000
# Source windows in milliseconds. Use a short overlap for the continuous sounds.
windows = [
    ('Drop', 'rain', 500, 565, 0),
    ('Foot', 'walk', 1000, 1390, 0),
    ('Brook', 'stream', 1000, 2900, 40),
    ('Fall', 'weir', 3900, 6400, 40),
    ('Pour', 'pitcher', 450, 1350, 30),
    ('Boil', 'kettle', 3400, 6200, 40)
]
common = [
    'On Play -> Wave Player (Mono).Play',
    'Wave -> Wave Player (Mono).Wave Asset',
    '12 * log2(max(0.01,FJPitch)) -> Wave Player (Mono).Pitch Shift',
    'Wave Player (Mono).Out Mono -> Biquad (Low Pass).In',
    'FJCutoffHz -> Biquad (Low Pass).Cutoff',
    'Biquad (Low Pass).Out * FJGain * 0.18 -> Stereo Panner.In',
    'FJPan -> Stereo Panner.Pan Amount',
    'Stereo Panner.Out Left -> Out Left',
    'Stereo Panner.Out Right -> Out Right'
]
graph = {
    'format': 'FluidJenda recipe v1',
    'float': dict(FJGain=0, FJPitch=1, FJCutoffHz=13500, FJPan=0,
                  FJWet=0, FJFlow=0, FJImpulse=0, FJAir=0, FJFill=0, FJPower=0),
    'int': dict(FJMaterial=1),
    'one_shot': common + ['Loop = false', 'Wave Player (Mono).On Finished -> On Finished'],
    'continuous': common + ['Loop = true', 'Remove UE.Source.OneShot'],
    'sources': []
}
for slot, (name, case, start, end, overlap) in enumerate(windows):
    with wave.open(str(root/(case+'-120-20')/'audio.wav')) as src:
        assert src.getparams()[:3] == (2, 2, rate)
        src.setpos(start*48)
        data = src.readframes((end-start)*48)
    mono = [(a+b)*.5 for a,b in struct.iter_unpack('<hh',data)]
    n = overlap*48
    if n:
        for i in range(n):
            w = .5-.5*math.cos(math.pi*i/(n-1))
            mono[i-n] = (1-w)*mono[i-n] + w*mono[i]
        mono = mono[n:]
    else:
        for i in range(96):
            mono[-1-i] *= i/95
    peak = max(map(abs, mono))
    assert peak > 0
    signal = [round(x*26214/peak) for x in mono]
    path = output/('FJ_'+name+'.wav')
    with wave.open(str(path),'wb') as dst:
        dst.setparams((1,2,rate,0,'NONE','not compressed'))
        dst.writeframes(struct.pack('<%dh'%len(signal),*signal))
    with wave.open(str(path)) as check:
        assert check.getparams()[:4] == (1,2,rate,(end-start-overlap)*48)
        assert list(struct.unpack('<%dh'%len(signal),check.readframes(len(signal)))) == signal
    graph['sources'].append(dict(slot=slot, source='MS_FJ_'+name, wave=path.name,
                                 template='continuous' if n else 'one_shot',
                                 duration_ms=end-start-overlap))
(output/'metasounds.json').write_text(json.dumps(graph,indent=2)+'\n',encoding='utf-8')
