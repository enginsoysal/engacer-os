from fixtures import *
import fixtures
if __name__=='__main__':
    if not __debug__ or not m.AMD64:raise RuntimeError('Use x64 Python 3.12 with assertions.')
    fixtures.seven=sys.argv[1] if len(sys.argv)>1 else 'C:/Program Files/7-Zip/7z.exe'
    with tempfile.TemporaryDirectory() as d:
        base=Path(d)
        helper=base/'worker.exe'
        app=base/'signal.exe'
        build(base,w/'deny.c',helper,'CreateProcessA CreateFileA GetLastError ExitProcess GetCommandLineA GetStdHandle WriteFile')
        build(base,w/'app.c',app)
        cases=json.loads((w/'fixtures.json').read_bytes())
        assert 'deny' not in cases
        cases['deny']=msi(base,'deny',helper,app)
        (w/'fixtures.json').write_text(json.dumps(cases,indent=2)+'\n')
