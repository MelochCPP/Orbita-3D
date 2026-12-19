from pathlib import Path
from base64 import b64encode
def encode(p):return b64encode(Path(p).read_bytes()).decode()
s=Path('src/web.html').read_text().replace('___WASM___',encode('build/game.wasm')).replace('___ATLAS___',encode('assets/atlas.png')).replace('___ICON___',encode('assets/orbita.ico'))
s=s.replace('___CREDITS___','\n'.join(f.read_text() for f in sorted(Path('licenses').glob('OFL*'))))
Path('Orbita.html').write_text(s)
