"""show.py LIST: fold.py's output with this module's structures and names put in."""
import subprocess, sys, re
from pathlib import Path
H = Path(__file__).resolve().parent
t = subprocess.run([sys.executable, '-B', str(H / 'fold.py'), sys.argv[1]], capture_output=True, text=True)
if t.stderr: print(t.stderr[-600:])
t = t.stdout
t = '\n'.join(l for l in t.split('\n') if not re.match(r'\s+~\w+ [a-d]x = ', l))
F = {}
for l in (H / 'fields.txt').read_text().split('\n'):
    w = l.split()
    if len(w) == 2: F[w[0]] = w[1]
t = re.sub(r'\(L:players\+([^()]*?)\*105\)', r'P[\1]', t)
t = t.replace('players+0x2::P[', 'P[').replace('L:player->', 'player->').replace('players+0x2::(?', 'players+0x2::(?')
t = re.sub(r'(P\[[^]]*\]|player|mage|players\+0x2::\w+\??)->([0-9a-f]+)', lambda m: f'{m[1]}->{F.get(m[2], m[2])}', t)
SP = {0x9f: 'mana', 0xa1: 'time', 0xa3: 'level', 0xa5: 'msg', 0xa7: 'type', 0xa9: 'num'}
t = re.sub(r'D_(9f|a1|a3|a5|a7|a9)\[([^]]*?)\*97\]', lambda m: f'spells[{m[2]}].{SP[int(m[1], 16)]}', t)
t = re.sub(r'\((\w+|P\[\w+\]->\w+)\*97\+74\), DS', r'spells[\1].name', t)
fn = {}
for l in (H / 'fnames.txt').read_text().split('\n') if (H / 'fnames.txt').exists() else []:
    w = l.split()
    if len(w) > 1: fn[w[0]] = w[1]
print(re.sub(r'"@[0-9a-f]+', '"', t))
