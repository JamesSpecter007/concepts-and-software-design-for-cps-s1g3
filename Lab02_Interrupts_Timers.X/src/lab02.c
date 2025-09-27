#include "lab02.h"

#include <xc.h>
#include <p33Fxxxx.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL
#include <libpic30.h>

#include "types.h"
#include "lcd.h"
#include "led.h"

#define FCY_EXT 32768

volatile uint8_t global_seconds = 0;
volatile uint8_t global_milliseconds = 0;
uint8_t global_minutes = 0;

void initialize_timer()
{
    // Enable RTC Oscillator -> this effectively does OSCCONbits.LPOSCEN = 1
    // but the OSCCON register is lock protected. That means you would have to 
    // write a specific sequence of numbers to the register OSCCONL. After that 
    // the write access to OSCCONL will be enabled for one instruction cycle.
    // The function __builtin_write_OSCCONL(val) does the unlocking sequence and
    // afterwards writes the value val to that register. (OSCCONL represents the
    // lower 8 bits of the register OSCCON)
    __builtin_write_OSCCONL(OSCCONL | 2);

    // Disable the Timers
    T1CONbits.TON = 0;
    T2CONbits.TON = 0;
    T3CONbits.TON = 0;

    // Set Prescaler
    T1CONbits.TCKPS = 0b11; //using 4th clock prescaler configuration
    T2CONbits.TCKPS = 0b11; //using 4th clock prescaler configuration
    T3CONbits.TCKPS = 0b00; //using first clock prescaler configuration

    // Set Clock Source
    T1CONbits.TCS = 1; // Using external clock source
    T2CONbits.TCS = 0; // Using instruction cycle clock source
    T3CONbits.TCS = 0; // Using instruction cycle clock source
    
    // Set Gated Timer Mode -> don't use gating
    T1CONbits.TGATE = 0;
    T2CONbits.TGATE = 0;
    T3CONbits.TGATE = 0;

    // T1: Set External Clock Input Synchronization -> no sync
    T1CONbits.TSYNC = 0;

    // Load Timer Periods
    PR1 = 128; // calculation: 32.768KHz x 1:256 x 1s = 128
    PR2 = 100; // calculation: 12.8MHz x 1:256 x 2 ms = 100
    PR3 = 65535; // calculation: 2^16-1
    
    // Reset Timer Values
    TMR1 = 0x00;
    TMR2 = 0x00;
    TMR3 = 0x00;

    // Set Interrupt Priority
    IPC0bits.T1IP = 0x01; //priority is set to 1
    IPC1bits.T2IP = 0x01; //priority is set to 1

    // Clear Interrupt Flags
    IFS0bits.T1IF = 0;
    IFS0bits.T2IF = 0;

    // Enable Interrupts
    IEC0bits.T1IE = 1;
    IEC0bits.T2IE = 1;

    // Enable the Timers
    T1CONbits.TON = 1;
    T2CONbits.TON = 1;
    T3CONbits.TON = 1;

}

void timer_loop()
{
    // print assignment information
    lcd_printf("Lab02: Int & Timer");
    lcd_locate(0, 1);
    lcd_printf("Group: Session3Group1");
    
    uint16_t i = 0;
    while(TRUE) {
        if (i == 2000){
            lcd_locate(0,6);
            lcd_printf("c = %d\r\nd = %.4f", TMR3, TMR3/12800.0);
            
            TOGGLELED(LED3_PORT);

            if (global_seconds >= 60) {
                global_minutes++;
                global_seconds -= 60;
            }
            if (global_milliseconds >= 1000) {
                global_milliseconds -= 1000;
            }
            
            lcd_locate(0,3);
            lcd_printf("mm:ss.xxx\r\n%02d:%02d.%03d", global_minutes, global_seconds, global_milliseconds);
            
            TMR3 = 0x00;
            i = 0;
        }
        i++;
    }
}

void __attribute__((__interrupt__, __shadow__, __auto_psv__)) _T1Interrupt(void)
{ // invoked every second
    global_seconds++;
    IFS0bits.T1IF = 0;
    TOGGLELED(LED2_PORT);
}

void __attribute__((__interrupt__, __shadow__, __auto_psv__)) _T2Interrupt(void)
{ // invoked every 2 milliseconds
    global_milliseconds += 2;
    IFS0bits.T2IF = 0;
    TOGGLELED(LED1_PORT);
}
