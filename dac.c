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
volatile uint16_t sample_number = 0;
void dac_initialize()
{
    // set AN10, AN11 AN13 to digital mode
    // this means AN10 will become RB10, AN11->RB11, AN13->RB13
    // see datasheet 11.3
    
    // set RD8, RB10, RB11, RB13 as output pins
    
    // set default state: CS=on, SCK=off, SDI=off, LDAC=on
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
    

}
void dac_send(uint16_t command)
{
    DAC_CS_PORT = 0; // Set CS low to start communication
    Nop();
    for (int i = 15; i >= 0; i--) {
    //size_t i = 16;
    //for(i; i>0; i--){
        //DAC_SDI_PORT = (command & BV(i-1)) >>(i-1);
        DAC_SDI_PORT = (command >> i) & 1; // Send each bit starting from MSB
        Nop();
        DAC_SCK_PORT = 1; // Toggle clock to latch the bit
        nop();
        nop(); 
        DAC_SCK_PORT = 0;
        nop();
        nop(); 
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

void __attribute__((__interrupt__, no_auto_psv)) _T3Interrupt(void)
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