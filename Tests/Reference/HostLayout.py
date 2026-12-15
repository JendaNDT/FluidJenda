"""Portable descriptor sanity checks. UBT, UHT and world tests run separately."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]


class Layout(unittest.TestCase):
    def test_project(self):
        project = json.loads((ROOT/'FluidJendaLab.uproject').read_text())
        self.assertIn(dict(Name='FluidJenda', Enabled=True), project['Plugins'])
        plugin = ROOT/'Plugins/FluidJenda'
        descriptor = json.loads((plugin/'FluidJenda.uplugin').read_text())
        for base, manifest in ((ROOT, project), (plugin, descriptor)):
            for module in manifest['Modules']:
                name = module['Name']
                self.assertEqual(module['Type'], 'Runtime')
                folder = base/'Source'/name
                self.assertIn('class '+name+' : ModuleRules', (folder/(name+'.Build.cs')).read_text())
                self.assertTrue(any('IMPLEMENT_' in p.read_text() for p in (folder/'Private').glob('*.cpp')))
        for suffix in ('','Editor'):
            self.assertTrue((ROOT/f'Source/FluidJendaLab{suffix}.Target.cs').is_file())
        self.assertIn('GlobalDefaultGameMode=/Script/FluidJendaLab.FluidJendaGameMode',
                      (ROOT/'Config/DefaultEngine.ini').read_text())
        self.assertIn('FluidJendaSmoke PASS', (ROOT/'Tools/Start-FluidJenda.ps1').read_text())


if __name__ == '__main__':
    unittest.main()
