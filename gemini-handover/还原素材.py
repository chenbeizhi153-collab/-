import base64, pathlib
out=pathlib.Path('assets'); out.mkdir(exist_ok=True)
for p in pathlib.Path('assets-b64').glob('*.b64'):
    (out/p.name[:-4]).write_bytes(base64.b64decode(p.read_text()))
print('done')
