"""Apply the app's HTTPS policy only to a disposable checkout of the pinned SDK."""
from pathlib import Path
import subprocess
import sys

root = Path(sys.argv[1]).resolve()
rev = Path(__file__).with_name('SDK_REVISION').read_text().strip()
if subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip() != rev:
    raise SystemExit('Versão do SDK inesperada')
src = root/'src/SharpProspero/Platform/HttpClient.cs'
if subprocess.run(['git','-C',str(root),'diff','--quiet','HEAD','--',str(src)]).returncode:
    raise SystemExit('Use uma cópia nova do SDK')
s=src.read_text()
start=s.index('        // Install a per-template TLS verifier')
s=s[:start]+s[s.index('        return new HttpClient(',start):]
start=s.index('    // The TLS verifier callback.')
s=s[:start]+s[s.index('    /// <summary>Downloads ',start):]
def insert(token, code):
    global s
    if s.count(token)!=1: raise ValueError(token)
    s=s.replace(token,code+'\n'+token)
insert('        var output = lengthKnown', '''        const int limit = 80 * 1024 * 1024;
        if (lengthKnown && contentLength > limit) throw new InvalidDataException();''')
insert('                output.Write(chunk, 0, read);',
       '                if (read > limit - output.Length) throw new InvalidDataException();')
if 'AcceptAnyCertificate' in s or 'sceHttpsSetSslCallback' in s: raise ValueError('TLS')
src.write_text(s)
