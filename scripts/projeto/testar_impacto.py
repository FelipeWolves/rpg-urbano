"""Regressão em repositório descartável, sem tocar nas validações reais."""
from argparse import Namespace
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import impacto as imp


class Impacto(unittest.TestCase):
    def test_ceu(self):
        r, unknown = imp.analyze([imp.UE + 'Source/RpgEngineProbe/ProbePlazaWeather.cpp'], 'Editor')
        self.assertFalse(unknown)
        self.assertEqual([k for k, v in r.items() if v['causas']], ['Hub'])
        self.assertEqual(r['Atlas']['acao'], 'Sem impacto mapeado')

    def test_esqueleto(self):
        r, _ = imp.analyze([imp.UE + 'Content/Characters/Elenco/Movimentos/Skeleton.uasset'], 'Editor')
        for group in ('Atlas', 'Combate', 'Vitrine', 'Historia', 'PvE', 'Classico'):
            self.assertEqual(r[group]['acao'], 'Retestar')
        self.assertFalse(r['Games']['causas'])

    def test_engine(self):
        for p in (imp.UE+'RpgEngineProbe.uproject', 'Engine/Build/Build.version', imp.UE+'Plugins/A.uplugin'):
            r, _ = imp.analyze([p], 'S23')
            self.assertTrue(all(item['acao'] == 'Retestar' for item in r.values()))

    def test_desconhecido(self):
        report, unknown = imp.analyze(['externo.bin'], 'Editor')
        self.assertEqual(unknown, ['externo.bin'])
        self.assertTrue(all(item['acao'] == 'Revisar' for item in report.values()))

    def test_plataforma(self):
        p = imp.UE+'Config/Android/AndroidEngine.ini'
        self.assertEqual(imp.classify(p, 'Editor'), ())
        icon = imp.UE+'Build/Windows/Application.ico'
        self.assertEqual(imp.classify(icon, 'Windows'), ('Abertura',))
        self.assertEqual(imp.classify(icon, 'Editor'), ())
        self.assertEqual(imp.classify('scripts/unreal/Testar-Inventario.ps1','Editor'), ('Inventario',))
        self.assertEqual(imp.classify(p, 'S23'), ('Base',))
        with self.assertRaises(ValueError):
            imp.compare({'ambiente':'Virtual'}, {'ambiente':'S23'})

    def test_terminal(self):
        r, _ = imp.analyze([imp.UE+'Content/Presentation/assets/runtime/hub/terminal-multimodal-2d.png'], 'S23')
        for group in ('Hub', 'Terminal', 'Historia', 'Vitrine', 'PvE'):
            self.assertTrue(r[group]['causas'])

    def test_pacotes(self):
        base = dict(ambiente='Virtual', build='abc', versao='0.5.56', versionCode=18)
        self.assertFalse(imp.limits(base, base))
        for key, value in [('build', 'outro'), ('versao', '0.5.57'), ('versionCode', 19), ('build', None)]:
            self.assertTrue(imp.limits(base, dict(base, **{key:value})))
        windows = dict(base, ambiente='Windows', versionCode=None)
        self.assertTrue(imp.limits(windows, windows))

    def test_ciclo_save(self):
        self.assertIn('Combate', imp.affected('Save'))
        self.assertIn('Save', imp.affected('Inventario'))


class Local(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        swap = patch.object(imp, 'ROOT', self.root)
        swap.start()
        self.addCleanup(swap.stop)
        subprocess.run(['git','init','-q',str(self.root)], check=True)
        self.put('.gitignore', '/build/\n**/Content/\n**/Binaries/\n')
        self.put('src/atlas.cpp', 'base')
        self.put(imp.DLL, 'teste')
        self.put(imp.UE+'Content/Characters/model.uasset', 'v1')
        imp.git('add', '.')
        imp.git('-c','user.name=QA','-c','user.email=qa@example.invalid','-c','commit.gpgsign=false',
                'commit','-qm','base')
        self.old = imp.snapshot('Editor')

    def put(self, p, content):
        file = self.root / p
        file.parent.mkdir(exist_ok=True, parents=True)
        file.write_text(content, encoding='utf-8')

    def test_locais(self):
        self.assertEqual([], imp.compare(self.old, imp.snapshot('Editor')))
        self.put('src/atlas.cpp', 'novo')
        imp.git('add','src/atlas.cpp')
        self.put('src/hub_style.cpp', 'ainda sem commit')
        p = imp.UE+'Content/Characters/model.uasset'
        self.put(p, 'v2')
        updated = imp.snapshot('Editor')
        self.assertEqual(set(imp.compare(self.old, updated)), {p, 'src/atlas.cpp','src/hub_style.cpp'})
        (self.root / p).unlink()
        self.assertEqual(imp.compare(updated, imp.snapshot('Editor')), [p])

    def test_historico(self):
        data = imp.encoded(self.old)
        ref = imp.hashlib.sha256(data).hexdigest()[:24]
        path = imp.folder() / (ref + '.json')
        path.parent.mkdir(parents=True)
        path.write_bytes(data)
        args = Namespace(ambiente='Editor',referencia=ref,gravar=False,pacote=None,versao=None,
                         codigo=None,historico=False,area='Atlas',caso='Gib',tipo='Visual',
                         resultado='Aprovado',responsavel='QA',evidencia='exemplo')
        imp.record(args)
        args.resultado='Falhou'
        # Evita empate em relógios de resolução baixa.
        import time
        time.sleep(0.02)
        imp.record(args)
        self.assertEqual(len(list(path.parent.glob('teste-*.json'))), 2)
        self.assertEqual(imp.history('Editor')[('Atlas','Visual','Gib')]['resultado'],'Falhou')
        self.assertFalse(imp.history('S23'))
        args.ambiente='Virtual'
        with self.assertRaises(ValueError):
            imp.record(args)
        path.write_bytes(b'{}')
        with self.assertRaises(ValueError):
            imp.load_reference(ref)


if __name__ == '__main__':
    unittest.main()
