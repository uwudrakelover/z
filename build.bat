@echo off
echo Building Windows NT Clone (ZEN OS Evolution)...

echo [1] Compiling CASM Bootloader...
python casm_compiler.py compile boot64.casm boot.bin --boot
if %errorlevel% neq 0 (
    echo Bootloader build failed!
    exit /b %errorlevel%
)

echo [2] Compiling C Kernel with WSL GCC...
rem Compile the C files into freestanding object files
wsl gcc -ffreestanding -mno-red-zone -m64 -c ntoskrnl.c -o ntoskrnl.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c hal.c -o hal.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -mgeneral-regs-only -c idt.c -o idt.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c ps.c -o ps.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c ob.c -o ob.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c cm.c -o cm.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c mm.c -o mm.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c io.c -o io.o
if %errorlevel% neq 0 exit /b %errorlevel%

wsl gcc -ffreestanding -mno-red-zone -m64 -c csrss.c -o csrss.o
if %errorlevel% neq 0 exit /b %errorlevel%

echo [3] Linking C Kernel into raw binary...
rem Link the object files using the linker script into a raw binary payload
wsl ld -T linker.ld -o kernel.bin --oformat binary ntoskrnl.o hal.o idt.o ob.o cm.o ps.o mm.o io.o csrss.o
if %errorlevel% neq 0 exit /b %errorlevel%

echo [4] Assembling OS Image...
rem Combine the 512-byte boot sector and the kernel payload
copy /b boot.bin + kernel.bin os.img >nul
if %errorlevel% neq 0 exit /b %errorlevel%

echo ==============================================
echo Build succeeded!
echo The 'os.img' file is ready to boot in QEMU or VirtualBox.
echo ==============================================
