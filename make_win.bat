@echo off
setlocal enabledelayedexpansion

REM Set variables
set TARGET_EXEC=kite.elf
set TARGET_HEX=kite.hex
set TARGET_BIN=kite.bin
set BUILD_DIR=build

REM Create build directory
echo Creating build directory...
if not exist %BUILD_DIR% mkdir %BUILD_DIR%

REM Set source directories
set SRC_DIRS=Core Debug Device Host Peripheral Startup User

REM Add USB-specific source directories
set SRC_DIRS=%SRC_DIRS% Device\USBLIB\CONFIG Device\USBLIB\USB-Driver\src

REM Add Host USB source directories
set SRC_DIRS=%SRC_DIRS% Host\USB_Host

REM Add Peripheral source directories
set SRC_DIRS=%SRC_DIRS% Peripheral\src

REM Find all source files
echo Finding source files...
set SRCS=
for %%d in (%SRC_DIRS%) do (
    if exist %%d (
        for %%f in (%%d\*.c %%d\*.S) do (
            if exist %%f set SRCS=!SRCS! %%f
        )
    )
)

REM Set include directories (add all directories as include paths)
set INC_FLAGS=
for %%d in (%SRC_DIRS%) do (
    if exist %%d set INC_FLAGS=!INC_FLAGS! -I%%d
)

REM Add specific include directories that we know contain header files
set INC_FLAGS=%INC_FLAGS% -IPeripheral\inc -IDevice\USBLIB\USB-Driver\inc -IDevice\USBLIB\CONFIG -IHost\USB_Host

REM Debug output to see what files and includes we found
echo Source files: %SRCS%
echo Include flags: %INC_FLAGS%

REM Set compiler flags
set FLAGS=-march=rv32imafc -mabi=ilp32f -msmall-data-limit=8 -mno-save-restore -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -Wunused -Wuninitialized -g
set ASFLAGS=%FLAGS% -x assembler %INC_FLAGS% -MMD -MP
set CPPFLAGS=%FLAGS% %INC_FLAGS% -std=gnu99 -MMD -MP
set LDFLAGS=%FLAGS% -T Ld\Link.ld -nostartfiles -Xlinker --gc-sections -Wl,-Map,"%BUILD_DIR%\CH32V203.map" --specs=nano.specs --specs=nosys.specs

REM Compile all source files
echo Compiling source files...
set OBJS=
for %%f in (%SRCS%) do (
    set SRC_FILE=%%f
    
    REM Create a unique object file name to avoid conflicts
    set OBJ_NAME=%%~nf_%%~pf
    set OBJ_NAME=!OBJ_NAME:\=_!
    set OBJ_NAME=!OBJ_NAME:/=_!
    set OBJ_FILE=%BUILD_DIR%\!OBJ_NAME!.o
    
    echo Compiling %%f to !OBJ_FILE!...
    
    REM Compile C files
    if "%%~xf"==".c" (
        riscv-none-elf-gcc %CPPFLAGS% -c %%f -o !OBJ_FILE!
        if !errorlevel! neq 0 (
            echo Error compiling %%f
            exit /b !errorlevel!
        )
    )
    
    REM Compile assembly files
    if "%%~xf"==".S" (
        riscv-none-elf-gcc %ASFLAGS% -c %%f -o !OBJ_FILE!
        if !errorlevel! neq 0 (
            echo Error compiling %%f
            exit /b !errorlevel!
        )
    )
    
    set OBJS=!OBJS! !OBJ_FILE!
)

REM Link object files
echo Linking...
echo riscv-none-elf-gcc %OBJS% -o %BUILD_DIR%\%TARGET_EXEC% %LDFLAGS%
riscv-none-elf-gcc %OBJS% -o %BUILD_DIR%\%TARGET_EXEC% %LDFLAGS%
if %errorlevel% neq 0 (
    echo Error linking
    exit /b %errorlevel%
)

REM Create hex and binary files
echo Creating hex and binary files...
riscv-none-elf-objcopy -Oihex %BUILD_DIR%\%TARGET_EXEC% %BUILD_DIR%\%TARGET_HEX%
riscv-none-elf-objcopy -Obinary %BUILD_DIR%\%TARGET_EXEC% %BUILD_DIR%\%TARGET_BIN%

echo Build complete! 
