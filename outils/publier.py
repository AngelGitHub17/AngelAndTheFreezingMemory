#!/usr/bin/env python3
"""publier.py : publication automatique, lancée par .github/workflows/publier.yml.

  plan      la version du Makefile est-elle déjà publiée ? Récupère sinon l'inventaire du dernier jeu complet.
  paquet    fabrique la mise à jour, ou le jeu complet si c'est la première fois ou si elle dépasse la moitié du jeu.
  release   crée la release GitHub avec les fichiers, d'un seul coup (ou complète celle créée à la main sans fichier).

Il faut « gh » (avec GH_TOKEN et GH_REPO), makerom et bannertool."""
import glob, json, os, re, shutil, subprocess, sys
NOM = json.load(open('paquet.json'))['nom']; ETAT = 'build/publication.json'
def gh(*a): return subprocess.run(['gh', *a], check=True, text=True, stdout=subprocess.PIPE).stdout
def version(): return re.search(r'^VERSION:=(\d+\.\d+(?:\.\d)?)\s*$', open('Makefile').read(), re.M)[1]
def cle(v): return tuple(int(x) for x in (v + '.0.0').split('.')[:3])
def sortie(**k):
    for a, b in k.items(): print(f'{a}={b}')
    if os.environ.get('GITHUB_OUTPUT'): open(os.environ['GITHUB_OUTPUT'], 'a').writelines(f'{a}={b}\n' for a, b in k.items())
def nouveautes(v):
    m = re.search(rf'^## {re.escape(v)}\s*\n(.*?)(?=^## |\Z)', open('NOUVEAUTES.md').read(), re.M | re.S)
    return m[1].strip() if m else ''

def plan():
    v = version(); rel = [r for p in json.loads(gh('api', '--paginate', '--slurp', f"repos/{os.environ['GH_REPO']}/releases?per_page=100")) for r in p]
    pub = [r for r in rel if not r['draft'] and re.fullmatch(r'v\d+\.\d+(\.\d)?', r['tag_name'])]
    deja = [r for r in pub if r['tag_name'] == 'v' + v]; pub = [r for r in pub if r not in deja]
    if any(a['name'].endswith('.cia') for r in deja for a in r['assets']):
        print(f"::notice::La version {v} existe déjà : rien à publier. Pour en publier une, change VERSION dans le Makefile."); return sortie(publier='false')
    if pub and cle(v) <= max(cle(r['tag_name'][1:]) for r in pub): sys.exit(f'::error::VERSION ({v}) doit être plus grande que la dernière version publiée.')
    if not nouveautes(v): sys.exit(f'::error::Il manque la partie « ## {v} » dans NOUVEAUTES.md.')
    os.makedirs('build', exist_ok=True); base = {}
    for r in sorted(pub, key=lambda r: cle(r['tag_name'][1:]), reverse=True):                     # le dernier jeu complet publié : c'est lui que les joueurs ont
        inv = [a for a in r['assets'] if re.fullmatch(r'base-[\d.]+\.json', a['name'])]; cia = [a for a in r['assets'] if a['name'].endswith('.cia') and not a['name'].endswith('-maj.cia')]
        if inv and cia: gh('release', 'download', r['tag_name'], '-p', inv[0]['name'], '-D', '.', '--clobber'); base = {'fichier': inv[0]['name'], 'taille': cia[0]['size']}; break
    base['existe'] = bool(deja); json.dump(base, open(ETAT, 'w')); print('Dernier jeu complet :', base.get('fichier', 'aucun')); sortie(publier='true')

def paquet():
    v = version(); base = json.load(open(ETAT)); f = lambda g: f"build/{NOM}-{v}{'-maj' if g == 'maj' else ''}.cia"
    genre = 'maj' if base.get('fichier') and json.load(open('paquet.json')).get('maj_natives', True) and not re.search(rf'^COMPLET:={re.escape(v)}\s*$', open('Makefile').read(), re.M) else 'base'; subprocess.run(['bash', 'cia/faire_cia.sh', genre], check=True)
    if genre == 'maj' and os.path.getsize(f('maj')) * 2 > base['taille']:
        print('::notice::La mise à jour dépasse la moitié du jeu : publication du jeu complet.'); os.remove(f('maj')); genre = 'base'; subprocess.run(['bash', 'cia/faire_cia.sh', 'base'], check=True)
    dsx = f'build/{NOM}-{v}.3dsx'; shutil.copy('build/jeu.3dsx', dsx)
    base.update(genre=genre, envoi=[f(genre), dsx] + ([f'base-{v}.json'] if genre == 'base' else [])); json.dump(base, open(ETAT, 'w'))
    for x in base['envoi']: print(f'{x} : {os.path.getsize(x) / 1e6:.1f} Mo')

def release():
    v = version(); e = json.load(open(ETAT)); t = 'v' + v
    aide = ('**Mise à jour** : NounoursStore l\'installe toute seule. À la main, il faut déjà avoir le jeu complet (FBI, fichier `-maj.cia`).' if e['genre'] == 'maj' else
            '**Jeu complet** : à installer avec NounoursStore, ou avec FBI (fichier `.cia`). La sauvegarde est gardée.')
    open('build/notes.md', 'w').write(f'{nouveautes(v)}\n\n{aide}\n\nLe `.3dsx` est pour le Homebrew Launcher.\n')
    if e['existe']:
        for x in reversed(e['envoi']): gh('release', 'upload', t, x, '--clobber')                  # le .cia en dernier : la boutique ne voit la version que complète
        return print(f'::notice::Fichiers ajoutés à la release {t}.')
    for r in json.loads(gh('api', f"repos/{os.environ['GH_REPO']}/releases?per_page=30")):          # brouillon laissé par un envoi interrompu
        if r['draft'] and r['tag_name'] == t and r['author']['login'] == 'github-actions[bot]': gh('api', '-X', 'DELETE', f"repos/{os.environ['GH_REPO']}/releases/{r['id']}")
    gh('release', 'create', t, *e['envoi'], '--target', os.environ['GITHUB_SHA'], '--title', f'Démo {v}', '--notes-file', 'build/notes.md', '--draft')   # brouillon : la boutique ne voit rien tant que l'envoi n'est pas fini
    gh('release', 'edit', t, '--draft=false', '--latest'); print(f'::notice::Version {v} publiée. NounoursStore la trouvera dans les 15 minutes.')

{'plan': plan, 'paquet': paquet, 'release': release}[sys.argv[1]]()
