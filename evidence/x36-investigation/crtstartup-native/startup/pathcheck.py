from pathlib import Path
w=Path(__file__).parent
import msilib as m,json
db=m.OpenDatabase(str(w/'vri64/inputs/vriqa.msi'),m.MSIDBOPEN_READONLY)
result={}
for table,fields in (('Directory',['Directory','Directory_Parent','DefaultDir']),('File',['FileName','Component_']),('Component',['Component','Directory_'])):
 v=db.OpenView('SELECT '+','.join(chr(96)+s+chr(96) for s in fields)+' FROM '+chr(96)+table+chr(96))
 v.Execute(None)
 result[table]=[]
 while (row:=v.Fetch()):
    result[table].append([row.GetString(i+1) for i in range(len(fields))])
print(result)
(w/'layout.json').write_text(json.dumps(result,indent=2))

