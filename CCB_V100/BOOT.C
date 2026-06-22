/*  BOOT.C
|===================================================================================
|
|  BOOT.C  - Boot Code for Accuray Orion TCI using Zilog eZ80F91
|
|  This version is setup to run on the HC Hub board (168-96-064).    
|  This code used the standard library routines, but does not use the
|  XINU kernel or TCP/IP libraries.
|
|  This routine handles the BOOTUP and transfer to application code.
|  It will:
|     1)  If ROTSW is set to 9 at startup, then wakeup in BOOT menu.
|     2)  Else if application checksum is OK, then run it.
|     3)  Boot Menu supports these options:
|          a) Erase application FLASH area
|          b) Load HEX file to application area
|          c) set CHECKSUM value
|          d) display CHECKSUM status
|          f) Run App Code
|     4)  App can also get back into BOOT menu by setting UART0_SPR
|         register to magic value of 0x99 and rebooting (RST0).
|     5)  As a field debug aid, the LED will blink differently, depending
|         on the Bootrom and Application checksum status.
|         If application is found and both checksums are valid, then
|         the LED will blink slowly while in the bootrom menus. 
|         However - if application is not found or either checksum is
|         invalid, then the LED will blink rapidly to indicate a fault.
|         (since autoboot is disabled in this case, this LED flash it 
|          means to detect a flash corruption.)
|
|     6)  IOP Comm Proxy:
|         if ROTSW is 8 or if 'P' cmd is issued, then the eZ80 will act as
|         a communication proxy for the IO Processor and will echo all characters
|         received from host to IOP and all characters received from 
|         IOP to host.   This mode allows downloading of new IOP
|         code, as well as other simple debug tasks.
|  
|         This mode is cleared when the ROTSW is set to other than 8,
|         if the 'P' cmd was used, then a hardware reset or an Cntrl-X is
|         detected in host serial stream.
|
|
|  The application program must start at location 0x008000 and can extend
|  to the end of internal FLASH: 0x03FFFF.
|
|  A checksum value can be appended to the application HEX file using the 
|  LCHEX.EXE utility or it can be set using the 'C' command of this boot rom
|  menu, after loading the HEX file.   Note: LCHEX build of 4/15/05 or later
|  is required.  Typical LCHEX command line for app is:
|     lchex -s256 -l -fff -p -r8000,3ffff -Npdu.hex acc_pdu.hex 
|
|
|  BOOTROM program must be loaded using Zilog flash loader tools.   The Bootrom
|  checksum can be set using the 'B' command or it can be added to the 
|  bootrom hex file using lchex.  Typical command line is:
|     lchex -s32 -fff -p -r0000,7fff -Npdb.hex pdu_boot.hex 
|  After running LCHEX, the flash loader can load the DPB.HEX file which includes
|  the checksum.
|
|  This bootrom shares the internal SRAM with the application.   Once the application
|  is launched, it takes ownership of this RAM.  Upon re-entry here, it 
|  is re-initialized for bootrom usage.  No values are preserved either way.
|  External SRAM is not used or affected by this bootloader.
|
|
|  Routines in this module:
|   MAIN()  -  main loop
|   ERASE_FLASH() - erase application area of FLASH
|   HEX_LOAD() - load one HEX record into FLASH
|   INIT() - system initialization
|   TIMER0_ISR()  -  Timer 0 interrupt service routine
|   DELAY() -  delay 10msec x N
|   VERIFY_CKSUM() -  compute checksum of application code bank
|   CHK_APP()  -  check for erased FLASH
|   RUN_APP() - launch application code
|   SHOW_VERS()  - print program version string on debug port
|   HEXBYTE() - return next HEX BYTE value from character stream
|   HEXNIB() - return next HEX NIBBLE value from character stream
|   FLASH_UNLOCK()  -  unlock FLASH
|   FLASH_LOCK()  -  lock FLASH
|
|
|
|  Tools:  Zilog ZDSII V4.90 C-compiler & tools
|
|  Created:  1/11/04  S. Taylor
|  Updated:  1/11/04  S. Taylor
|===================================================================================
*/

#include <ctype.h>       // isprint()
#include <stdio.h>       // printf...

#define BOOT_C           // We are inside BOOT.C
#include "boot.h"        // global defines
#undef  BOOT_C
#include "uart.h"        // Uart routines
#include "info.h"        // INFO page routines
#include "flash.h"       // AT Flash routines

//-----------------------------------------------------------------------------
// Global CONSTANTS
//-----------------------------------------------------------------------------

//  Boot Rom program occupies the low 32KB BOOTBLOCK which can be
//  protected by hardware jumper: 0x000000-0x007FFF
//
//  Application occupies the remaining 7x32KB blocks:
//    0x008000-0x03FFFF
//

#define BOOT_BASE    0x000000          // Start of BOOT code area
#define BOOT_END     0x007FFF          // End of BOOT code area
#define APP_BASE     0x008000          // Start of Application code
#define APP_END      0x03FFFF          // End of Application code
#define CHKSUM_L     (APP_END-1)       // Location of LOW checksum byte
#define CHKSUM_H     (APP_END)         // Locationof HIGH checksum byte
#define RAM_BASE     0xC00000          // start of APP RAM 
#define RAM_END      0xC1FFFF          // end of APP RAM


#define TMR2_IVECT   0x5C



/*** Function prototypes ***/
void main (void);
BYTE hex2char();
void init(void);
BYTE verify_app_cksum(void);
BYTE chk_app(void);
void run_app(void);
void erase_flash(void);
void show_vers(void);
BYTE hexbyte(void);
BYTE hexnib(void);
void hex_load(void);
void set_app_cksum(void);
void flash_write(UINT24 addr, BYTE val);
BYTE verify_boot_cksum(void);
void set_boot_cksum(void);
BYTE flash_unlocked(void);
void interrupt tmr2_isr( void );
BYTE flash_unlock(void);
BYTE flash_lock(void);
UINT24 ram_test(
    UINT24 start,     /* starting addr */
    UINT24 stop,      /* ending addr */
    WORD  rep,        /* repeat count, 1..n */
    BYTE  verbose     /* 0=minimum printout, 1=full printout */
    );

/*** Global Variables ***/
BYTE  task_flg;
BYTE  boot_cksum_ok;
BYTE  app_cksum_ok;
BYTE  autorun;
volatile int   timer;       /* 10msec tick timer  */
WORD  lock_key;    /* lock key, must be AA55 to execute flash operations */
BYTE  segment;     /* memory address segment */
BYTE  ram_ok;      /* 1=APP RAM test OK */
BYTE  run_ramtest;  /* 1=Run RAM test, 0=skip */
UINT24  hi_addr, lo_addr;   /* high/low water marks for hex load */
UINT24  lcnt;               /* total bytes hex loaded */


/*
|----------------------------------------------------
|   MAIN() - main loop task
|----------------------------------------------------
*/
void main (void)
{
    BYTE  sec_scaler;
    BYTE  app_found;     // 1=APP code area non-blank
    char  c;
    BYTE  led_cnt;
    int   i;
    BYTE  rot_sw, new_sw, last_sw, sw_cnt;
    BYTE  iop_mode, old_iop_mode;
    UINT24 saddr = 0;
    UINT24 eaddr = 0;
    int   rep;
    int   verbose;


    /* App will set UART Scratch register to magic value 99 when jumping
     | back into bootrom.   This means we disable the auto-run mode.
     */
    if(UART0_SPR == 0x99) {
       autorun = 0;
       run_ramtest = 0;

    }
    else{
       autorun = 1;
       run_ramtest = 1;
    }
    UART0_SPR = 0x00;

    init();                             // Init HW
    show_vers();
    printf("\n>>>Set ROTSW to 9 to enter Bootrom on reset.");
    printf("\n>>>Set ROTSW to 5 to enter IOP mode on reset.");

    /* turn ON LED for 1/2 second */
    porta_img &= ~(PA4_BLINK_LED_N+PA5_COMM_LED_N+PA6_ST1_LED_N+PA7_ST2_LED_N);  /* All LED on */
    PA_DR = porta_img;
    delay(50);         /* delay 500msec */
    porta_img |= (PA4_BLINK_LED_N+PA5_COMM_LED_N+PA6_ST1_LED_N+PA7_ST2_LED_N);  /* all off */
    PA_DR = porta_img;


    iop_mode = 0;
    old_iop_mode = 0;
    rot_sw = ~PA_DR & 0x0F;
    if(rot_sw == 9){
        autorun = 0;   
    }
    else if(rot_sw == 5){
        autorun = 0;    
        iop_mode = 1;
    }
    printf("\nrot_sw:%d", rot_sw);

    /* Check BOOT checksum */
    boot_cksum_ok = verify_boot_cksum();

    /* look for APP at APP_BASE */
    if(chk_app()){
        printf("\nApp found @%06Xh", APP_BASE);
        app_found = 1;
        app_cksum_ok = verify_app_cksum();
    }
    else{
        printf("\nNo App @%06Xh", APP_BASE);
        app_found = 0;
        app_cksum_ok = 0;
    }
    /* check for code in AT Flash */
    AT_flash_init();

    /* Test External APP RAM */
    if(run_ramtest){
        printf("\nRAM Test ");
        if(ram_test(RAM_BASE, RAM_END, 1, 0) == 0){
            ram_ok = 1;
            printf("OK");
        }
        else{
            ram_ok = 0;   
            printf("Failed!");
        }
    }
    else { /* skip RAM test */
        ram_ok = 1;
    }

    /* Automatically Launch APP if everything is OK to go. 
     | Give priority to external flash app if OK.  Otherwise 
     | try for internal flash application, otherwise stay in
     | bootrom.
     */
    if(   at_flash_found    /* external AT flash application found */
       && at_flash_cksum_ok  /* has good checksum */
       && boot_cksum_ok
       && ram_ok
       && autorun){
        AT_flash_run_app();
    }
    else if(   app_found   /* internal app found */
       && app_cksum_ok
       && boot_cksum_ok
       && ram_ok
       && autorun){
        run_app();
    }
    printf("\n?-for menu\n");

    /* Otherwise run BOOT menu */
    while (1){

        if(task_flg){   /* every 10msec */
            /* Blink LED fast or slow, depending on Checksum state */
            task_flg = 0;
            sec_scaler++;
            if(sec_scaler >= led_cnt){
                sec_scaler = 0;
                if(porta_img & PA4_BLINK_LED_N){
                    porta_img &= ~PA4_BLINK_LED_N;  /* LED on */
                    PA_DR = porta_img;
                    led_cnt = 1;     /* stay ON for 10msec */
                }
                else{
                    porta_img |= PA4_BLINK_LED_N;  /* LED off */
                    PA_DR = porta_img;
                    if(boot_cksum_ok && app_cksum_ok && ram_ok)
                        led_cnt = 99;   /* stay off for 990msec off/10msec on (slow blink) */
                    else
                        led_cnt = 24;   /* fast blink (240msec off/10msec on) */
                }
            }

            /* Read and debounce RotSw */
            new_sw = ~PA_DR & 0x0F;
            if(new_sw != last_sw){
                last_sw = new_sw;
                sw_cnt = 5;  /* restart debounce counter */
            }
            else if(sw_cnt > 0){
                sw_cnt--;
            }
            else {
                if(rot_sw != last_sw){
                    rot_sw = last_sw;
                    if(!iop_mode)
                        printf("\nrot_sw:%d", rot_sw);
                    if(rot_sw == 5)
                        iop_mode = 1;
                    else
                        iop_mode = 0;
                }
            } 
        }

        /* In IOP Mode, echo all characters to/from host and IO Processor */
        if(iop_mode){
            if(old_iop_mode == 0){
                old_iop_mode = 1;
                printf("\nEntering IOP Comm Mode. <^X> to exit... \n");
                wait_tx();    /* wait for all messages to be sent */
            }
            c = if_getkey();  
            if (c == CNTL_X)
                iop_mode = 0;
            else if(c != 0)
                low_putc1(c);  /* send to pendant */
            /* echo any and all characters from Pendant to Host */
            c = if_getkey1();
            low_putc(c); 
        }
        else { /* not IOP mode */
            /* Handle normal debug menu commmands */
            if(old_iop_mode == 1){
                old_iop_mode = 0;
                printf("\nExit from IOP Comm Mode. \n");
            }
            c = if_getkey1();  /* keep IOP queue flushed */
            c = if_getkey();  /* get character (if available) */
            if(c){
                if(c != ':')
                    echochar(c);     // echo if printable
                switch(toupper(c)){
                    case '?':  /* menu */
                        show_vers();
                        printf("\n E - Erase app FLASH");
                        printf("\n B - set BOOT checksum bytes");
                        printf("\n C - set app CHECKSUM bytes");
                        printf("\n F - AT Flash Menu");
                        printf("\n G - Go to APP");
                        printf("\n I - INFO Page Menu");
                        printf("\n L - Lock/Unlock Flash Commands");
                        printf("\n M - dump Memory");
                        printf("\n P - enter IOP comm mode");
                        printf("\n R - RAM test");
                        printf("\n V - Verify app checksum");
                        printf("\n : - Load app HEX record");
                        putchar('\n');
                        break;

                    case 'B':
                        if(flash_unlocked()){
                            printf("\nOK to Write BOOT checksum (Y/N): ");
                            c = getupperchar();
                            echochar(c);     // echo if printable
                            if(c == 'Y')
                                set_boot_cksum();
                        }
                        putchar('\n');
                        break;

                    case 'C':
                        if(flash_unlocked()){
                            printf("\nOK to Write APP checksum (Y/N): ");
                            c = getupperchar();
                            echochar(c);     // echo if printable
                            if(c == 'Y'){
                                putchar('\n');
                                set_app_cksum();
                            }
                        }
                        putchar('\n');
                        break;

                    case 'E':  /* erase FLASH */
                        if(flash_unlocked()){
                            printf("\nOK to erase application in FLASH? (Y/N): ");
                            c = getupperchar();
                            echochar(c);     // echo if printable
                            if(c == 'Y'){
                                printf("\nErasing Flash");
                                wait_tx();    /* wait for all messages to be sent */
                                erase_flash();
                                printf(" done.");
                            }
                            segment = 0;
                        }
                        putchar('\n');
                        break;

                    case 'F':
                        AT_flash_menu();
                        break;

                    case 'G':
                        /* Jump to APP - even if not there or has bad checksum! */  
                        printf("\nRun App, 1=Internal Flash App, 2=External Flash App: ");
                        c = getchar();  /* get character (if available) */
                        echochar(c);     // echo if printable
                        if(c == (char)'1')   
                            run_app();
                        else if(c == (char)'2')   /* run external flash app */
                            AT_flash_run_app();
                        break;

                    case 'I':
                        /* Do INFO page menu */    
                        info_menu();
                        break;

                    case 'L':
                        printf("\nFlash Commands: ");
                        if(lock_key == 0xAA55){
                            flash_lock();
                            printf("Locked\n");
                        }
                        else{
                            flash_unlock();
                            printf("Unlocked\n");
                        }
                        break;

                    case 'M':
                        printf("\nMemory Dump <Start>,<Stop>: ");
                        gets(sbuf);
                        if(sbuf[0] == ESC){
                            putchar('\n');   
                            break;
                        }
                        i = sscanf(sbuf, "%x,%x", &saddr, &eaddr);
//                        printf("\nStart:%06X Stop:%06X i:%d [%s]", saddr, eaddr, i, sbuf);
//                        Note: there seems to be a bug in sscanf.  It sometimes returns a count greater than it converted? 
                        saddr &= 0xFFFFF0;  /* force even starting address */
                        if(i < 2)
                            eaddr = saddr + 0x00FF;  /* default to 1 page */
                        while(saddr <= eaddr){
                            if((saddr % 0x10)==0)   
                                printf("\n%06X: ", saddr);
                            printf(" %02X", *(BYTE *)saddr);
                            saddr++;
                            if(if_getkey() == ESC)
                                break;
                        }
                        putchar('\n');
                        break;

                    case 'P':  /* IOP Mode */
                        iop_mode = 1;
                        break;
  
                    case 'R':  /* RAM test */
                        printf("\nRam Test, Enter <Start>,<Stop>,<Rep>,<Verbose>: ");
                        saddr = 0xC00000;
                        eaddr = 0xC1FFFF;
                        rep = 1;
                        verbose = 1;
                        gets(sbuf);
                        if(sbuf[0] == ESC){
                            putchar('\n');   
                            break;
                        }
                        sscanf(sbuf, "%x,%x,%u,%u", &saddr, &eaddr, &rep, &verbose);
                        ram_test(saddr, eaddr, rep, verbose);
                        break;

                    case 'V':  /* verify Checksum */
                        boot_cksum_ok = verify_boot_cksum();
                        if(chk_app()){
                            printf("\nAPP");
                            app_cksum_ok = verify_app_cksum();
                        }
                        else{
                            printf("\nNo App @%06Xh", APP_BASE);
                            app_found = 0;
                            app_cksum_ok = 0;
                        }

                        if(AT_flash_chk()){
                            printf("\nAT Flash");
                            at_flash_cksum_ok = AT_flash_verify_cksum();
                        }
                        else {
                            printf("\nNo app found in AT Flash @%06Xh", AT_FLASH_BASE);
                            at_flash_found = 0;
                            at_flash_cksum_ok = 0;
                        }
                        putchar('\n');
                        break;

#if 0   // test command not used
                    case 'X':
                        printf("\nMem Fill, <Start>,<Stop>,<Value>");
                        gets(sbuf);
                        if(sbuf[0] == ESC){
                            putchar('\n');   
                            break;
                        }
                        i = sscanf(sbuf, "%x,%x,%x", &saddr, &eaddr, &rep);
                        if(i == 3){
                             printf("\nFilling %06X-%06X with %02X", saddr, eaddr, rep);
                             while(saddr <= eaddr){
                                flash_write(saddr, rep);
                                 saddr++;
                             }
                        }
                        putchar('\n');
                        break;
#endif

                    case ':':  /* load HEX record */
                        hex_load();
                        break;

                    case '\n':  /* ignore LineFeeds */
                        break;

                    default:
                        putchar('\n');
                        break;
                } /* end switch(c) */
           } /* end if getkey() */
       }  /* end if pendant */
   } // end while
} // end main



/*
|------------------------------------------------------------
|   INIT() - system initialization
|
|   This routine is called once immediately after wakeup to
|   initialize the processor and all required routines.
|
|   In general we want to do the minimum initialization here
|   that is needed to get up and running.  The application
|   code will handle the remaining init.
|------------------------------------------------------------
*/
void init(void){

    DI();   /* ensure interrupts are OFF to start */

    /* Init Port A I/O */
    porta_img = 0xFF;  /* all high (off) */
    PA_DR = porta_img;
    PA_ALT2 = 0x00;
    PA_ALT1 = 0x00;    /* all simple I/O ports */
    PA_DDR = 0x0F;     /* 0:output PB7, PB6, PB5, PB4 = outputs, 1:rest are inputs */

    init_uart();

    // Setup Timer2 for 10msec periodic interrupt
    TMR2_IER  = 0;  /* hold off Timer2 interrupts while initializing */
    TMR2_CTL = 0x00;
    set_vector( TMR2_IVECT, tmr2_isr );
    /*
    |   Reload = SysClk * Period / ClkDivisor
    |          = 50E6 * 10E-3  /  16
    |          = 31250
    */
    TMR2_RR_L = LOWBYTE(31250);
    TMR2_RR_H = HIGHBYTE(31250);
    /*
    |   Setup Control Register:
    |      TCR_BRK_STP  0x80 -Stop Timer on Breadpoint
    |      CLKSELSYS    0x00 -Use system clock source (50mhz)
    |      TMRCLKDIV16  0x08 -Divide by 16
    |      TCR_CONT_EN  0x04 -Continuous mode
    |      TCR_PRT_EN   0x01 -Programmable Reload Timer Enabled (RUN)
    */
    TMR2_CTL = 0x80 | 0x08 | 0x04 | 0x01;

    /* Enable End Of Count interrupt */
    TMR2_IER  = 0x01;


    /* Setup FLASH control registers */
    FLASH_KEY = 0xB6;   /* Unlock key #1 */
    FLASH_KEY = 0x49;   /* Unlock key #2 */
    FLASH_FDIV = 0xFF;  /* flash divisor setup for 50Mhz clock */
    FLASH_IRQ = 0x00;   /* disable interrupts */
    FLASH_PGCTL = 0x00; /* no erase cmds */
    flash_lock();       /* enable protection on all pages */

    segment = 0;        /* default HEX load segment */


    init_uart1();


    /* Init External SRAM Chip Select */
    CS1_LBR = (RAM_BASE >> 16);    /* 512K from 0xC0.0000 to 0xC3.FFFF */
    CS1_UBR = (RAM_END >> 16);    
    CS1_BMC = 0x02;    /* eZ80 bus mode (2) */
    CS1_CTL = 0x28;    /* 1 wait, enabled */
    EI();
}


/*
|-------------------------------------------------------------------------
|  TMR2_ISR()  -  Timer 2 interrupt service routine
|
|  This routine is called every 10msec as a result of Timer2 overflow.
|-------------------------------------------------------------------------
*/
void interrupt tmr2_isr( void )
{
    BYTE tmp;

//    porta_img |= PA6_ST1_LED_N;  /* blip on */
//    PA_DR = porta_img;

    tmp = TMR2_IIR;  /* clear interrupt status */

    timer++;   /* global tick timer */
    task_flg = 1;  /* time to execute next "task" in main loop */

//    porta_img &= ~PA6_ST1_LED_N;  /* blip off */
//    PA_DR = porta_img;
}

/*
|--------------------------------------------------------
|   ERASE_FLASH() - erase application area of FLASH
|
|   This routine will erase the entire application
|   area of flash.   This consists of the upper
|   7x32K blocks (0x008000-0x03FFFF).   The lower
|   32K bootblock and the INFO page are not affected.
|
|--------------------------------------------------------
*/
void erase_flash(void)
{
    BYTE page;
    

    page = FLASH_IRQ;    // clear status flags by reading IRQ register
    if(lock_key == 0xAA55){
        for(page = 16; page < 128; page++){
            DI();                 // disable interrupts
            FLASH_PAGE = page;    /* Select Info Page */
            FLASH_PGCTL = 0x02;   /* Erase entire Info Page */
            EI();                 // restore interrupt state
            if((page % 16)==0)
                putchar('.');
        }
        app_cksum_ok = 0;   /* after erase, app checksum is not longer valid */
    }
    page = FLASH_IRQ;
    if(page != 0x20)  /* anything except "done" means a problem */
        printf("\nErase Error, IRQ:%02X", page);

}


/*
|---------------------------------------------------------
|   HEX_LOAD() - load one HEX record into FLASH
|
|  This routine will load the next HEX data record
|  from the serial data stream into FLASH memory.
|  It is assumed that the starting record character
|  ':' has already be decoded, so the next character
|  in the stream should be the first byte of the
|  record length.
|
|---------------------------------------------------------
*/
void hex_load(void)
{

    BYTE *cp;                              // pointer used for reading FLASH
    BYTE len;                              // holds the HEX record length field
    BYTE record_type;                      // holds the HEX record type field
    WORD offset;                           // holds the HEX record offset field
                                           // this is the starting address of
                                           // the code image contained in the
                                           // record
    UINT24 addr;
    UINT24 saddr;
    UINT24 eaddr;
    BYTE checksum;                         // holds the HEX record checksum field
    BYTE flash_checksum;                   // holds the checksum calculated after
                                           // the FLASH has been programmed
    BYTE i;                                // temporary int



    // get the record length
    len = hexbyte();
    flash_checksum = len;               // start checksum

    // get the starting address (offset field in HEX record)
    offset = hexbyte();
    flash_checksum += offset;
    offset <<= 8;

    i = hexbyte();
    flash_checksum += i;
    offset |= i;

    // get the record type
    record_type = hexbyte();
    flash_checksum += record_type;
    if(record_type == 0x01){   /* End of File record */
        printf("\nDone");
        printf("\nAddr Range:%06X-%06Xh cnt:%u\n", lo_addr, hi_addr, lcnt);
        goto hex_done;
    }
    else if(record_type == 0x04) {  /* extended HEX record */
        i = hexbyte();         /* High byte of Segment - ignored */
        segment = hexbyte();      /* Segment value */
        checksum = hexbyte();  /* record checksum - ignored */
        goto hex_done;
    }
    else if(record_type != 0){
        printf("\n*** Bad Record Type: %02X\n", record_type);
        goto hex_done;
    }

    // write the record into FLASH
    saddr = ((UINT24)segment << 16) | offset;         // initialize the write pointer
    eaddr = saddr + len - 1;

    /* keep high/low water marks */
    if(saddr < lo_addr)
        lo_addr = saddr; 

    if(saddr < APP_END) {
        /* Internal Flash */
        if(!flash_unlocked()){  /* must be unlocked */
            goto hex_done;
        }
        else if ((saddr < APP_BASE)       /* starting range */
         || (eaddr > APP_END) ){  /* check ending address range */
            printf("\n*** Addr Range error: %06X\n", saddr);
            goto hex_done;
        }

        if((eaddr > hi_addr) && (eaddr < APP_END-2))  /* don't track checksum addresses */
            hi_addr = eaddr;    
    }
    else {
        /* External Flash */
        if(!AT_flash_unlocked()){  /* must be unlocked */
            goto hex_done;
        }
        else if ((saddr < AT_FLASH_BASE)
           || (eaddr > AT_FLASH_END) ){  
            printf("\n*** AT Flash Addr Range error: %06X\n", saddr);
            goto hex_done;
        }
        if((eaddr > hi_addr) && (eaddr < AT_FLASH_END-2))  /* don't track checksum addresses */
            hi_addr = eaddr;    
    }
    lcnt += len;  /* total # of bytes loaded */
    
    addr = saddr;
    for( i = 0; i < len; i++){
        flash_write(addr++, hexbyte());
    }

    // verify the checksum
    cp = (BYTE *)saddr;                 // initialize the read pointer
    checksum = hexbyte();               // get the HEX record checksum field

    // add the data field stored in FLASH to the checksum
    for(i = 0; i < len; i++){
        flash_checksum += *cp++;
    }

    // verify the checksum (the flash_checksum should equal zero)
    flash_checksum += checksum;
    if(flash_checksum != 0){
       printf("\n*** Bad Checksum @%06X ck:%02Xh\n", saddr, flash_checksum);
    }

    else{  /* show starting record ADDR */
       printf("\r%06X", saddr);
    }

hex_done:
    /* wait for end of line */
    while(_getkey() != '\r'){};

}



/*
|---------------------------------------
|   DELAY() -  delay 10msec x N
|---------------------------------------
*/
void delay(int dly)
{
    int stime, time;

    stime = timer;
    while(1){
        DI();  
        time = timer;  /* increments each 10msec */
        EI();
        if(time - stime >= dly)
            break;
    }
}

/*
|-------------------------------------------------------------------
|   VERIFY_APP_CKSUM() -  compute checksum of application code bank
|
|   Checksum is summation of all bytes from APP_BASE to APP_END,
|   not including the checksum bytes at APP_END-1, APP_END.
|
|-------------------------------------------------------------------
*/
BYTE verify_app_cksum(void)
{
    BYTE * cp;              // pointer used for reading FLASH
    UINT24 cksum;           // Note: 24bit add is slightly faster than 16-bit
    BYTE  ck_l;
    BYTE  ck_h;

    cp = (BYTE *)APP_BASE;
    cksum = 0;
    while(cp < (BYTE *)(APP_END-1)){
        cksum += *cp;
        cp++;
    }
    ck_l = *cp++;
    ck_h = *cp;
    cksum &= 0x00FFFF;

    printf(" Cksum: %04Xh  ", cksum);

    if( ((cksum & 0xFF)==ck_l) && ((cksum >> 8) == ck_h)) { /* checksum matches */
        printf("OK");
        return(1);
    }
    else{
        printf("BAD should be: %02X%02Xh", ck_h, ck_l);
        return(0);
    }
}

/*
|-------------------------------------------------------------------
|   SET_APP_CKSUM() -  compute and store checksum bytes
|
|   This routine will compute and write the checksum bytes
|   to the last two locations of APP code space.  It assumes
|   that these bytes have not already been written.
|-------------------------------------------------------------------
*/
void set_app_cksum(void)
{
    BYTE * cp;              // pointer used for reading FLASH
    WORD cksum;

    cp = (BYTE *)APP_BASE;
    cksum = 0;
    while(cp < (BYTE *)(APP_END-1)){
        cksum += *cp;
        cp++;
        // show progress
        if(((int)cp & 0x0000FFFF) == 0x00000000)
            putchar('.');
    }

    // write 2 checksum bytes
    flash_write(APP_END-1, cksum & 0xFF);
    flash_write(APP_END, cksum>>8);

    printf("\nStored APP cksum: %04Xh", cksum);

}



/*
|-------------------------------------------------------------------
|   CHK_APP()  -  check for erased FLASH
|-------------------------------------------------------------------
*/
BYTE chk_app(void)
{
    BYTE *cp;              // pointer used for reading FLASH

    cp = (BYTE *)APP_BASE;
    if( (*cp++ != 0xFF) || (*cp++ != 0xFF) || (*cp != 0xFF) )
        return(1);  /* code found */
    else
        return(0);  /* No code found */
}


/*
|-------------------------------------------------------------------
|   RUN_APP() - launch application code
|-------------------------------------------------------------------
*/
void run_app(void)
{
    void (*app)();                // function pointer declaration


    printf("\nLaunching App @%06X...", APP_BASE);
    wait_tx();    /* wait for all messages to be sent */
    DI();
    UART0_IER = 0;  /* disable interrupts */
    TMR2_IER = 0;
    flash_lock();
    app = (void *)APP_BASE;    /* Where to jump..  */
    app();             /* see ya!!! */
}


/*
|-------------------------------------------------------------------------
|   SHOW_VERS()  - print program version string on debug port
|--------------------------------------------------------------------------
*/
void show_vers(void)
{
    /* Show version string in format of
     |   "Version Name, 1.23 3/15/02 - Mar 15 08:19:50 2002"
     |   where Version Name and version #'s are defined
     |   in project.h file.
     */
    printf("\n\n%s, %d.%02d - %d/%02d/%02d",
        Version_Name,
        Version_Major,
        Version_Minor,
        Version_Month,
        Version_Day,
        Version_Year);
    printf(" (%s %s)",
        __TIME__,
        __DATE__);
}

/*
|-------------------------------------------------------------------
|   HEXBYTE() - return next HEX BYTE value from character stream
|-------------------------------------------------------------------
*/
BYTE hexbyte(void)
{
    BYTE val;

    val = (hexnib() << 4) + hexnib();
    return(val);
}

/*
|-------------------------------------------------------------------
|   HEXNIB() - return next HEX NIBBLE value from character stream
|-------------------------------------------------------------------
*/
BYTE hexnib(void)
{
    BYTE val;

    val = _getkey();
    val = val - '0';
    if(val > 9)
       val -= 7;
    return(val);
}


/*
|-------------------------------------------------------------------
|   FLASH_WRITE()  - write BYTE to FLASH memory
|-------------------------------------------------------------------
*/
void flash_write(UINT24 addr, BYTE val)
{
    BYTE *dp;                  // pointer used for writing FLASH

    /* check for external AT Flash address range */
    if(addr > APP_END)
        AT_flash_write(addr, val);

    /* ignore any writes outside APP area */
    else if(addr < APP_BASE)
        return;

    /* Internal Flash Write */
    if(lock_key == 0xAA55){
        dp = (BYTE *) addr;         // initialize the write pointer
        *dp = val;   // write the record into FLASH
    }
}

/*
|-------------------------------------------------------------------
|   VERIFY_BOOT_CKSUM() -  compute checksum of BOOT code bank
|
|   Checksum is summation of all bytes from APP_BASE to APP_END,
|   not including the checksum bytes at APP_END-1, APP_END.
|
|-------------------------------------------------------------------
*/
BYTE verify_boot_cksum(void)
{
    BYTE *cp;              // pointer used for reading FLASH
    WORD cksum;
    BYTE  ck_l;
    BYTE  ck_h;

    cp = (BYTE *)BOOT_BASE;
    cksum = 0;
    while(cp < (BYTE *)(BOOT_END-1)){
        cksum += *cp;
        cp++;
    }
    ck_l = *cp++;
    ck_h = *cp;

    printf("\nBoot Cksum: %04Xh  ", cksum);

    if( ((cksum & 0xFF)==ck_l) && ((cksum >> 8) == ck_h)) { /* checksum matches */
        printf("OK");
        return(1);
    }
    else{
        printf("BAD should be: %02X%02Xh", ck_h, ck_l);
        return(0);
    }
}


/*
|-------------------------------------------------------------------
|   SET_BOOT_CKSUM() -  compute and store BOOT checksum bytes
|
|   This routine will compute and write the checksum bytes
|   to the last two locations of BOOT code space.  It assumes
|   that these bytes have not already been written.
|-------------------------------------------------------------------
*/
void set_boot_cksum(void)
{
    BYTE *cp;                  // pointer to FLASH
    WORD cksum;
    WORD val;

    cp = (BYTE *)BOOT_BASE;
    cksum = 0;
    while(cp < (BYTE *)(BOOT_END-1)){
        cksum += *cp;
        cp++;
    }

    // write 2 checksum bytes
    // (Note cannot use FLASH_WRITE() because its outside APP area )

    if(lock_key == 0xAA55){
        FLASH_KEY = 0xB6;   /* Unlock key #1 */
        FLASH_KEY = 0x49;   /* Unlock key #2 */
        FLASH_PROT = 0x00;  /* unlock BOOTROM */

        cp = (BYTE *) BOOT_END-1;         // initialize the write pointer
        *cp = cksum & 0xFF;
        cp++;
        *cp = cksum >> 8;

        FLASH_KEY = 0xB6;   /* Unlock key #1 */c:\Keil\C51\bin\oh51 dib.omf HEXFILE (dbx.hex)
lchex  -t -fff -p -r1000,3fff -Nesm.hex dbx.hex 
del dbx.hex
copy esm*.hex "c:\program files\Windows NT\HyperTerminal"
pause                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 _cnt(void)
{
    hi_addr = 0;
    lo_addr = 0xFFFFFF;
    lcnt = 0; 
}

/* end BOOT.C */