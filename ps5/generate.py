"""Build a small, shared Peppy catalog for the two console front ends."""
import ctypes as C
import json
from pathlib import Path
import re
import shutil

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
MAX_BYTES = 80 * 1024 * 1024

class Matrix(C.Structure):
    _fields_ = [('version',C.c_int),('width',C.c_int),('data',C.POINTER(C.c_ubyte))]

def qr(url):
    lib = C.CDLL('libqrencode.so.4')
    lib.QRcode_encodeString8bit.argtypes = [C.c_char_p,C.c_int,C.c_int]
    lib.QRcode_encodeString8bit.restype = C.POINTER(Matrix)
    lib.QRcode_free.argtypes = [C.POINTER(Matrix)]
    ptr = lib.QRcode_encodeString8bit(url.encode('ascii'),0,1)
    if not ptr: raise ValueError('QR')
    try:
        width = ptr.contents.width
        if width > 57: raise ValueError('link longo demais')
        return (width,''.join(str(b&1) for b in ptr.contents.data[:width*width]))
    finally:
        lib.QRcode_free(ptr)

def entries():
    records = json.loads((HERE/'catalog.json').read_text())
    if not records or len({x['name'] for x in records}) != len(records):
        raise ValueError('Catálogo vazio ou duplicado')
    for item in records:
        release = item['release']
        if not re.fullmatch(r'https://github[.]com/[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+/releases/tag/[A-Za-z0-9_.-]+',release):
            raise ValueError('Página de versão inválida')
        file = item['url'].split('/')[-1]
        if (not re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9_.-]*[.]zip',file)
                or item['url'] != release.replace('/tag/','/download/')+'/'+file
                or not re.fullmatch(r'[0-9a-f]{64}',item['sha256'])
                or not 0 < item['size'] <= MAX_BYTES):
            raise ValueError('Confira URL, tamanho e SHA-256 de '+item['name'])
        yield {**item,'platform':'PS5','file':file}
    # Read-only selection from Peppy's public PS4 catalog. Never feed it to the PS5 downloader.
    apps = {a['id']:a for a in json.loads((ROOT/'apps.json').read_text())}
    for key in ('PSMP00001','PGBA00001','PGEN00001','PNES00001','PSNE00001','PFBN00001'):
        a=apps[key]
        if not a['release_url'].startswith('https://github.com/'): raise ValueError(key)
        yield dict(platform='PS4',name=a['name'],category=a['category'],description=a['description'],
                   version=a['version'],author=a['developer'],release=a['release_url'],
                   url='',sha256='',size=0,file='')

def main():
    h = ['// Gerado por ps5/generate.py. Não editar.', '#pragma once',
         'struct PeppyFive { const char *name, *category, *description, *version, *author, *mb; int width; const char *bits; };',
         'static const PeppyFive peppyFive[] = {']
    native=['#pragma once',
       'struct Entry { const char *name, *category, *description, *version, *author, *mb; int width; const char *bits, *file, *url, *digest; int size; bool ps5; };',
       'static constexpr Entry catalog[] = {']
    quote = lambda v: json.dumps(v,ensure_ascii=False)
    for a in entries():
        w,bits=qr(a['release'])
        fields=[a[k] for k in ('name','category','description','version','author')]
        mb = ('%.1f MB' % (a['size']/1e6)).replace('.',',')
        line='    {'+', '.join(map(quote, fields+[mb]))+f', {w}, "{bits}"'
        if a['platform']=='PS5': h.append(line+'},')
        native.append(line+', '+', '.join(quote(a[k]) for k in ('file','url','sha256'))+', '+str(a['size'])+', '+str(a['platform']=='PS5').lower()+'},')
    h.extend(['};','static const int fiveCount = sizeof(peppyFive) / sizeof(peppyFive[0]);'])
    native.append('};')
    (HERE/'catalog.h').write_text('\n'.join(native)+'\n')
    (ROOT/'native/peppy_five_data.h').write_text('\n'.join(h)+'\n')
    shutil.copyfile(ROOT/'peppy-icon0-1.png',HERE/'sce_sys/icon0.png')
    # Reuse Peppy's drawing primitives without bringing the PS4 services into the PS5 build.
    code=(ROOT/'native/boot_test.cpp').read_text()
    def pick(start,end):
        a=code.index(start)
        return code[a:code.index(end,a)]
    shared=pick('static const int W =','static const int CATEGORY_COUNT')
    shared+=pick('static uint32_t mix(', 'static void outline(')
    shared+=pick('static void gradient(', 'static void line(')
    shared+=pick('static uint32_t nextCodepoint(', 'static void appIcon(')
    shared+=pick('static void textElided(', 'static void sizeLabel(')
    (HERE/'draw.h').write_text('#pragma once\n#include "ui_assets.h"\n'+shared)
if __name__=='__main__': main()
