#include "lab04.h"

#include <xc.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL
#include <libpic30.h>

#include "math.h"

#include "types.h"
#include "lcd.h"
#include "led.h"
#include "dac.h"

// signal parameter
#define SINE_WAVE_FREQUENCY 10       // Sine wave frequency in Hz
#define SAMPLE_RATE 30               // Sample rate in Hz-- normal double the the frequency 
#define MIN_VOLTAGE 1.0               // Minimum voltage of the signal in Volts
#define MAX_VOLTAGE 3.0                // Maximum voltage of the signal in Volts

/*
 * Timer code
 */

#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

void timer_initialize()
{
    __builtin_write_OSCCONL(OSCCONL | 2);
    // configure timer
    CLEARBIT(T3CONbits.TON); // Disabe Timer 3
    T3CONbits.TCKPS = TCKPS_256; // Select 1:256 Prescaler
    CLEARBIT(T3CONbits.TCS); // Select internal instruction cycle clock
    CLEARBIT(T23CONbits.TGATE); // Disable Gated Timer mode
    PR3 = 342.46; // Load the period value
    TMR3 = 0x00; // Clear timer register
    IPC0bits.T3IP = 0x03; // Set Timer3 Interrupt Priority Level
    CLEARBIT(IFS0bits.T3IF); // Clear Timer3 Interrupt Flag
    SETBIT(IEC0bits.T3IE); // Enable Timer3 interrupt
    SETBIT(T3CONbits.TON); // Start Timer
}

/*
 * main loop
 */

void main_loop()
{
    // print assignment information
    lcd_printf("Lab04: Wave");
    lcd_locate(0, 1);
    lcd_printf("Group: GroupName");
    
    while(TRUE) {
        

    }
}

