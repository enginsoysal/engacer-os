def click(x,y):
    print('click',x,y,flush=True)
    scale=desktop.c.flag(g,'scale73')/2
    p.move(int(x*scale),int(y*scale))
    p.down(True)
    p.down(False)
    p.drain()
def view(classname):
    return next((v for v in views(g) if v['visible'] and v['class_name'].lower()==classname.lower()),None)
def expect(classname):
    return wait_for(g,lambda:view(classname),30)
def state(label):
    p.drain()
    rows=views(g)
    for row in rows:
        row['surface']=commands(g,row['handle'])
        if not row['parent']:row['menu']=commands(g,row['handle'],True)
    save(out/(label+'.json'),rows)
    print(label,[(x['class_name'],x['title'][:45],[y['text'][:40] for y in x['surface']]) for x in rows],flush=True)
    shot(g,out,label)
def launch_editor(label):
    at=launch(g,p)
    root=expect('MainWndClass')
    wait_for(g,lambda:view('Edit') and commands(g,root['handle'],True))
    state(label)
    statecode,code,output=console(g)
    (out/(label+'.txt')).write_text(output,encoding='utf-8')
    assert statecode==1 and A+'/'+exe in output
    return at
def menu(item):
    root=expect('MainWndClass')
    x,y=root['bounds'][:2]
    action=next(t for t in commands(g,root['handle'],True) if t['text']=='File')
    click(x+1+action['bounds'][0]+4,y+52)
    popup=expect('Engacer.Menu145')
    wait_for(g,lambda:commands(g,popup['handle']))
    labels=commands(g,popup['handle'])
    print('File menu',labels,flush=True)
    selected=next(k for k in labels if k['text']==item)
    px,py=popup['bounds'][:2]
    click(x+1+px+1+selected['bounds'][0]+4,y+40+24+py+1+selected['bounds'][1]+8)
def picker(kind):
    wait_for(g,lambda:desktop.c.flag(g,'picker12')==kind,15)
    p.drain()
    p.desktop(54016,True)
def rendered(text):
    return next((r for r in commands(g,expect('Edit')['handle']) if r['text']==text.decode()),None)
def open_doc(name,expected,label):
    menu('Open')
    picker(7)
    choose_file(g,p,doc+'/'+name)
    shot(g,out,label+'-picker')
    p.desktop(54011,True)
    wait_for(g,lambda:rendered(expected))
    state(label)
def close_editor(at):
    p.desktop(49002,True)
    g.wait('M8_JOB_DONE',at,60)
    p.drain()
    assert not view('MainWndClass')
    s,c,t=console(g)
    assert s==2 and c==0
    assert 'M8_JOB_FAILED' not in g.log()[at:]
def snapshot(label):
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        records={}
        for path,v in tree.items():
            if v[3]!=1 or not path.startswith((doc+'/',A+'/',down+'/')):continue
            data=read(f,v)
            records[path]=sha(data)
            if path in [doc+'/sample.txt',doc+'/result.txt']:(out/(label+'-'+path.split('/')[-1])).write_bytes(data)
        save(out/(label+'-disk.json'),records)
        assert records[A+'/'+exe]==fixture['files'][exe]
        return records
def save_as(cancel):
    menu('Save as')
    picker(8)
    p.desktop(54020,True)
    desktop.c.key(g,'ctrl','a')
    desktop.c.type_text(g,'cancel.txt' if cancel else 'result.txt')
    p.drain()
    shot(g,out,'cancel-picker' if cancel else 'save-picker')
    p.desktop(54010 if cancel else 54011,True)
    if cancel:
        assert doc+'/cancel.txt' not in files.entries(g)
        wait_for(g,lambda:rendered(after))
        state('cancelled')
        return
    modal=expect('#32770')
    wait_for(g,lambda:view('Button'))
    state('saved')
    assert modal['title']=='Information'
    button=next(t for t in views(g) if t['parent']==modal['handle'] and t['class_name'].lower()=='button' and t['title']=='OK')
    x,y=modal['bounds'][:2]
    bx,by,bw,bh=button['bounds']
    click(x+1+bx+bw//2,y+40+by+bh//2)
    wait_for(g,lambda:not view('#32770'))
initial=snapshot('installed')
assert doc+'/result.txt' not in initial and doc+'/cancel.txt' not in initial
with boot(work,clone,out,'edit') as (g,p):
    try:
        at=launch_editor('start')
        open_doc('sample.txt',before,'opened')
        root=expect('MainWndClass')
        x,y=root['bounds'][:2]
        click(x+280,y+100)
        desktop.c.key(g,'end')
        desktop.c.type_text(g,fixture['addition'])
        p.drain()
        wait_for(g,lambda:rendered(after))
        state('edited')
        save_as(True)
        save_as(False)
        close_editor(at)
    except Exception:
        print('diagnostic',console(g),flush=True)
        state('edit-failure')
        raise
after_save=snapshot('saved')
assert after_save=={**initial,doc+'/result.txt':sha(after)}
with boot(work,clone,out,'reopen') as (g,p):
    at=launch_editor('restart')
    open_doc('result.txt',after,'reopened')
    close_editor(at)
assert snapshot('cold')==after_save
assert digest(disk(base))==orig['disk']
print('roundtrip complete',flush=True)

