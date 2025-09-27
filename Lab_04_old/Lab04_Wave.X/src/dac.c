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

void dac_convert_milli_volt(uint16_t milliVolt)
{
    uint16_t dacValue = (milliVolt * 65535) / 3300; // Convert millivolts to 16-bit DAC value (assuming a 3.3V reference)
    // uint16_t dacValue = (milliVolt * 4096) / 3300; // Convert millivolts to 12-bit DAC value (assuming a 3.3V reference)
    CLEARBIT(DAC_CS_PORT);
    Nop();

    for(size_t i = 16; i > 0; i--) {
        DAC_SDI_PORT = (dacValue & BV(i-1)) >> (i-1);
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
    
    /*
    // Start SPI transaction
    DAC_CS_PORT = 0;

    // Send the high byte
    SPI1BUF = (dacValue >> 8) & 0xFF;
    while(!SPI1STATbits.SPIRBF); // wait for the transmission to complete
    uint16_t temp = SPI1BUF; // read buffer to clear SPIRBF flag
    
    // Send the low byte
    SPI1BUF = dacValue & 0xFF;
    while(!SPI1STATbits.SPIRBF); // wait for the transmission to complete
    temp = SPI1BUF; // read buffer to clear SPIRBF flag

    // End SPI transaction
    DAC_CS_PORT = 1;

    // Toggle LDAC to update the DAC output
    DAC_LDAC_PORT = 0;
    __delay_us(1); // short delay
    DAC_LDAC_PORT = 1;
    */
}

void dac_set_output(double voltage)
{
    // Convert the voltage to millivolts
    uint16_t milliVolt = (uint16_t)(voltage * 1000);
    // Call the function to convert the voltage to DAC value and send it to the DAC
    dac_convert_milli_volt(milliVolt);
}