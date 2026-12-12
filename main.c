/* C64 code for boot menu
 *
 * Copyright (C) 2026 Holger Gryska <r107sl@web.de>
 * MIT License
 *
 ******************************************************************************
 * Derived from DraBrowse V1.0C 8 Bit (27.12.2009)
 * Copyright (C) 2009 Sascha Bader
 *
 * The code can be used freely as long as you retain
 * a notice describing original source and author.
 *
 * THE PROGRAMS ARE DISTRIBUTED IN THE HOPE THAT THEY WILL BE USEFUL,
 * BUT WITHOUT ANY WARRANTY. USE THEM AT YOUR OWN RISK!
 */

#include <stdio.h>
#include <c64.h>
#include "screen.h"
#include "rbcp.h"

#define REPEAT_DELAY 8                           // delay for scrolling (frames)

static const char rbcp[1024] = { 0x00 };         // rbcp back-channel region

/* string "One ROM Image Selection" (avoid PETSCII conversion) */
static const char scrHeader[] = { 79,110,101,32,82,79,77,32,73,109,97,103,101,
                                  32,83,101,108,101,99,116,105,111,110,0 };
/* string "Firmware" (avoid PETSCII conversion) */
static const char scrFooter[] = { 70,105,114,109,119,97,114,101,0 };

static const char msgError[32*8] = { "enter rbcp cmd-resp failed      "
                                     "wrong rbcp protocol version     "
                                     "read selection from flash failed"
                                     "get flash slot info failed      "
                                     "no rom image found to boot      "
                                     "get device version failed       "
                                     "write selection to flash failed "
                                     "load rom image failed           " };

extern unsigned char error;
#pragma zpsym ("error");
extern unsigned char nrSets;
#pragma zpsym ("nrSets");
extern unsigned char selSet;
#pragma zpsym ("selSet");
unsigned char scrollTimer = 0;
unsigned char running = 1;

void printEntry(unsigned char menuEntry)
{
    if (menuEntry == selSet) { reverS(1); }
    else { reverS(0); }
    printSxy(2, menuEntry + 1, &rbcp[(menuEntry << 5) + RBCP_NAME]);
    reverS(0);
}

void printSets(void)
{
    unsigned char menuEntry;
    for (menuEntry = nrSets; menuEntry > 0; --menuEntry) {
        printEntry(menuEntry);
    }
}

void initScreen(void)
{
    reverS(0);                                   // intitialize screen
    textColor(BACKC);
    clrScr();
    VIC.ctrl1 |= 0x10;                           // enable screen
    drawFrame();
    reverS(1);
    printSxy(8, 0, scrHeader);

    if (error == 0x00) {    
        printSxy(12, SCREENH-1, scrFooter);      // print menu screen
        printSxy(21, SCREENH-1, &rbcp[RBCP_DEVICE_VERSION]);
        reverS(0);
        textColor(TEXTC);
        printSets();
    }
    else {
        reverS(0);                               // print error screen
        textColor(ERRORC);
        printSxy(2, 2, &msgError[--error << 5]);
        while(1);
    }
}

void updateSets(unsigned char lastSelected)
{
    printEntry(lastSelected);
    printEntry(selSet);
}

void handleInput(void)
{
    unsigned char curDown, anyShift, isEnter, lastSel;

    CIA1.pra = 0xFE;                             // row PA0: enter PB1 and cursor down PB7
    isEnter = !(CIA1.prb & 0x02);
    curDown = !(CIA1.prb & 0x80);

    CIA1.pra = 0xFD;                             // row PA1: left shift PB7
    anyShift = !(CIA1.prb & 0x80);
    CIA1.pra = 0xBF;                             // row PA6: right shift PB4
    anyShift |= !(CIA1.prb & 0x10);

    if (curDown) {
        if (scrollTimer == 0) {
            lastSel = selSet;
            if (anyShift) {                      // cursor up pressed
                if (--selSet == 0) ++selSet;
            } else {                             // cursor down pressed
                if (++selSet == nrSets) --selSet;
            }
            scrollTimer = REPEAT_DELAY;
            updateSets(lastSel);
        }
    } else { scrollTimer = 0; }

    if (isEnter) {                               // if enter pressed
        running = 0;                             //   leave menu and hand back selected set
    }

    if (scrollTimer > 0) --scrollTimer;
}

void main(void)
{
    initScreen();
    
    if (nrSets > 22) { nrSets = 22; }            // limit ROM sets to 22 including boot kernal
    if (nrSets < selSet) { selSet = 1; }

    while (running)
    {    
        printSets();
        handleInput();
        waitVsync();                             // sync with screen to avoid flickering
    }

    VIC.ctrl1 &= ~0x10;                          // disable and clear screen
    clrScr();                                    // to avoid badlines for RBCP
    return;                                      // selected ROM set in selSel
}
