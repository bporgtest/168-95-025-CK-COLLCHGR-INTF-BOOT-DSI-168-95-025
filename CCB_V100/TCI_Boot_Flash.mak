SHELL = cmd.exe

#
# ZDS II Make File - TCI_Boot, Flash
#

CC = @C:\PROGRA~1\ZiLOG\ZDSII_~1.1\bin\eZ80cc
ASM = @C:\PROGRA~1\ZiLOG\ZDSII_~1.1\bin\eZ80asm
LINK = @C:\PROGRA~1\ZiLOG\ZDSII_~1.1\bin\eZ80link
LIB = @C:\PROGRA~1\ZiLOG\ZDSII_~1.1\bin\eZ80lib
WEBTOC = @C:\PROGRA~1\ZiLOG\ZDSII_~1.1\bin\mkwebpage

CFLAGS =  \
 -alias -asm -bitfieldsize:24 -charsize:8 -const:ROM -debug  \
 -define:_EZ80F91 -define:_EZ80ACCLAIM! -doublesize:32 -NOexpmac  \
 -floatsize:32 -NOfplib -NOgenprintf -globalcopy -globalcse  \
 -globalfold -intsize:24 -intsrc -intrinsic -jmpopt -keepasm  \
 -keeplst -list -NOlistinc -localcopy -localcse -localfold  \
 -longsize:32 -loopopt -optspeed -maxerrs:50 -NOmodsect -peephole  \
 -NOpromote -quiet -sdiopt -shortsize:16  \
 -stdinc:"C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std;C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog"  \
 -strict -NOwatch -cpu:EZ80F91  \
 -asmsw:" -cpu:EZ80F91 -define:_EZ80ACCLAIM!=1 -include:C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std;C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog"

AFLAGS =  \
 -debug -define:_EZ80ACCLAIM!=1 -genobj -NOigcase  \
 -include:"C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std;C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog"  \
 -list -NOlistmac -name -pagelen:56 -pagewidth:80 -quiet -sdiopt  \
 -warn -NOzmasm -cpu:EZ80F91

OUTDIR = D:\PROJ\Accuray\Orion\TCI\Boot_TCI\

Flash: TCI_Boot

deltarget: 
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.lod  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.lod
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.hex  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.hex

clean: 
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.lod  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.lod
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.hex  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\CCI_Boot.hex
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.obj
	@if exist D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.obj  \
            del D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.obj

rebuildall: clean Flash

relink: deltarget Flash

LIBS = 

OBJS =  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.obj  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.obj

TCI_Boot: $(OBJS)
	 $(LINK)  @D:\PROJ\Accuray\Orion\TCI\Boot_TCI\TCI_Boot_Flash.linkcmd

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.asm  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\intvect.inc
	 $(ASM)  $(AFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\zsldevinit.asm

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.C  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Format.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdarg.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stddef.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\CTYPE.H  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\defines.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\eZ80L92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80190.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F91.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F93.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\gpio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uart.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uartdefs.h  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.H
	 $(CC)  $(CFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.C

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.C  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Format.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdarg.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stddef.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\CTYPE.H  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\defines.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\eZ80L92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80190.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F91.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F93.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\gpio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uart.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uartdefs.h  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.H
	 $(CC)  $(CFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.C

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.C  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Format.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdarg.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stddef.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\CTYPE.H  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\defines.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\eZ80L92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80190.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F91.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F93.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\gpio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uart.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uartdefs.h  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.H
	 $(CC)  $(CFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\INFO.C

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.C  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Format.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdarg.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stddef.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\CTYPE.H  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\std\Stdio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\defines.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\eZ80L92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80190.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F91.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F92.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F93.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\gpio.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uart.h  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\uartdefs.h  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\BOOT.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.H  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\UART.H
	 $(CC)  $(CFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\FLASH.C

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.asm
	 $(ASM)  $(AFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\cstartup.asm

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.asm
	 $(ASM)  $(AFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\vectors24.asm

D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.obj :  \
            D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.asm  \
            C:\PROGRA~1\ZiLOG\ZDSII_~1.1\include\zilog\ez80F91.inc
	 $(ASM)  $(AFLAGS) D:\PROJ\Accuray\Orion\TCI\Boot_TCI\init_params_f91.asm

