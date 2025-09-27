#include "lab06.h"

#include <xc.h>
//do not change the order of the following 2 definitions
#define FCY 12800000UL
#include <libpic30.h>
#include <stdint.h>

#include <math.h>

#include "types.h"
#include "lcd.h"
#include "led.h"


/*
 * Parameter
 */
#define Kp_x    0.002f
#define Kd_x    0.05f
#define Kp_y    0.002f
#define Kd_y    0.04f

#define x_mid   400
#define y_mid   350
#define radius  100.0f
#define speed   0.5f

//#define FILTER_ALPHA    0.1367 // Butterworth filter coefficient for 3Hz cutoff, 50Hz sample rate
#define B1 0.1367f
#define B2 0.1367f
#define A2 -0.7265f

#define MAX_PD  1.0f
#define MIN_PD  -1.0f

/*
 * Common Definitions
 */
#define TCKPS_1   0x00
#define TCKPS_8   0x01
#define TCKPS_64  0x02
#define TCKPS_256 0x03

#define PWM_MIN_US 1000
#define PWM_MID_US 1500
#define PWM_MAX_US 2000 //3600 = PWM_CYC_US - 2ms * 1/64 * 12.8MHz
#define PWM_CYC_US 20000 //4000 = 20ms * 1/64prescaler * 12.8MHz

#define OFFSET_X_US 60
#define OFFSET_Y_US -85

#define TOUCHSCREEN_X_CHANNEL 15 // AN15 for X position
#define TOUCHSCREEN_Y_CHANNEL 9  // AN9 for Y position

#define PI 3.14159265358979323846f

void initialize_timer(void);
void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void);
void initialize_servos();
void set_duty_cycle(uint8_t servo_number, uint16_t duty_cycle);
void initialize_touchscreen();
void set_touchscreen_dimension(uint8_t dimension);
uint16_t read_ball_position();
void pd_controller(void);
uint16_t map_pd_output_to_duty_cycle(float pd_output, int offset);
void filter_positions(void);


/*
 * Global Variables
 */
volatile uint16_t x_position = 0;
volatile uint16_t y_position = 0;
volatile uint16_t x_position_old = 0;
volatile uint16_t y_position_old = 0;

volatile uint16_t x_filtered = 0;
volatile uint16_t y_filtered = 0;
volatile uint16_t x_filtered_old = 0;
volatile uint16_t y_filtered_old = 0;

volatile uint16_t x_target = 0;
volatile uint16_t y_target = 0;

volatile float pd_output_x = 0.0f;
volatile float pd_output_y = 0.0f;

volatile uint16_t duty_cycle_x = 0;
volatile uint16_t duty_cycle_y = 0;

volatile uint16_t missed_deadlines = 0;
volatile uint8_t task_100Hz_completed = 1;
volatile uint8_t task_50Hz_completed = 1;
volatile uint8_t task_5Hz_completed = 1;

volatile uint16_t counter_of_100hz = 0;
volatile uint16_t counter_of_50hz = 0;
volatile uint16_t counter_of_5hz = 0;
volatile uint8_t current_dimension = 'Y';


/*
 * Timer Code
 */
void initialize_timer(void) {
    CLEARBIT(T1CONbits.TON); // Disable Timer
    CLEARBIT(T1CONbits.TCS); // Select internal instruction cycle clock
    CLEARBIT(T1CONbits.TGATE); // Disable Gated Timer mode
    TMR1 = 0x00; // Clear timer register
    T1CONbits.TCKPS = 0b10; // Select 1:64 Prescaler
    PR1 = 200; // Load the period value (1ms))
    IPC0bits.T1IP = 0x01; // Set Timer1 Interrupt Priority Level
    CLEARBIT(IFS0bits.T1IF); // Clear Timer1 Interrupt Flag
    SETBIT(IEC0bits.T1IE); // Enable Timer1 interrupt
    SETBIT(T1CONbits.TON); // Start Timer
}

void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void) {
    IFS0bits.T1IF = 0; // Clear timer interrupt flag
    counter_of_100hz++;
    counter_of_50hz++;
    counter_of_5hz++;

}



/*
 * Servo Code
 */
void initialize_servos() {
    // Initialize Timer 2 for PWM with a prescaler of 1/64
    CLEARBIT(T2CONbits.TON);     // Disable Timer 2
    CLEARBIT(T2CONbits.TCS);     // Select internal clock source
    CLEARBIT(T2CONbits.TGATE);   // Disable gated timer mode
    TMR2 = 0x00;                 // Clear Timer 2 counter
    T2CONbits.TCKPS = TCKPS_64;  // Set prescaler to 1/64
    CLEARBIT(IFS0bits.T2IF);     // Clear Timer 2 interrupt flag
    CLEARBIT(IEC0bits.T2IE);     // Disable Timer 2 interrupt
    //PR2 = (int)(PWM_CYC_US * 12.8 / 64);
    PR2 = 4000;
    
    // Configure Output Compare modules for PWM
    //OC8R = (int)(PWM_MID_US * 12.8 / 64);                    // Set initial duty cycle for OC8: 1.5ms
    //OC8RS = (int)(PWM_MID_US * 12.8 / 64);                    // Set initial duty cycle for OC8: 1.5ms
    OC8R = (uint16_t)((float)(PWM_CYC_US - (PWM_MID_US + OFFSET_X_US))*12.8/64.0);                    
    OC8RS = (uint16_t)((float)(PWM_CYC_US - (PWM_MID_US + OFFSET_X_US))*12.8/64.0);// Set initial secondary duty cycle for OC8
    OC8CON = 0x1C06;            // Configure OC8 in PWM mode without fault protection
    
    //OC7R = (int)(PWM_MID_US * 12.8 / 64);                    // Set initial duty cycle for OC7
    //OC7RS = (int)(PWM_MID_US * 12.8 / 64);                   // Set initial secondary duty cycle for OC7
    OC7R = (uint16_t)((float)(PWM_CYC_US - (PWM_MID_US + OFFSET_Y_US))*12.8/64.0);           
    OC7RS = (uint16_t)((float)(PWM_CYC_US - (PWM_MID_US + OFFSET_Y_US))*12.8/64.0);   
    OC7CON = 0x1C06;            // Configure OC7 in PWM mode without fault protection

    // Enable Timer 2
    SETBIT(T2CONbits.TON);
}

void set_duty_cycle(uint8_t servo_number, uint16_t duty_cycle) {
    // Convert duty cycle to timer ticks based on PWM period
    //uint16_t ticks = (duty_cycle * (PR2 + 1)) / PWM_CYC_US;

    if (servo_number == 'X') {
        OC8RS = duty_cycle; // Set duty cycle for X servo (OC8)
    } else if (servo_number == 'Y') {
        OC7RS = duty_cycle; // Set duty cycle for Y servo (OC7)
    }
}



/*
 * Touch screen code
 */
void initialize_touchscreen() {
    // Disable ADC to configure
    CLEARBIT(AD1CON1bits.ADON);

    // Configure I/O pins for touchscreen control
    CLEARBIT(TRISEbits.TRISE1); // Set E1 as output
        Nop();
    CLEARBIT(TRISEbits.TRISE2); // Set E2 as output
        Nop();
    CLEARBIT(TRISEbits.TRISE3); // Set E3 as output
        Nop();

    // Configure ADC settings
    CLEARBIT(AD1CON1bits.AD12B); // 10-bit operation mode
    AD1CON1bits.FORM = 0;        // Data output format: integer
    AD1CON1bits.SSRC = 0x7;      // Internal counter ends sampling and starts conversion

    AD1CON2 = 0;                 // Not using input scanning, use MUX A only

    CLEARBIT(AD1CON3bits.ADRC);  // ADC clock is derived from system clock
    AD1CON3bits.SAMC = 0x1F;     // Auto Sample Time = 31 TAD
    AD1CON3bits.ADCS = 0x2;      // ADC Conversion Clock TAD = 3*Tcy

    // Enable ADC
    SETBIT(AD1CON1bits.ADON);

    __delay_ms(10); // Allow ADC to stabilize
}

void set_touchscreen_dimension(uint8_t dimension) {
    if (dimension == 'X') {
        // Read X-coordinate
        CLEARBIT(PORTEbits.RE1); // E1 = 0 -> Bottom (X+) = Vdd
        Nop();
        SETBIT(PORTEbits.RE2);   // E2 = 1 -> Right (Y+) = Hi-Z
        Nop();
        SETBIT(PORTEbits.RE3);   // E3 = 1 -> Left (Y-) = Hi-Z
        Nop();
        AD1CHS0bits.CH0SA = TOUCHSCREEN_X_CHANNEL; // Set ADC to AN15
    } else if (dimension == 'Y') {
        // Read Y-coordinate
        SETBIT(PORTEbits.RE1);   // E1 = 1 -> Bottom (X+) = Hi-Z
        Nop();
        CLEARBIT(PORTEbits.RE2); // E2 = 0 -> Right (Y+) = Vdd
        Nop();
        CLEARBIT(PORTEbits.RE3); // E3 = 0 -> Left (Y-) = GND
        Nop();
        AD1CHS0bits.CH0SA = TOUCHSCREEN_Y_CHANNEL; // Set ADC to AN9
    }
}

uint16_t read_ball_position() {
    // Start ADC sampling
    SETBIT(AD1CON1bits.SAMP);    // Start sampling
    while (!AD1CON1bits.DONE);   // Wait until conversion is done
    CLEARBIT(AD1CON1bits.DONE);  // Clear the done bit
    
    return ADC1BUF0;             // Return the ADC result
}


/*
 * PD Controller
 */
void pd_controller_x(void) {
    float error_x = (float)(x_target) - (float)(x_filtered);
    static float prev_error_x = 0.0f;
    
    pd_output_x = Kp_x * error_x + Kd_x * (error_x - prev_error_x);  
    prev_error_x = error_x;
    
    //lcd_locate(0, 6);
    //lcd_printf("Error X: %.3f", error_x);
    
    //pd_output_x = Kp_x * error_x + Kd_x * (x_filtered - x_filtered_old);  
}
void pd_controller_y(void) {
    float error_y = (float)(y_target) - (float)(y_filtered);
    static float prev_error_y = 0.0f;
    
    pd_output_y = Kp_y * error_y + Kd_y * (error_y - prev_error_y);
    prev_error_y = error_y;
    
    //lcd_locate(0, 7);
    //lcd_printf("Error Y: %.3f", error_y);

    //pd_output_y = Kp_y * error_y + Kd_y * (y_filtered - y_filtered_old);
}

uint16_t map_pd_output_to_duty_cycle(float pd_output, int offset) {
    // Example mapping function, this will depend on the expected range of PD output
    // and the valid range for your PWM duty cycle.
    uint16_t duty_cycle = 0;
    uint16_t inverted_cycle = 0;
    
    // Clamp PD output to within expected range
    if (pd_output > MAX_PD) pd_output = MAX_PD;
    if (pd_output < MIN_PD) pd_output = MIN_PD;
    //lcd_locate(0, 4);
    //lcd_printf("PD: %d", pd_output);
    // Linearly map PD output to duty cycle
    duty_cycle = (uint16_t)((pd_output - MIN_PD) / (MAX_PD - MIN_PD) * (float)(PWM_MAX_US - PWM_MIN_US)) + PWM_MIN_US;
    duty_cycle = (uint16_t)((int)(duty_cycle) + offset);
    //lcd_locate(0, 5);
    //lcd_printf("d: %d", duty_cycle);
    inverted_cycle = (uint16_t)((float)(PWM_CYC_US - duty_cycle) * 12.8 / 64.0);
    
    return inverted_cycle;  
}


/*
 * Butterworth Filter N=1, Cutoff 3 Hz, sampling @ 50 Hz
 */
void filter_position_x(void) {
    x_filtered_old = x_filtered;
    x_filtered = B1 * x_position + B2 * x_position_old - A2 * x_filtered_old;
}
void filter_position_y(void) {
    y_filtered_old = y_filtered;
    y_filtered = B1 *y_position + B2 * y_position_old - A2 * y_filtered_old;
}



/*
 * main loop
 */
void main_loop()
{
    // print assignment information
    lcd_printf("L6: Annoying Ball >:(");
    lcd_locate(0, 1);
    lcd_printf("Group: S3G1");
    lcd_locate(0, 2);
    
    initialize_timer();
    initialize_servos();
    initialize_touchscreen();
    
    
    while(TRUE) {
        if(counter_of_100hz >= 10) {
            counter_of_100hz = 0;
            if (current_dimension == 'X') {
                x_position_old = x_position;
                x_position = read_ball_position();
                current_dimension = 'Y';
            } else if (current_dimension == 'Y') {
                y_position_old = y_position;
                y_position = read_ball_position();
                current_dimension = 'X';
            }
            Nop();
            set_touchscreen_dimension(current_dimension);
            if (counter_of_100hz >= 10 || counter_of_50hz >= 20 || counter_of_5hz >= 200) {
                missed_deadlines++;
            }
        }
        if(counter_of_50hz >= 20) {
            counter_of_50hz = 0;
            //filter positions
            filter_position_x();
            filter_position_y();
            /* x_target = x_mid;
            y_target = y_mid;*/

            //generate set point(TODO: circle trajectory)
              // Generate circular set point
            static float angle = 0.0;
            angle += speed * (2.0 * PI / 50.0); // Assuming 50 Hz update rate
            if (angle >= 2.0 * PI) angle -= 2.0 * PI;
            x_target = (uint16_t)((int)(x_mid) + (int)(radius * cos(angle)));
            y_target = (uint16_t)((int)(y_mid) + (int)(radius * sin(angle)));

            //x_target = x_mid;
            //y_target = y_mid;

            //PD controller
            pd_controller_x();
            pd_controller_y();
            //set servo duty cycle
            duty_cycle_x = map_pd_output_to_duty_cycle(pd_output_x,OFFSET_X_US);
            duty_cycle_y = map_pd_output_to_duty_cycle(pd_output_y,OFFSET_Y_US);
            set_duty_cycle('X',duty_cycle_x);        
            set_duty_cycle('Y',duty_cycle_y);
            //lcd_locate(0, 2);
            //lcd_printf("pdx/pdy: %.3f/%.3f", pd_output_x, pd_output_y);
            //lcd_locate(0, 3);
            //lcd_printf("fx/fy: %d/%d", x_filtered, y_filtered);
            if (counter_of_100hz >= 10 || counter_of_50hz >= 20 || counter_of_5hz >= 200) {
                missed_deadlines++;
            }
        }
        if(counter_of_5hz >= 200) {
            counter_of_5hz = 0;
            lcd_locate(0, 4);
            lcd_printf("Missed deadlines: %d", missed_deadlines);
            if (counter_of_100hz >= 10 || counter_of_50hz >= 20 || counter_of_5hz >= 200) {
                missed_deadlines++;
            }
        }
    }
}
