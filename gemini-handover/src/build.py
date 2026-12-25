# 构建：把 assets/ 全部素材按文件名(去扩展名)=键名注入 src/template.html，输出单文件游戏
# 用法：在交接包根目录运行  python3 src/build.py [输出文件名]
import pathlib,base64,json,sys
root=pathlib.Path(__file__).resolve().parent.parent
mime={'.png':'image/png','.jpg':'image/jpeg','.jpeg':'image/jpeg','.webp':'image/webp','.mp3':'audio/mpeg','.wav':'audio/wav','.ogg':'audio/ogg','.m4a':'audio/mp4'}
assets={}
for f in sorted((root/'assets').iterdir()):
    if f.suffix.lower() in mime:
        assets[f.stem]=f"data:{mime[f.suffix.lower()]};base64,"+base64.b64encode(f.read_bytes()).decode()
print('assets',len(assets))
tpl=(root/'src/template.html').read_text(encoding='utf-8')
assert tpl.count('const A=__ASSETS__;')==1, 'template 注入点异常'
out=tpl.replace('const A=__ASSETS__;','const A='+json.dumps(assets,ensure_ascii=False,separators=(',',':'))+';')
dest=root/(sys.argv[1] if len(sys.argv)>1 else '小小英杰-构建成品.html')
dest.write_text(out,encoding='utf-8')
print('built',dest,round(len(out)/1048576,2),'MB')
