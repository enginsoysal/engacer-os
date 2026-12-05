"""Generate bounded native coverage masks from the unchanged OFL Inter font.

Rasterize at each actual physical size. The kernel never enlarges a bitmap,
loads a font interpreter or allocates a font cache at runtime.
"""
from pathlib import Path
import hashlib
import json
from PIL import Image,ImageDraw,ImageFont,features
ROOT=Path(__file__).resolve().parents[2]
SIZES=(16,24,32,36,48,64)
def header(folder,faces,glyphs,data,extras=None):
    text='typedef struct {unsigned offset;unsigned short bytes;unsigned char width,height; signed char x,y;unsigned char advance;} font73_glyph;\n'
    text+='typedef struct {unsigned first,size,ascent,height;} font73_face;\n'
    text+='static const font73_face font73_faces[]={'+','.join('{'+','.join(map(str,v))+'}' for v in faces)+'};\n'
    text+='static const font73_glyph font73_glyphs[]={'+','.join('{'+','.join(map(str,v))+'}' for v in glyphs)+'};\n'
    if extras is not None:
        from font146 import extra_header
        text+=extra_header(extras)
    text+='static const unsigned char font73_data[]={'+','.join(map(str,data))+'};\n'
    text+='static const char font73_license[]={'+','.join(map(str,(folder/'OFL.txt').read_bytes()+b'\0'))+'};\n'
    return text

def prepare(work, *, profile=None):
    profile = work.name if profile is None else profile
    folder=ROOT/'third_party/inter';provenance=json.loads((folder/'provenance.json').read_text(encoding='utf-8'))
    for name,digest in provenance['files'].items():
        if hashlib.sha256((folder/name).read_bytes()).hexdigest()!=digest:raise ValueError('Pinned Inter source changed: '+name)
    glyphs=[];data=bytearray();faces=[]
    for weight in (400,600):
        for size in SIZES:
            if profile in ('m12','m13','m14') and weight==600:
                # M12 replaces legacy heading sizes; keep index slots, not unused masks.
                faces.append(faces[0]);continue
            if (weight==400 and size>32) or (weight==600 and size==16):
                faces.append(faces[2] if weight==400 else faces[0]);continue
            font=ImageFont.truetype(str(folder/'Inter.ttf'),size)
            font.set_variation_by_axes([min(32,max(14,size)),weight])
            ascent,descent=font.getmetrics();faces.append((len(glyphs),size,ascent,ascent+descent))
            for code in range(32,127):
                char=chr(code);x0,y0,x1,y1=font.getbbox(char,anchor='ls');w,h=x1-x0,y1-y0
                image=Image.new('L',(max(1,w),max(1,h)));ImageDraw.Draw(image).text((-x0,-y0),char,font=font,fill=255,anchor='ls')
                raw=image.tobytes() if w and h else b'';encoded=bytearray();at=0
                while at<len(raw):
                    count=1
                    while count<255 and at+count<len(raw) and raw[at+count]==raw[at]:count+=1
                    encoded.extend((count,raw[at]));at+=count
                glyphs.append((len(data),len(encoded),w,h,x0,y0,round(font.getlength(char))));data.extend(encoded)
    secondary=profile in ('m11','m12','m13','m14')
    if secondary:
        # Original Inter, rasterized at actual 14/21/28 px for 100/150/200%.
        for size in (14,21,28):
            font=ImageFont.truetype(str(folder/'Inter.ttf'),size)
            font.set_variation_by_axes([min(32,max(14,size)),400])
            ascent,descent=font.getmetrics();faces.append((len(glyphs),size,ascent,ascent+descent))
            for code in range(32,127):
                char=chr(code);x0,y0,x1,y1=font.getbbox(char,anchor='ls');w,h=x1-x0,y1-y0
                image=Image.new('L',(max(1,w),max(1,h)));ImageDraw.Draw(image).text((-x0,-y0),char,font=font,fill=255,anchor='ls')
                raw=image.tobytes() if w and h else b'';encoded=bytearray();at=0
                while at<len(raw):
                    count=1
                    while count<255 and at+count<len(raw) and raw[at+count]==raw[at]:count+=1
                    encoded.extend((count,raw[at]));at+=count
                glyphs.append((len(data),len(encoded),w,h,x0,y0,round(font.getlength(char))));data.extend(encoded)
    semantic=profile in ('m12','m13','m14')
    if semantic:
        # Section 21 and heading 28, independently rasterized at actual scales.
        for index,size in enumerate((21,32,42,28,42,56)):
            if index==4:
                faces.append(faces[17]);continue
            font=ImageFont.truetype(str(folder/'Inter.ttf'),size)
            font.set_variation_by_axes([min(32,max(14,size)),600])
            ascent,descent=font.getmetrics();faces.append((len(glyphs),size,ascent,ascent+descent))
            for code in range(32,127):
                char=chr(code);x0,y0,x1,y1=font.getbbox(char,anchor='ls');w,h=x1-x0,y1-y0
                image=Image.new('L',(max(1,w),max(1,h)));ImageDraw.Draw(image).text((-x0,-y0),char,font=font,fill=255,anchor='ls')
                raw=image.tobytes() if w and h else b'';encoded=bytearray();at=0
                while at<len(raw):
                    count=1
                    while count<255 and at+count<len(raw) and raw[at+count]==raw[at]:count+=1
                    encoded.extend((count,raw[at]));at+=count
                glyphs.append((len(data),len(encoded),w,h,x0,y0,round(font.getlength(char))));data.extend(encoded)
    if len(data)>1024*1024:raise ValueError('Coverage atlas exceeds its static bound')
    text=header(folder,faces,glyphs,data)
    import PIL
    actual={'pillow':PIL.__version__,'freetype':features.version('freetype2'),'header_sha256':hashlib.sha256(text.encode()).hexdigest()}
    lock_path=folder/('raster-lock12.json' if semantic else 'raster-lock11.json' if secondary else 'raster-lock.json')
    if not lock_path.exists():raise ValueError('Review the new raster lock before compiling: '+json.dumps(actual))
    lock=json.loads(lock_path.read_text())
    if actual!=lock:raise ValueError('Rasterizer/output differs from reviewed lock: '+str(actual))
    packet_report=None
    if profile=='m14':
        from font146 import repack
        glyphs,data,extras,packet_report=repack(folder,faces,glyphs,data)
        text=header(folder,faces,glyphs,data,extras)
        packet_actual={'pillow':PIL.__version__,'freetype':features.version('freetype2'),'header_sha256':hashlib.sha256(text.encode()).hexdigest()}
        packet_lock=folder/'raster-lock146.json'
        if not packet_lock.exists():raise ValueError('Review the lossless packet/Unicode raster lock: '+json.dumps(packet_actual))
        if json.loads(packet_lock.read_text())!=packet_actual:raise ValueError('Packet/Unicode raster differs from reviewed lock: '+str(packet_actual))
    (work/'font73.h').write_bytes(text.encode())
    import PIL
    report={'font':'Inter','license':'OFL-1.1','source_sha256':provenance['files']['Inter.ttf'],'sizes':SIZES,'secondary_sizes':(14,21,28) if secondary else [],'weights':[400,600],'glyphs':len(glyphs)+(len(extras) if packet_report else 0),'coverage_bytes':len(data),'pillow':PIL.__version__,'freetype':features.version('freetype2'),'header_sha256':hashlib.sha256(text.encode()).hexdigest()}
    if packet_report:report['packet_unicode']=packet_report
    if semantic:report['semantic_sizes']={'section':[21,32,42],'heading':[28,42,56]}
    (work/'font73-manifest.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
    return report
