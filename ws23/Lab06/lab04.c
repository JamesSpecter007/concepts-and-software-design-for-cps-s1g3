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

// tristate register
#define DAC_CS_TRIS TRISDbits.TRISD8
#define DAC_SDI_TRIS TRISBbits.TRISB10
#define DAC_SCK_TRIS TRISBbits.TRISB11
#define DAC_LDAC_TRIS TRISBbits.TRISB13

// port register
#define DAC_CS_PORT PORTDbits.RD8
#define DAC_SDI_PORT PORTBbits.RB10
#define DAC_SCK_PORT PORTBbits.RB11
#define DAC_LDAC_PORT PORTBbits.RB13

// analog to digital converter 1 port configuration register
#define DAC_SDI_AD1CFG AD1PCFGLbits.PCFG10
#define DAC_SCK_AD1CFG AD1PCFGLbits.PCFG11
#define DAC_LDAC_AD1CFG AD1PCFGLbits.PCFG13

// analog to digital converter 2 port configuration register
#define DAC_SDI_AD2CFG AD2PCFGLbits.PCFG10
#define DAC_SCK_AD2CFG AD2PCFGLbits.PCFG11
#define DAC_LDAC_AD2CFG AD2PCFGLbits.PCFG13

// signal parameter
#define SINE_WAVE_FREQUENCY 10       // Sine wave frequency in Hz
#define SAMPLE_RATE 30               // Sample rate in Hz-- normal double the the frequency 
#define MIN_VOLTAGE 1.0               // Minimum voltage of the signal in Volts
#define MAX_VOLTAGE 3.0                // Maximum voltage of the signal in Volts

volatile uint16_t sample_number = 0;
/*
 * Timer code
 */

#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

void dac_initialize()
{
    // set AN10, AN11 AN13 to digital mode
    // this means AN10 will become RB10, AN11->RB11, AN13->RB13
    // see datasheet 11.3
    
    // set RD8, RB10, RB11, RB13 as output pins
    
    // set default state: CS=on, SCK=off, SDI=off, LDAC=on
       // set default state: CS=on, SCK=off, SDI=off, LDAC=on
    DAC_SDI_AD1CFG=1;
    DAC_SCK_AD1CFG=1;
    DAC_LDAC_AD1CFG=1;
    
    DAC_SDI_AD2CFG=1;
    DAC_SCK_AD2CFG=1;
    DAC_LDAC_AD2CFG=1;
    
    // set RD8, RB10, RB11, RB13 as output pins
    DAC_CS_TRIS=0;
    DAC_SDI_TRIS=0;
    DAC_SCK_TRIS=0;
    DAC_LDAC_TRIS=0;
    
    // set default state: CS=1, SCK=0, SDI=0, LDAC=1
    DAC_CS_PORT = 1;
    DAC_SDI_PORT = 0;
    DAC_SCK_PORT = 0;
    DAC_LDAC_PORT = 1;
    
}



void dac_send(uint16_t command)
{
    DAC_CS_PORT = 0; // Set CS low to start communication
    Nop();
    int i;
    for (i = 15; i >= 0; i--) {
        DAC_SDI_PORT = (command >> i) & 1; // Send each bit starting from MSB
        Nop();
        DAC_SCK_PORT = 1; // Toggle clock to latch the bit
        Nop();
        Nop(); 
        DAC_SCK_PORT = 0;
        Nop();
        Nop(); 
    }
    
    DAC_CS_PORT=1;
    Nop();
    DAC_SDI_PORT=0;
    Nop();
      
    DAC_LDAC_PORT=0;
    Nop();
    Nop();
    DAC_LDAC_PORT=1;
}


void dac_convert_milli_volt(uint16_t milliVolt)
{
    // for 0-1000 mV maps to 0-4095 for a 12-bit DAC
     uint16_t digitalValue = ((milliVolt - 1000) * 4095) / 2000;
    // Prepare the DAC command, assuming a specific command format
    //uint16_t dacCommand = 0x1000 | (digitalValue & 0x0FFF); 
    //uint16_t dacCommand = (digitalValue << 4) | 0x1000;
    // Extracting the upper 4 bits and setting the 5th bit to 1
    uint16_t upperBits = (digitalValue >> 8) | 0x10; // 0x10 represents 00010000 in binary

// Extracting the lower 8 bits
    uint8_t lowerBits = digitalValue & 0xFF;

// Combining upper and lower bits
    uint16_t dacCommand = (upperBits << 8) | lowerBits;
    // Send the command to the DAC
    dac_send(dacCommand); 
}


/*
 * main loop
 */
void timer_initialize()
{
   __builtin_write_OSCCONL(OSCCONL | 2);
    // configure timer
    CLEARBIT(T2CONbits.TON); // Disabe Timer 2
    T2CONbits.TCKPS = TCKPS_256; // Select 1:256 Prescaler
    CLEARBIT(T2CONbits.TCS); // Select internal instruction cycle clock
    CLEARBIT(T2CONbits.TGATE); // Disable Gated Timer mode
    PR2 = 342; // Load the period value
    TMR2 = 0x00; // Clear timer register
    IPC1bits.T2IP = 0x03; // Set Timer2 Interrupt Priority Level
    CLEARBIT(IFS0bits.T2IF); // Clear Timer2 Interrupt Flag
    SETBIT(IEC0bits.T2IE); // Enable Timer2 interrupt
    SETBIT(T2CONbits.TON); // Start Timer
}
void __attribute__((__interrupt__, no_auto_psv)) _T2Interrupt(void)
{    
    float omega_signal = 2 * 3.14159265 * SINE_WAVE_FREQUENCY;
    float time = (float)sample_number / SAMPLE_RATE;
    float voltage = ((MAX_VOLTAGE - MIN_VOLTAGE) / 2.0) * sin(omega_signal * time) + ((MAX_VOLTAGE + MIN_VOLTAGE) / 2.0);   
    // Convert voltage to milliVolt and perform DAC conversion
    uint16_t milliVolt = (uint16_t)((voltage + 1.0) * 500); // Convert -1.0V to 1.0V range to 0-1000 mV
    dac_convert_milli_volt(milliVolt);
    
    // Toggle LED 1
    TOGGLELED(LED1_PORT);
    
    sample_number++;
    if (sample_number >= SAMPLE_RATE) {
        sample_number = 0; // Reset sample number 
    }
    
    CLEARBIT(IFS0bits.T3IF); // Clear Timer3 Interrupt Flag
}


void main_loop()
{
    // print assignment information
    lcd_printf("Lab04: Wave");
    lcd_locate(0, 1);
    lcd_printf("Group: Group11");
    
    while(TRUE) {
        

    }
}


