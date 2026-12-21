# Windows PowerShell 5.1 / PowerShell 7. Only for disconnected ToCa on USB.
param(
    [Parameter(Mandatory=$true)][ValidatePattern('^([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}$')][string]$ExpectedMac,
    [switch]$VehicleDisconnected
)
$ErrorActionPreference = 'Stop'
if (-not $VehicleDisconnected) { throw 'Fahrzeug zuerst trennen. Danach mit -VehicleDisconnected starten.' }
Push-Location -LiteralPath $PSScriptRoot
try {
    $python = (Get-Command py.exe -ErrorAction SilentlyContinue).Source
    if (!$python) { $python = (Get-Command python.exe).Source }
    $venv = Join-Path $env:LOCALAPPDATA 'CarCanJar\venv'
    $exe = Join-Path $venv 'Scripts\python.exe'
    if (!(Test-Path -LiteralPath $exe)) {
        & $python -I -m venv $venv
        if ($LASTEXITCODE) { throw 'Python 3.10+ erforderlich.' }
    }
    & $exe -I -m pip install --disable-pip-version-check 'esptool>=5.1,<6'
    if ($LASTEXITCODE) { throw 'esptool konnte nicht installiert werden.' }
    @'
import hashlib, os, re, sys, time
from pathlib import Path
from serial.tools.list_ports import comports
from esptool.cmds import detect_chip, run_stub, attach_flash, read_flash, write_flash, reset_chip

def check(ok, msg):
    if not ok: raise SystemExit(msg)
def digest(data):
    return hashlib.sha256(data).hexdigest()
def backup(path, data):
    with path.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    check(path.read_bytes()==data, 'Sicherung unvollstaendig')
    path.with_suffix('.sha256').write_text(digest(data)+'  '+path.name+'\n')

app = Path('carcanjar.bin').read_bytes()
check(0<len(app)<=0x700000 and app[0]==0xe9 and b'T1.0.2' in app, 'Falsche Firmware')
check(digest(app)+'  carcanjar.bin' in Path('SHA256SUMS.txt').read_text().splitlines(), 'SHA256 falsch')
ports = [p.device for p in comports() if (p.vid,p.pid)==(0x303a,0x1001)]
check(len(ports)==1,'Genau einen ESP USB Serial/JTAG anschliessen: '+str(ports))
root=Path(os.environ['LOCALAPPDATA'])/'CarCanJar'/'Backup'/time.strftime('%Y%m%d-%H%M%S')
root.mkdir(parents=True,exist_ok=False)
print('Sicherung:',root,flush=True)
with detect_chip(ports[0]) as rom:
    check(rom.CHIP_NAME=='ESP32-S3','Falscher Chip')
    mac=bytes(rom.read_mac()).hex(':')
    check(mac==sys.argv[1].lower(),'MAC stimmt nicht. Kein Schreibzugriff.')
    esp=run_stub(rom)
    attach_flash(esp)
    def read(offset, length):
        data=read_flash(esp,offset,length)
        check(data is not None and len(data)==length,'Lesefehler')
        return data
    # Compare against the actual T1.0.1 CI bootloader and partition table.
    check(digest(read(0,22016))=='c0da7582581d189840ffbacccb97c14f863e19cf0e4d09780d0965ae1f15c66f','Bootloader nicht als T1.0.1 erkannt')
    check(digest(read(0x8000,3072))=='f8ef35b18014878a328a058b2e01968dbd503895a5293bdb33ed06ecd85850f0','Partitionstabelle weicht ab')
    old=read(0x10000,1760672)
    check(digest(old)=='9b997c4cffc687cd76a0501adde8e81bfc1e46079d8147a5044b7701e917d265','T1.0.1 nicht eindeutig erkannt')
    backup(root/'app-T1.0.1.bin',old)
    backup(root/'reports.bin',read(0x710000,0x800000))
    check(bytes(esp.read_mac()).hex(':')==mac,'USB-Geraet gewechselt')
    write_flash(esp,[(0x10000,app)])
    check(read(0x10000,len(app))==app,'Verifikation fehlgeschlagen')
    print('T1.0.2 geschrieben und verifiziert. Pruefe Bootlog.',flush=True)
    port=esp._port
    port.baudrate=115200
    port.reset_input_buffer()
    reset_chip(esp,'hard-reset')
    port.timeout=0.25
    end=time.monotonic()+15
    with (root/'boot.log').open('wb') as log:
        while time.monotonic()<end:
            log.write(port.read(1024))
    data=(root/'boot.log').read_bytes()
    check(data.count(b'T1.0.2')>=1 and data.count(b'CarCanJar vT1.0.2 startet')<=1
          and not re.search(rb'Guru Meditation|panic|abort[(]|Rebooting|watchdog|out of memory|failed to allocate|CORRUPT HEAP',data,re.I),
          'App verifiziert, Start nicht bestaetigt. Bootlog und Display pruefen.')
    print('Start T1.0.2 im Log erkannt. Display und Touch am ToCa pruefen.')
'@ | & $exe -I - $ExpectedMac
    if ($LASTEXITCODE) { throw 'Vorgang nicht vollstaendig bestaetigt. Meldung oberhalb beachten.' }
} finally { Pop-Location }
