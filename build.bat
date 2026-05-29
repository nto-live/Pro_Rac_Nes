@echo off
set "PATH=%PATH%;C:\Users\WitmyJ01\tools\cc65\bin"

echo === Protection Racket NES Build ===

:: Check for cl65
where cl65 >nul 2>&1
if errorlevel 1 (
    echo ERROR: cl65 not found in PATH.
    echo Install cc65 and ensure its bin folder is in PATH.
    pause
    exit /b 1
)

:: Generate CHR ROM
echo Generating Custom CHR ROM...
node gen_chr.js
if errorlevel 1 ( echo CHR generation failed & pause & exit /b 1 )

echo Combining with Zelda II Reference CHR...
python -c "with open('assets/tiles.chr', 'rb') as f1, open('reference/chr.bin', 'rb') as f2, open('combined.chr', 'wb') as out: out.write(f1.read()); f2.seek(8192); out.write(f2.read(128*1024 - 8192))"

:: Build NES ROM using cl65
echo Building NES ROM...
cl65 -O -Or -t nes -C cfg\nes.cfg -m protection-racket.map -I lib src\main.c lib\crt0.s -o protection-racket.nes
if errorlevel 1 ( echo Build failed & pause & exit /b 1 )

echo Build successful! ROM: protection-racket.nes
echo Open it in your emulator of choice.
pause
