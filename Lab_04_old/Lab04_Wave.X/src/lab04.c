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
#define PI 3.14159;
#define F_SIGNAL 10; //Frequenz in Hz
#define SAMPLE_RATE 300; // Sample rate in Hz
#define V_AMPLITUDE 1.0; // Amplitude of the sine wave in volts (from 1V to 3V, amplitude is 1V)
#define V_OFFSET 2.0;// Offset of the sine wave in volts ((3V + 1V) / 2 = 2V)

// Convert interrupt frequency to timer ticks
#define TIMER_TICKS(freq) ((FCY / 8 / (freq)) - 1)


volatile double V_out = 0; //define V_out as a volatile golbal variable
volatile uint16_t timer_counter = 0;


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

    //Diable the Timers
    T3CONbits.TON = 0;
    
    //Set Prescaler
    T3CONbits.TCKPS = 0b00; // 1:1 prescaler

    //Set Clock Source
    T3CONbits.TCS = 0;

    //Set Gated Timer MOdce -> don#t use gating
    T3CONbits.TGATE = 0;

    //Load Timer Periods
    //PR3 = TIMER_TICKS(SAMPLE_RATE);
    PR3=342;
    // Set Interrupt Priority
    // This is optional, as we usually set up all the interrupts to priority of 1
    //IPC0bits.T3IP = 0x01; //priority is set to 1

    // Clear Interrupt Flags
    IFS0bits.T3IF = 0;

     // Enable Interrupts
    IEC0bits.T3IE = 1;

    // Enable the Timers
    T3CONbits.TON = 1;
}   

/*
 * main loop
 */

void main_loop()
{
    // print assignment information
    lcd_printf("Lab04: Sine_Wave");
    lcd_locate(0, 1);
    lcd_printf("Group: S3G1");
    
    while(TRUE) { }
}

// Timer 3 Interrupt service Routine
void __attribute__((__interrupt__)) _T3Interrupt(void) {

    //clear interrupt flag
    IFS0bits.T3IF = 0;
    V_out = (V_AMPLITUDE * sin((2 * PI * F_SIGNAL * timer_counter) / SAMPLE_RATE)) + V_OFFSET;
    timer_counter++;
    if(timer_counter >= SAMPLE_RATE) {
        timer_counter = 0;
    }

    // Update the DAC with the new value
    dac_set_output(V_out);

    // Toggle LED 1
    TOGGLELED(LED1_PORT);
}