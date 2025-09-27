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
#define SAMPLE_RATE 300               // Sample rate in Hz-- normal double the the frequency 
#define MIN_VOLTAGE 1.0               // Minimum voltage of the signal in Volts
#define MAX_VOLTAGE 3.0                // Maximum voltage of the signal in Volts
#define test 0b0001000000000000
#define test2 0b0001111111111111
// Convert interrupt frequency to timer ticks
#define TIMER_TICKS(freq) ((FCY / 256 / (freq)))


/*
 * Timer code
 */

#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

volatile uint16_t sample_number = 0;

void timer_initialize()
{
     __builtin_write_OSCCONL(OSCCONL | 2);
    // configure timer
    CLEARBIT(T3CONbits.TON); // Disabe Timer 2
    T3CONbits.TCKPS = TCKPS_256; // Select 1:256 Prescaler
    CLEARBIT(T3CONbits.TCS); // Select internal instruction cycle clock
    CLEARBIT(T3CONbits.TGATE); // Disable Gated Timer mode
    PR3 = TIMER_TICKS(SAMPLE_RATE); // Load the period value
    //PR3 = 10000;
    TMR3 = 0x00; // Clear timer register
    //IPC1bits.T3IP = 0x03; // Set Timer2 Interrupt Priority Level
    CLEARBIT(IFS0bits.T3IF); // Clear Timer2 Interrupt Flag
    SETBIT(IEC0bits.T3IE); // Enable Timer2 interrupt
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
    lcd_printf("Group: S3G1");
    
    while(TRUE) { }
}

void __attribute__((__interrupt__, __auto_psv__)) _T3Interrupt(void)
{   
    float omega_signal = 2 * 3.14159265 * SINE_WAVE_FREQUENCY;
    float time = (float)sample_number / SAMPLE_RATE;
    float voltage = ((MAX_VOLTAGE - MIN_VOLTAGE) / 2.0) * sin(omega_signal * time) + ((MAX_VOLTAGE + MIN_VOLTAGE) / 2.0);   
    //float voltage = 1 * sin(omega_signal * time) + ((MAX_VOLTAGE + MIN_VOLTAGE) / 2.0);   
    // Convert voltage to milliVolt and perform DAC conversion
    uint16_t milliVolt = (uint16_t)(voltage * 1000);
    
    //lcd_locate(0, 2);
    //lcd_printf("%d",milliVolt);
    dac_convert_milli_volt(milliVolt);
    //uint16_t digitalValue = (uint16_t)(((milliVolt) / 4000.0) * 4095);
    //lcd_locate(0, 3);
    //lcd_printf("%d",digitalValue);
    //uint16_t digitalValue = ((milliVolt-1000) * 4095) / 2000;
    // Prepare the DAC command, assuming a specific command format
    //uint16_t dacCommand = 0x1000 | (digitalValue & 0x0FFF); 
    //uint16_t dacCommand = (digitalValue << 4) | 0x1000;
    //dac_send(test2);
     TOGGLELED(LED1_PORT);
    //TOGGLELED(LED2_PORT);
    
    sample_number++;
    if (sample_number >= SAMPLE_RATE) {
        sample_number = 0; // Reset sample number 
    }
    
    CLEARBIT(IFS0bits.T3IF); // Clear Timer3 Interrupt Flag
}