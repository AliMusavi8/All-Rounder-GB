"""Keep the runtime and Wasm download in sync across cached Pages releases."""
from hashlib import sha256
from pathlib import Path

out = Path(__file__).resolve().parents[1] / 'dist'
page = out / 'index.html'
html = page.read_text()
wasm = (out / 'index.wasm').read_bytes()
version = sha256((out / 'index.js').read_bytes() + wasm).hexdigest()[:16]
for marker, value in [('GB_WASM_SIZE', str(len(wasm))), ('GB_RELEASE', version),
                      ('index.js', 'index.js?' + version)]:
    if html.count(marker) != 1:
        raise SystemExit(f'Expected one {marker} in the web shell')
    html = html.replace(marker, value)
page.write_text(html)
