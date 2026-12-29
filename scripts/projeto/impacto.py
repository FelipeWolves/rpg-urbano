"""Análise consultiva do LOBO. Nunca grava aceites ou altera referências."""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UE = 'experiments/unreal/RpgEngineProbe/'
DLL = UE + 'Binaries/Win64/UnrealEditor-RpgEngineProbe.dll'
OUT = Path('build/impacto')
MODES = ('Editor', 'Windows', 'Virtual', 'S23')
GROUPS = ('Abertura', 'Hub', 'Terminal', 'Atlas', 'Historia', 'Combate',
          'Classico', 'PvE', 'Inventario', 'Vitrine', 'Audio', 'Games', 'Save')
# Componentes compartilhados e consumidores indiretos. Não inferir pelo nome de uma versão.
USES = {
    'Base': GROUPS,
    'Elenco': ('Atlas', 'Combate', 'Vitrine'),
    'Combate': ('Classico', 'PvE', 'Historia'),
    'Inventario': ('Combate', 'Save', 'Atlas'),
    'Save': ('Historia', 'Inventario'),
    'Audio': ('Abertura', 'Combate', 'Vitrine', 'Games', 'Hub'),
    'Terminal': ('Historia', 'Vitrine', 'PvE'),
    'Abertura': ('Hub',),
}
MODULES = {
    'probeplazaweather': 'Hub', 'probehub3d': 'Hub', 'hub_style': 'Hub',
    'probehub': 'Base', 'probearena': 'Base', 'probecastmodels': 'Elenco',
    'probeatlas': 'Atlas', 'atlas': 'Atlas', 'probeattackanimation': 'Combate',
    'probeinventory': 'Inventario', 'probeequipment': 'Inventario',
    'probeterminal': 'Terminal', 'probegames': 'Games', 'probemedia': 'Audio',
    'probecredits': 'Abertura', 'probestoryshelf': 'Historia',
    'probestoryvideo': 'Historia', 'probetutorial': 'Historia',
    'probegalleryconfig': 'Vitrine', 'bossgallerywidget': 'Vitrine',
    'battle': 'Combate', 'battle_presentation': 'Combate', 'arena_layout': 'Combate',
    'ability_profile': 'Combate', 'reference_encounter': 'Combate',
    'pve': 'PvE', 'shared_boss': 'PvE', 'pve_visual': 'PvE',
    'parallel': 'PvE', 'sequential': 'PvE', 'team_selection': 'Combate',
    'startup_presentation': 'Abertura', 'save_game': 'Save',
    'save_store_windows': 'Save', 'tutorial': 'Historia',
}


def affected(*starts):
    todo, seen = list(starts), set()
    while todo:
        name = todo.pop()
        if name not in seen:
            seen.add(name)
            todo.extend(USES.get(name, ()))
    return seen.intersection(GROUPS)


def classify(path, env):
    """None = dependência incerta. () = sem impacto funcional nesse recorte."""
    p = path.lower()
    if p.startswith('docs/') or p.endswith('.md'):
        return ()
    if p.startswith(UE.lower()):
        p = p[len(UE):]
        if p == 'rpgengineprobe.png':
            return ('Abertura',) if env == 'Editor' else ()
        if p.startswith('build/windows/') and p.endswith('.ico'):
            return ('Abertura',) if env == 'Windows' else ()
        if p.startswith('build/android/') and p.endswith('.png'):
            return ('Abertura',) if env in ('S23', 'Virtual') else ()
        if p.startswith(('build/android/', 'config/android/')):
            return ('Base',) if env in ('Virtual', 'S23') else ()
        if p.startswith(('build/windows/', 'config/windows/')):
            return ('Base',) if env in ('Windows', 'Editor') else ()
        if p.startswith(('build/ios/', 'config/ios/')):
            return ()
        if p.startswith(('plugins/', 'config/', 'content/ui/')) or p.endswith(('.uproject', '.cs')):
            return ('Base',)
        if p.startswith('content/characters/'):
            return ('Elenco',)
        if p.startswith('content/hub/terminalkit/'):
            return ('Terminal', 'Hub')
        if p.startswith(('content/hub/', 'content/editablehub.', 'content/prototypehub.')):
            return ('Hub',)
        if p.startswith('content/battlearena.'):
            return ('Combate',)
        if p.startswith('content/audio/'):
            return ('Audio',)
        p = p.removeprefix('content/presentation/')
    if p.startswith(('source/', 'src/', 'include/')):
        module = MODULES.get(Path(p).stem)
        return (module,) if module else ('Base',)
    if p == 'engine/build/build.version' or p.startswith(('app/', 'scripts/builds/')) or p.endswith(('.uplugin', '.uproject', '.ini')):
        return ('Base',)
    if p.startswith('data/presentation/catalogo_equipamentos_'):
        return ('Inventario',)
    if p.startswith(('data/presentation/startup.', 'data/presentation/hub-resources.',
                     'assets/runtime/hub/logo-lobo.', 'entregas/05-hub-identidade-e-arte2d/recebidos/icone - jogo.')):
        return ('Abertura',)
    if p.startswith('assets/runtime/hub/terminal'):
        return ('Terminal', 'Hub')
    if p.startswith('assets/runtime/story/'):
        return ('Historia',)
    if p.startswith('assets/runtime/video/'):
        return ('Historia', 'Abertura')
    if p.startswith('assets/runtime/pub/'):
        return ('Hub',)
    if p.startswith(('assets/runtime/hub/', 'assets/runtime/battle/')):
        return ('Hub',) if '/hub/' in p else ('Combate',)
    if p.startswith(('assets/runtime/ui/', 'assets/runtime/fonts/', 'data/presentation/ui-')):
        return ('Base',)
    if p.startswith(('data/presentation/bola-', 'data/presentation/story-', 'data/presentation/retratos-')):
        return ('Historia',)
    if p.startswith('data/encounters/'):
        return ('Combate',)
    if p.startswith('scripts/unreal/'):
        script = Path(p).stem
        if script.startswith(('conferir-atlas', 'validar-malhas-atlas', 'exportar-malhas-atlas',
                              'exportar-contatos', 'mapear-rigs', 'marcha', 'laboratorio')):
            return ('Elenco',)
        if script.startswith(('testar-chefe', 'validar-chefe', 'importar-chefe')):
            return ('PvE', 'Vitrine')
        if script.startswith(('capturar-arena', 'testar-equipes', 'testar-frentes')):
            return ('Combate',)
        if script.startswith(('identidade', 'testar-abertura')):
            return ('Abertura',)
        if script.startswith(('testar-inventario', 'testar-resultados')):
            return ('Inventario',)
        if script == 'testar-terminal':
            return ('Terminal',)
        if script in ('localizar', 'iniciar'):
            return ('Base',)
    if p.startswith(('version_pre_alfa_', 'abrir-')) and p.endswith('.cmd'):
        return ('Abertura',) if env in ('Editor', 'Windows') else ()
    if p == 'scripts/projeto/impacto.py':
        return None
    if p.startswith(('scripts/projeto/', 'scripts/regulatorio/')) or p in ('scripts/central.ps1', 'scripts/central.cmd'):
        return ()
    return None


def git(*args):
    return subprocess.run(['git', '-c', 'core.safecrlf=false', '-C', str(ROOT), *args], check=True,
                          stdout=subprocess.PIPE).stdout.decode('utf-8').strip('\n')


def paths(*args):
    return set(filter(None, git(*args).split('\0')))


def digest(file):
    if file.is_symlink() or not file.is_file():
        raise ValueError('Arquivo não regular ou ausente: ' + file.name)
    before = file.stat()
    with file.open('rb') as fp:
        result = hashlib.file_digest(fp, 'sha256').hexdigest()
    after = file.stat()
    if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
        raise ValueError('Arquivo alterado durante a leitura. Repita a captura.')
    return result


def inventory():
    tracked = paths('ls-files', '-z', '--cached')
    new = paths('ls-files', '-z', '--others', '--exclude-standard')
    extra = paths('ls-files', '-z', '-oi', '--exclude-standard', '--',
                  'assets/runtime', 'data', UE+'Content', UE+'Config', UE+'Source',
                  UE+'Plugins', UE+'Build', UE+'RpgEngineProbe.png')
    return tracked, new, {p for p in extra if not p.lower().endswith('.log')}


def snapshot(env, package=None, version=None, code=None):
    head = git('rev-parse', 'HEAD')
    if git('ls-files', '-u'):
        raise ValueError('Resolva conflitos antes de identificar a revisão.')
    tracked, new, extra = inventory()
    inputs, stamps = {}, {}
    for p in sorted(tracked | new | extra):
        file = ROOT / p
        if not file.exists() and p in tracked:
            continue
        if not file.resolve().is_relative_to(ROOT):
            raise ValueError('Entrada fora do projeto.')
        stat = file.stat()
        stamps[file] = (stat.st_size, stat.st_mtime_ns)
        inputs[p] = digest(file)
    artifact = ROOT / DLL if env == 'Editor' else package
    build = digest(artifact) if artifact and artifact.exists() else None
    if package and not build:
        raise ValueError('Pacote ausente.')
    if git('rev-parse', 'HEAD') != head or inventory() != (tracked, new, extra):
        raise ValueError('A árvore mudou durante a leitura. Repita a captura.')
    for file, stamp in stamps.items():
        stat = file.stat()
        if (stat.st_size, stat.st_mtime_ns) != stamp:
            raise ValueError('A árvore mudou durante a leitura. Repita a captura.')
    if env == 'Editor':
        for parent in Path(sys.executable).parents:
            if parent.name == 'Engine':
                inputs['Engine/Build/Build.version'] = digest(parent / 'Build/Build.version')
                break
    return dict(schema=1, ambiente=env, revisao=head, arquivos=inputs, build=build,
                versao=version, versionCode=code, data=datetime.now(timezone.utc).isoformat(),
                locais=len(extra), novos=len(new))


def compare(old, current):
    if old['ambiente'] != current['ambiente']:
        raise ValueError('Ambientes diferentes. Não transferir validações.')
    a, b = old['arquivos'], current['arquivos']
    return sorted(p for p in a.keys() | b.keys() if a.get(p) != b.get(p))


def limits(old, current):
    doubts = []
    if current['ambiente'] == 'Windows':
        doubts.append('Hash do EXE não cobre arquivos externos do pacote')
    if current['ambiente'] == 'Editor' and 'Engine/Build/Build.version' not in current['arquivos']:
        doubts.append('Versão da engine não identificada')
    if not old['build'] or not current['build']:
        doubts.append('Compilação não identificada')
    elif any(old[k] != current[k] for k in ('build', 'versao', 'versionCode')):
        doubts.append('Identificação da compilação mudou. Conferir vínculo com as fontes.')
    return doubts


def analyze(changed, env, doubts=()):
    causes = {group: [] for group in GROUPS}
    unknown = list(doubts)
    for p in changed:
        components = classify(p, env)
        if components is None:
            unknown.append(p)
        else:
            for group in affected(*components):
                causes[group].append(p)
    return {group: {'acao': 'Retestar' if items else 'Revisar' if unknown else 'Sem impacto mapeado',
                    'causas': items} for group, items in causes.items()}, unknown


def encoded(data):
    return json.dumps(data, ensure_ascii=False, sort_keys=True, indent=2).encode('utf-8')


def folder():
    path = ROOT / OUT
    if path.resolve() != path or git('ls-files', '--', str(OUT)):
        raise ValueError('Destino deve ser local, sem links e fora do índice.')
    git('check-ignore', '-q', '--', 'build/impacto/amostra.json')
    return path


def load_reference(ref):
    if not re.fullmatch('[a-f0-9]{24}', ref):
        raise ValueError('Identificador inválido.')
    file = folder() / (ref + '.json')
    if file.is_symlink():
        raise ValueError('Referência inválida.')
    data = file.read_bytes()
    if hashlib.sha256(data).hexdigest()[:24] != ref:
        raise ValueError('Referência alterada.')
    value = json.loads(data)
    if value.get('schema') != 1 or not value.get('arquivos'):
        raise ValueError('Referência incompleta.')
    return value


def record(args):
    if args.gravar or args.pacote or args.versao or args.codigo or args.historico or not args.referencia:
        raise ValueError('Registre somente sobre uma referência existente.')
    old = load_reference(args.referencia)
    if old['ambiente'] != args.ambiente or not old.get('build'):
        raise ValueError('Exige o mesmo ambiente e compilação identificada.')
    entry = {'referencia': args.referencia, 'ambiente': args.ambiente,
             'dataRegistro': datetime.now(timezone.utc).isoformat()}
    for key in ('area', 'caso', 'tipo', 'resultado', 'responsavel', 'evidencia'):
        value = (getattr(args, key) or '').strip()
        if not value or len(value) > 240 or not value.isprintable():
            raise ValueError('Campo de registro ausente ou inválido: ' + key)
        entry[key] = value
    data = encoded(entry)
    name = hashlib.sha256(data).hexdigest()[:24]
    with (folder() / ('teste-' + name + '.json')).open('xb') as file:
        file.write(data)
    print(f'Resultado informado: {name}. Não altera os aceites oficiais.')
    return 0


def history(env):
    latest = {}
    for file in sorted(folder().glob('teste-*.json')):
        if file.is_symlink():
            raise ValueError('Registro inválido.')
        data = file.read_bytes()
        if hashlib.sha256(data).hexdigest()[:24] != file.stem[6:]:
            raise ValueError('Registro alterado.')
        item = json.loads(data)
        if item['ambiente'] != env:
            continue
        ref = load_reference(item['referencia'])
        if ref['ambiente'] != env:
            raise ValueError('Referência incompatível.')
        key = (item['area'], item['tipo'], item['caso'])
        if key not in latest or latest[key]['dataRegistro'] < item['dataRegistro']:
            latest[key] = item
    return latest


def run(args):
    env = args.ambiente
    package = args.pacote
    if args.resultado:
        return record(args)
    if any((args.area, args.caso, args.tipo, args.responsavel, args.evidencia)):
        raise ValueError('Campos de teste exigem resultado explícito.')
    if args.historico:
        if any((args.gravar, args.base, args.referencia, args.versao, args.codigo, package)):
            raise ValueError('Histórico só recebe o ambiente.')
        items = history(env)
        print(f'{env} | {len(items)} últimos resultados por área, tipo e caso')
        for key, item in sorted(items.items()):
            print(' | '.join((*key, item['resultado'], item['referencia'], item['dataRegistro'])))
        return 0
    if (package or args.versao or args.codigo) and not (args.gravar or args.referencia):
        raise ValueError('Pacote requer captura ou comparação com referência.')
    if env == 'Editor' and (package or args.codigo or args.versao):
        raise ValueError('Editor usa a DLL local, sem parâmetros de pacote.')
    if env != 'Editor' and (args.gravar or args.referencia):
        if not package or not args.versao or (env != 'Windows' and not args.codigo):
            raise ValueError('Informe pacote, versão e, para APK, versionCode.')
    if package and package.suffix.lower() != ('.exe' if env == 'Windows' else '.apk'):
        raise ValueError('Pacote incompatível com o ambiente.')
    if args.codigo is not None and (args.codigo < 1 or env == 'Windows'):
        raise ValueError('versionCode só para Android, positivo.')
    doubts = []
    old = load_reference(args.referencia) if args.referencia else None
    if old and old['ambiente'] != env:
        raise ValueError('Referência de outro ambiente.')
    current = snapshot(env, package, args.versao, args.codigo) if old or args.gravar else None
    if old:
        base = old['revisao']
        changed = compare(old, current)
        doubts = limits(old, current)
    else:
        if args.base and not re.fullmatch('[a-fA-F0-9]{7,40}', args.base):
            raise ValueError('Informe o SHA do commit base.')
        base = git('rev-parse', '--verify', (args.base or 'HEAD')+'^{commit}')
        changed = sorted(paths('diff', '--name-only', '--no-renames', '-z', base, '--') |
                         paths('ls-files', '-z', '--others', '--exclude-standard'))
        doubts.append('Base Git sem identificação dos binários e recursos ignorados')
    report, unknown = analyze(changed, env, doubts)
    print(f'{env} | {base[:10]} → {git("rev-parse","--short=10","HEAD")} + estado local | {len(changed)} diferenças')
    for action in ('Retestar', 'Revisar', 'Sem impacto mapeado'):
        groups = [g for g, item in report.items() if item['acao'] == action]
        if groups:
            print(action + ': ' + ', '.join(groups))
    examples = sorted(set(p for item in report.values() for p in item['causas']))
    for p in examples[:3]:
        print('  ' + p + ' → ' + ', '.join(classify(p, env)))
    if doubts:
        print('Limite: ' + '; '.join(doubts))
    if len(unknown) > len(doubts):
        print(f'{len(unknown)-len(doubts)} caminhos sem regra. Revisar dependências indiretas.')
    if args.gravar:
        out = folder()
        out.mkdir(parents=True, exist_ok=True)
        data = encoded(current)
        ref = hashlib.sha256(data).hexdigest()[:24]
        with (out / (ref+'.json')).open('xb') as f:
            f.write(data)
        with (out / (ref+'-impacto.json')).open('xb') as f:
            f.write(encoded(dict(base=base, referencia=args.referencia, atual=ref, ambiente=env,
                                 areas=report, revisar=unknown, diferencas=changed)))
        print(f'Referência local: {ref} | build: {(current["build"] or "não identificada")[:16]}')
    print('Triagem de insumos. Não comprova execução nem concede aceite.')
    return 2 if unknown or any(item['causas'] for item in report.values()) else 0


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--ambiente', choices=MODES, default='Editor')
    src = parser.add_mutually_exclusive_group()
    src.add_argument('--base')
    src.add_argument('--referencia')
    parser.add_argument('--pacote', type=Path)
    parser.add_argument('--versao')
    parser.add_argument('--codigo', type=int)
    parser.add_argument('--gravar', action='store_true')
    parser.add_argument('--historico', action='store_true')
    parser.add_argument('--area', choices=GROUPS)
    parser.add_argument('--tipo', choices=('Visual', 'Funcional', 'Tecnico'))
    parser.add_argument('--caso')
    parser.add_argument('--resultado', choices=('Aprovado', 'Falhou', 'Parcial'))
    parser.add_argument('--responsavel')
    parser.add_argument('--evidencia')
    try:
        sys.exit(run(parser.parse_args()))
    except (ValueError, OSError, KeyError, subprocess.CalledProcessError) as err:
        print(f'Falha na análise: {err}', file=sys.stderr)
        sys.exit(1)
