# From the repository root with Zig 0.13.0 on PATH.
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force scratch | Out-Null
$url = 'https://github.com/TheMiniBoss/Veka/releases/download/v0.113.3-261224.1/VekaCLI-0.113.3-261224.1-windows-x64-cli.zip'
Invoke-WebRequest -Uri $url -OutFile scratch/veka.zip
if ((Get-FileHash scratch/veka.zip).Hash -ne 'cefe18991087ca74c98a1f9dbf63c1632388f711ded3a984893e927ad0800c39') { throw 'Veka ZIP hash mismatch' }
Expand-Archive scratch/veka.zip -DestinationPath scratch/veka -Force
Copy-Item scratch/veka/bin/veka.exe scratch/veka.exe -Force
zig cc -target x86_64-windows-gnu -O2 '-Wl,--subsystem,windows' -s -I. windows/main.c windows/app.rc -lole32 -luser32 -lcomdlg32 -lcomctl32 -o Abysses.exe
if ($LASTEXITCODE) { throw 'Compilation failed' }
