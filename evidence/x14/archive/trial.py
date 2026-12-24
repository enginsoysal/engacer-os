from update261210_qemu import mapped_fingerprint
def payload_identity():
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        verify_payload(f,tree,ref)
        images={}
        for name in ('7zFM.exe','7zG.exe','7z.dll'):
            data=read(f,tree[A+'/'+name])
            pe=struct.unpack_from('<I',data,60)[0]
            assert data[pe:pe+6]==b'PE\0\0\x64\x86'
            images[name]=dict(size=len(data),sha256=sha(data),fnv=mapped_fingerprint(data))
        return images
identity=payload_identity()
save(out/'images.json',identity)
def observe(phase):
    leaf=inputs[phase]
    print('extract',phase,flush=True)
    with boot(work,clone,out,phase) as (g,p):
        try:
            select(g,p,A)
            p.desktop(12301,True)
            choose_file(g,p,A+'/7zFM.exe')
            at=len(g.log())
            p.desktop(54011,True,settle=False)
            g.wait('M8_CPL3_CREATED',at,60)
            wait_for(g,lambda:any(v['class_name']=='7-Zip::FM' and v['visible'] for v in views(g)),60)
            p.drain()
            click_label(g,p,'SysListView32','Documents',2)
            wait_for(g,lambda:any(r['text']==leaf for v in views(g) if v['class_name']=='SysListView32' and v['visible'] for r in commands(g,v['handle'])),45)
            time.sleep(.6)
            click_label(g,p,'SysListView32',leaf)
            click_label(g,p,'ToolbarWindow32','Extract')
            dialog=wait_for(g,lambda:next((row for row in views(g) if row['class_name']=='#32770' and row['visible']),None),60)
            assert dialog['title'].startswith('Extract :') and dialog['title'].endswith(leaf),dialog
            ok=wait_for(g,lambda:next((v for v in views(g) if v['parent']==dialog['handle'] and v['class_name']=='Button' and v['title']=='OK' and v['enabled']),None),60)
            shot(g,out,phase+'-confirm')
            save(out/(phase+'-dialog.json'),dict(dialog=dialog,ok=ok))
            dialog_button(g,p,dialog,ok)
            deadline=time.monotonic()+120
            while time.monotonic()<deadline:
                exits=re.findall(r'^M142_CHILD_EXIT .+ code=(0x[0-9a-fA-F]+)$',g.log()[at:],re.M)
                if exits:
                    print('child',exits,flush=True)
                    assert (phase in ('broken','crc'))==(int(exits[-1],16)!=0),exits
                    return
                visible=[v for v in views(g) if v['visible']]
                dialogs=[v for v in visible if v['class_name']=='#32770']
                for d in dialogs:
                    children=[v for v in visible if v['parent']==d['handle']]
                    close=next((v for v in children if v['class_name']=='Button' and v['title']=='&Close' and v['enabled']),None)
                    if close:
                        print('close',d['title'],flush=True)
                        p.drain()
                        shot(g,out,phase+'-message')
                        save(out/(phase+'-message.json'),visible)
                        dialog_button(g,p,d,close)
                time.sleep(.2)
            raise TimeoutError(phase)
        finally:
            (out/(phase+'.txt')).write_text(output(g),encoding='utf8')
            save(out/(phase+'-windows.json'),views(g))

def docs():
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        verify_payload(f,tree,ref)
        return {k[len(DOCS)+1:]:read(f,v) if v[3]==1 else None for k,v in tree.items() if k.startswith(DOCS+'/')}

for phase in modes:
    leaf=inputs[phase]
    before=docs()
    assert before[leaf]==(out/leaf).read_bytes()
    observe(phase)
    after=docs()
    changed={k for k in before if before[k]!=after.get(k,False)}
    added=after.keys()-before.keys()
    print('changes',changed,added,flush=True)
    for label,rows in [('before',before),('after',after)]:
        save(out/(phase+'-'+label+'.json'),{k:sha(v) if v is not None else None for k,v in rows.items()})
    assert not changed,changed
    if phase=='broken':
        assert not any(after[k] is not None for k in added)
        continue
    with zipfile.ZipFile(out/leaf) as reader:
        if phase=='crc':
            assert reader.testzip()=='readme.txt'
    with zipfile.ZipFile(out/(inputs['store'] if phase=='crc' else leaf)) as reader:
        assert reader.testzip() is None
        want={leaf[:-4]+'/'+n:reader.read(n) for n in reader.namelist()}
    actual={k:after[k] for k in added if after[k] is not None}
    for k,data in actual.items():
        dest=out/'exported'/k
        assert dest.resolve().is_relative_to((out/'exported').resolve())
        dest.parent.mkdir(parents=True,exist_ok=True)
        dest.write_bytes(data)
    if phase=='crc':
        mismatches=sorted(k for k in want if actual.get(k)!=want[k])
        save(out/'crc-differences.json',dict(changed=mismatches,unexpected=sorted(actual.keys()-want.keys())))
    else:
        assert actual==want,(actual.keys(),want.keys())
assert digest(disk(base))==orig['disk']
assert payload_identity()==identity
save(out/'result.json',dict(pin=PIN,original=orig['disk'],clone=digest(clone)))
print('Checked',flush=True)
