/* 
 * File:   newmain.c
 * Author: david
 *
 * Created on August 10, 2026, 12:47 PM
 */

#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "LiquidCrystal.h"

#define RED_LED PORTBbits.RB1

void print_int(int num);

void __interrupt(high_priority) high_interrupt(void);
void __interrupt(low_priority) low_interrupt(void);

volatile unsigned int delay = 0;
volatile unsigned int speed = 0;
volatile unsigned int count = 0;
volatile unsigned int stopCount = 0;
volatile unsigned char emergencyStop = 0;
volatile unsigned int pwmValue = 0;
volatile unsigned char pwmDirection = 1;

int main(void)
{
    OSCCONbits.IRCF = 0b100;
    OSCCONbits.SCS = 0b10;

    TRISD = 0x00;
    TRISEbits.RE0 = 0;
    TRISEbits.RE1 = 0;
    TRISEbits.RE2 = 0;

    pin_setup((volatile PORTx_t *)&PORTD,
              (volatile PORTx_t *)&PORTE);

    begin(16, 2, LCD_5x8DOTS);
    clear();

    PR2 = 249;

    CCPR2L = 0;
    CCP2CONbits.DC2B = 0;

    T2CONbits.T2CKPS = 0b00;
    T2CONbits.TMR2ON = 1;

    TRISCbits.RC1 = 0;
    CCP2CONbits.CCP2M = 0b1100;

    ADCON1 = 0x0D;

    TRISAbits.RA0 = 1;
    TRISAbits.RA1 = 1;

    ADCON2bits.ADCS = 0;
    ADCON2bits.ACQT = 1;
    ADCON2bits.ADFM = 0;

    ADCON0bits.CHS = 0;
    ADCON0bits.ADON = 1;

    PIR1bits.ADIF = 0;
    PIE1bits.ADIE = 1;
    IPR1bits.ADIP = 0;

    T0CONbits.PSA = 1;
    T0CONbits.T0CS = 0;
    T0CONbits.T08BIT = 0;

    TMR0H = 0xF6;
    TMR0L = 0x3C;

    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    INTCON2bits.TMR0IP = 0;

    T0CONbits.TMR0ON = 1;

    TRISBbits.RB0 = 1;
    TRISBbits.RB1 = 0;
    RED_LED = 0;

    INTCON2bits.INTEDG0 = 0;

    INTCONbits.INT0IF = 0;
    INTCONbits.INT0IE = 1;

    RCONbits.IPEN = 1;
    INTCONbits.GIEL = 1;
    INTCONbits.GIEH = 1;

    while (1)
    {
        if (ADCON0bits.GO == 0)
        {
            ADCON0bits.GO = 1;
        }

        setCursor(0, 0);
        print((unsigned char *)"Delay: ");
        print_int((int)(delay * 10));
        print((unsigned char *)" ms   ");

        setCursor(0, 1);

        if (emergencyStop == 1)
        {
            print((unsigned char *)"EMERGENCY STOP  ");
        }
        else
        {
            print((unsigned char *)"Speed: ");
            print_int((int)speed);
            print((unsigned char *)"     ");
        }

        __delay_ms(100);
    }

    return 0;
}

void __interrupt(high_priority) high_interrupt(void)
{
    if (INTCONbits.INT0IE && INTCONbits.INT0IF)
    {
        INTCONbits.INT0IF = 0;

        emergencyStop = 1;

        CCPR2L = 0;
        CCP2CONbits.DC2B = 0;

        RED_LED = 1;
    }
}

void __interrupt(low_priority) low_interrupt(void)
{
    unsigned int ADC_value;
    unsigned int maxPWM;

    if (PIE1bits.ADIE && PIR1bits.ADIF)
    {
        PIR1bits.ADIF = 0;

        ADC_value = ((unsigned int)ADRESH << 2)
                  | ((ADRESL >> 6) & 0x03);

        if (ADCON0bits.CHS == 0)
        {
            delay = ADC_value;
            ADCON0bits.CHS = 1;
        }
        else if (ADCON0bits.CHS == 1)
        {
            speed = ADC_value;
            ADCON0bits.CHS = 0;
        }
    }

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)
    {
        INTCONbits.TMR0IF = 0;

        TMR0H = 0xF6;
        TMR0L = 0x3C;

        if (emergencyStop == 0)
        {
            maxPWM =
                (unsigned int)(((unsigned long)speed * 1000UL)
                               / 1023UL);

            if (pwmValue > maxPWM)
            {
                pwmValue = maxPWM;
            }

            if (delay == 0)
            {
                count = 0;
            }
            else
            {
                count++;
            }

            if ((delay == 0) || (count >= delay))
            {
                count = 0;

                if (pwmDirection == 1)
                {
                    if ((pwmValue + 5) < maxPWM)
                    {
                        pwmValue += 5;
                    }
                    else
                    {
                        pwmValue = maxPWM;
                        pwmDirection = 0;
                    }

                    stopCount = 0;
                }
                else
                {
                    if (pwmValue > 5)
                    {
                        pwmValue -= 5;
                        stopCount = 0;
                    }
                    else
                    {
                        pwmValue = 0;

                        stopCount++;

                        if (stopCount >= 50)
                        {
                            stopCount = 0;
                            pwmDirection = 1;
                        }
                    }
                }

                CCPR2L = (unsigned char)(pwmValue >> 2);
                CCP2CONbits.DC2B = pwmValue & 0x03;
            }
        }
    }
}
