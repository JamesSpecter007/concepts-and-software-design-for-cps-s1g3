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

void dac_initialize()
{
    // set AN10, AN11 AN13 to digital mode
    // this means AN10 will become RB10, AN11->RB11, AN13->RB13
    // see datasheet 11.3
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
    //uint16_t digitalValue = ((milliVolt-1000) * 4095) / 2000;
    uint16_t digitalValue = (uint16_t)(((milliVolt) / 4000.0) * 4095);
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
