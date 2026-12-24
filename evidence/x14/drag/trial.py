from driver import *
from helper261204_baseline_qemu import A
from extract261214_qemu import click_label,select,commands,views,wait_for,output,DOCS
import time,zipfile
if len(sys.argv)<4:raise ValueError('trial.py BASE INSTALL RUN [plain|archive] [cancel|drop]')
base=Path(sys.argv[1]).resolve();inst=w/sys.argv[2];out=w/sys.argv[3]
mode=sys.argv[4] if len(sys.argv)>4 else 'plain'
action=sys.argv[5] if len(sys.argv)>5 else 'cancel'
assert mode in ('plain','archive') and action in ('cancel','drop')
orig=pin(base)
out.mkdir()
desktop.c.OUT=out
parent=load(inst/'installed.json')
assert parent['pin']==PIN
work,clone,proof=copy_sparse(disk(inst),'drag14')
assert proof['clone_sha256']==proof['source_sha256']==parent['disk']
save(out/'source.json',dict(pin=PIN,proof=proof,mode=mode,action=action))
(out/'disk').write_text(str(clone))
data=load(inst/'inputs.json')
leaf=data['inner' if mode=='archive' else 'plain']
zname=data['zip']
def snapshot(label):
    with clone.open('rb') as f:
        tree=catalog(f)[1]
        rows={k:sha(read(f,v)) if v[3]==1 else 'DIR' for k,v in tree.items() if k.startswith(('/Users/Owner/','/Applications/Windows/'))}
        target='/Users/Owner/Desktop/'+leaf
        if target in rows:
            (out/(label+'-desktop.bin')).write_bytes(read(f,tree[target]))
    save(out/(label+'-files.json'),rows)
    return rows
before=snapshot('before')
assert not any(k.endswith('/'+leaf) for k in before if k!=DOCS+'/'+leaf)
def pos(g):
    return [ui.integer(g,k,True) for k in ('mouse_x','mouse_y')]
def details(g,label):
    rows=views(g)
    save(out/(label+'-views.json'),rows)
    (out/(label+'.txt')).write_text(output(g),encoding='utf8')
    print(label,pos(g),[(r['class_name'],r['title']) for r in rows if r['visible'] and not r['parent']],flush=True)
    shot(g,out,label)
    captures[label]=int.from_bytes(ui.memory(g,ui.symbol('ui_capture_owner144',installed=True)[0],8),'little')
    save(out/'capture.json',captures)
captures={}
def visible(g,name):
    return any(it['text']==name for view in views(g) if view['class_name']=='SysListView32' and view['visible'] for it in commands(g,view['handle']))
with boot(work,clone,out,'drag') as (g,p):
    try:
        select(g,p,A)
        p.desktop(12301,True)
        choose_file(g,p,A+'/7zFM.exe')
        start=len(g.log())
        p.desktop(54011,True,settle=False)
        g.wait('M8_CPL3_CREATED',start,timeout=60)
        wait_for(g,lambda:any(v['class_name']=='7-Zip::FM' and v['visible'] for v in views(g)),60)
        p.drain()
        details(g,'opened')
        click_label(g,p,'SysListView32','Documents',2)
        wait_for(g,lambda:visible(g,zname),60)
        time.sleep(.6)
        if mode=='archive':
            click_label(g,p,'SysListView32',zname,2)
            wait_for(g,lambda:visible(g,leaf),60)
            time.sleep(.6)
        click_label(g,p,'SysListView32',leaf,0)
        details(g,'source')
        moves=[pos(g)]
        p.down(True)
        p.move(p.x+17,p.y+5)
        time.sleep(.8)
        moves.append(pos(g))
        details(g,'held')
        p.move(1210,680)
        time.sleep(.8)
        moves.append(pos(g))
        details(g,'outside')
        save(out/'motion.json',moves)
        if action=='cancel':
            desktop.c.key(g,'esc')
            time.sleep(1)
            details(g,'escaped')
        p.down(False)
        p.drain()
        if action=='drop':
            deadline=time.monotonic()+15
            while time.monotonic()<deadline and '/Users/Owner/Desktop/'+leaf not in files.entries(g):
                time.sleep(.5)
        time.sleep(2)
        details(g,'released')
        print([k for k in files.entries(g) if k.endswith(leaf)],flush=True)
        if mode=='archive':
            fm=next(v for v in views(g) if v['class_name']=='7-Zip::FM' and v['visible'])
            panel=next(v for v in views(g) if v['class_name']=='7-Zip::Panel' and v['visible'])
            button=next(v for v in views(g) if v['class_name']=='ToolbarWindow32' and v['visible'] and v['bounds'][2]==30)
            x=fm['bounds'][0]+1+panel['bounds'][0]+button['bounds'][0]+15
            y=fm['bounds'][1]+40+24+panel['bounds'][1]+button['bounds'][1]+12
            p.logical(x,y,installed=True)
            wait_for(g,lambda:visible(g,zname),30)
        else:
            click_label(g,p,'SysListView32',zname,2)
            wait_for(g,lambda:visible(g,data['inner']),30)
        p.drain()
        details(g,'navigated')
    finally:
        print(output(g)[-500:],flush=True)
        print(g.log()[-500:],flush=True)
        details(g,'final')
after=snapshot('after')
print('delta',{k:after.get(k) for k in set(before)|set(after) if before.get(k)!=after.get(k)},flush=True)
