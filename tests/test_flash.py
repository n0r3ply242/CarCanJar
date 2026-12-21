"""Run the PowerShell payload with an in-memory serial device, never physical USB."""
from pathlib import Path
from types import SimpleNamespace as NS
from unittest.mock import patch, MagicMock
import hashlib, os, tempfile, time
source=Path('tools/Flash-ToCa.ps1').read_text().split("@'\n")[1].split("\n'@")[0]
mac='00:11:22:33:44:55'
app=b'\xe9T1.0.2'
ports=NS(comports=lambda:[NS(vid=0x303a,pid=0x1001,device='COM5')])
def run(case):
    rom=MagicMock(CHIP_NAME='ESP32-S3')
    rom.read_mac.return_value=bytes.fromhex(mac.replace(':',''))
    rom.__enter__.return_value=rom
    rom._port.read.return_value=b'CarCanJar vT1.0.2 startet'
    cmds=NS(detect_chip=lambda p:rom,run_stub=lambda r:r,attach_flash=lambda e:None,
            reset_chip=lambda *a:None,write_flash=MagicMock())
    def read(e,addr,n):
        if addr==0x710000 and case=='backup':raise OSError()
        if n==len(app):return app
        return bytes(n)
    cmds.read_flash=read
    known={22016:'c0da7582581d189840ffbacccb97c14f863e19cf0e4d09780d0965ae1f15c66f',
           3072:'f8ef35b18014878a328a058b2e01968dbd503895a5293bdb33ed06ecd85850f0',
           1760672:'9b997c4cffc687cd76a0501adde8e81bfc1e46079d8147a5044b7701e917d265'}
    if case=='partition':del known[3072]
    digest=hashlib.sha256
    def sha(d):return NS(hexdigest=lambda:known.get(len(d),digest(d).hexdigest()))
    Path('carcanjar.bin').write_bytes(app)
    Path('SHA256SUMS.txt').write_text(digest(app).hexdigest()+'  carcanjar.bin')
    with patch.dict('sys.modules',{'serial.tools.list_ports':ports,'esptool.cmds':cmds}),patch.dict(os.environ,LOCALAPPDATA=case),patch('sys.argv',['-',mac if case!='mac' else 'wrong']),patch.object(hashlib,'sha256',sha),patch.object(time,'monotonic',side_effect=[0,1,16]):
        try:exec(source,{})
        except (SystemExit,OSError):assert case!='ok'
        else:assert case=='ok'
    if case=='ok':cmds.write_flash.assert_called_once_with(rom,[(65536,app)])
    else:cmds.write_flash.assert_not_called()
with tempfile.TemporaryDirectory() as d:
    old=os.getcwd()
    try:
        os.chdir(d)
        for case in ('mac','partition','backup','ok'):run(case)
    finally:os.chdir(old)
