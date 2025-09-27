#include "lab03.h"

#include <xc.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL
#include <libpic30.h>

#include "types.h"
#include "lcd.h"
#include "led.h"

/*
 * DAC code
 */

#define DAC_CS_TRIS TRISDbits.TRISD8
#define DAC_SDI_TRIS TRISBbits.TRISB10
#define DAC_SCK_TRIS TRISBbits.TRISB11
#define DAC_LDAC_TRIS TRISBbits.TRISB13
    
#define DAC_CS_PORT PORTDbits.RD8
#define DAC_SDI_PORT PORTBbits.RB10
#define DAC_SCK_PORT PORTBbits.RB11
#define DAC_LDAC_PORT PORTBbits.RB13

#define DAC_SDI_AD1CFG AD1PCFGLbits.PCFG10
#define DAC_SCK_AD1CFG AD1PCFGLbits.PCFG11
#define DAC_LDAC_AD1CFG AD1PCFGLbits.PCFG13

#define DAC_SDI_AD2CFG AD2PCFGLbits.PCFG10
#define DAC_SCK_AD2CFG AD2PCFGLbits.PCFG11
#define DAC_LDAC_AD2CFG AD2PCFGLbits.PCFG13

volatile uint16_t timer_counter;

void dac_initialize()
{
    // set AN10, AN11 AN13 to digital mode
    // this means AN10 will become RB10, AN11->RB11, AN13->RB13
    // see datasheet 11.3
    SETBIT(DAC_SDI_AD1CFG);
    SETBIT(DAC_SCK_AD1CFG);
    SETBIT(DAC_LDAC_AD1CFG);
    
    SETBIT(DAC_SDI_AD2CFG);
    SETBIT(DAC_SCK_AD2CFG);
    SETBIT(DAC_LDAC_AD2CFG);
    
    // set RD8, RB10, RB11, RB13 as output pins
    CLEARBIT(DAC_CS_TRIS);
    CLEARBIT(DAC_SDI_TRIS);
    CLEARBIT(DAC_SCK_TRIS);
    CLEARBIT(DAC_LDAC_TRIS);
    
    
    
    // set default state: CS=1, SCK=0, SDI=0, LDAC=1
    DAC_CS_PORT = 1;
    DAC_SDI_PORT = 0;
    DAC_SCK_PORT = 0;
    DAC_LDAC_PORT = 1;
    
    //Clear bits
    //CLEARBIT(DAC_CS_PORT);
    //CLEARBIT(DAC_SDI_PORT);
    //CLEARBIT(DAC_SCK_PORT);
    //CLEARBIT(DAC_LDAC_PORT);
}

/*
 * Timer code
 */

#define FCY_EXT   32768UL

#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

void timer_initialize()
{
    // Enable RTC Oscillator -> this effectively does OSCCONbits.LPOSCEN = 1
    // but the OSCCON register is lock protected. That means you would have to 
    // write a specific sequence of numbers to the register OSCCONL. After that 
    // the write access to OSCCONL will be enabled for one instruction cycle.
    // The function __builtin_write_OSCCONL(val) does the unlocking sequence and
    // afterwards writes the value val to that register. (OSCCONL represents the
    // lower 8 bits of the register OSCCON)
    __builtin_write_OSCCONL(OSCCONL | 2);
    // configure timer
    CLEARBIT(T2CONbits.TON); // Disabe Timer 2
    T2CONbits.TCKPS = TCKPS_256; // Select 1:256 Prescaler
    CLEARBIT(T2CONbits.TCS); // Select internal instruction cycle clock
    CLEARBIT(T2CONbits.TGATE); // Disable Gated Timer mode
    PR2 = 50; // Load the period value
    TMR2 = 0x00; // Clear timer register
    IPC1bits.T2IP = 0x03; // Set Timer2 Interrupt Priority Level
    CLEARBIT(IFS0bits.T2IF); // Clear Timer2 Interrupt Flag
    SETBIT(IEC0bits.T2IE); // Enable Timer2 interrupt
    SETBIT(T2CONbits.TON); // Start Timer
}

// interrupt service routine?
void __attribute__((__interrupt__)) _T2Interrupt(void)
{
    timer_counter++;
    CLEARBIT(IFS0bits.T2IF);
    
}

/*
 * main loop
 */

void function(uint16_t array[16]) {
        
    CLEARBIT(DAC_CS_PORT);
    Nop();
    size_t i=0;
    for (i; i<16; i++) {
        //lcd_printf("%d", array[i]);
        DAC_SDI_PORT = array[i];
        Nop();
        DAC_SCK_PORT ^= 1;
        Nop();
        DAC_SCK_PORT ^= 1;
        Nop();
    }
        
    SETBIT(DAC_CS_PORT);
    Nop();
    CLEARBIT(DAC_SDI_PORT);
    Nop();
      
    CLEARBIT(DAC_LDAC_PORT);
    Nop();
    Nop();
    SETBIT(DAC_LDAC_PORT);
}

void main_loop()
{
    // print assignment information
    lcd_printf("Lab03: DAC");
    lcd_locate(0, 1);
    lcd_printf("Group: S3G1");
    
    //lcd_locate(0, 4);
    int array_1V[16] = {0,0,0,1,0,0,1,1,1,1,1,0,0,1,0,0};
    int array_2_5V[16] = {0,0,0,1,1,0,0,1,1,1,1,0,0,1,0,0};
    int array_3_5V[16] = {0,0,0,1,1,1,0,1,1,1,1,0,0,1,0,0};
    
    
    while(TRUE)
    {
        // main loop code
        function(array_1V);
        timer_counter = 0;
        while(timer_counter<500){
            Nop();
        }
        TOGGLELED(LED1_PORT);
        function(array_2_5V);
        timer_counter = 0;
        while(timer_counter<2000){
            Nop();
        }
        TOGGLELED(LED1_PORT);
        function(array_3_5V);
        timer_counter = 0;
        while(timer_counter<1000){
            Nop();
        }
        TOGGLELED(LED1_PORT);
        
    }
}
