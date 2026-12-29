from PIL import Image,ImageChops
from pathlib import Path
import hashlib
def measure(im):
    width,height=im.size
    bottom_color=im.getpixel((width-1,height-1))
    top=height
    for y in range(height-1,height//2,-1):
        row=im.crop((0,y,width,y+1))
        count=sum(n for n,v in row.getcolors(width) if v==bottom_color)
        if count*2<=width:break
        top=y
    if not height//2<top<height-4:raise ValueError('no taskbar boundary '+str((width,height,top,bottom_color)))
    if im.crop((0,top,width,top+1)).getcolors(1)!=[(width,bottom_color)]:raise ValueError('uneven taskbar top')
    return width,height,top
def validate(folder,tag,sequence):
    folder=Path(folder)
    images=[]
    for i,rec in enumerate(sequence):
        p=folder/(tag+'-qmp-'+str(i).zfill(3)+'.png')
        if rec['name']!=p.name or rec['sha256']!=hashlib.sha256(p.read_bytes()).hexdigest():raise ValueError('frame provenance')
        with Image.open(p) as frame:images.append(frame.convert('RGB'))
    if not images:raise ValueError('no frames')
    profiles={measure(image) for image in images}
    if len(profiles)!=1:raise ValueError('inconsistent frames '+repr(profiles))
    profile=profiles.pop()
    with Image.open(folder/(tag+'.png')) as frame:
        if measure(frame.convert('RGB'))!=profile:raise ValueError('post-exit taskbar changed')
    print(folder.name,tag,'QMP measured width, height, work bottom',profile)
    return profile

