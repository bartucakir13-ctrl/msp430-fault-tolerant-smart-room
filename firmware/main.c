#include <msp430.h>
#include <stdint.h>

#define LCD_ADDR 0x27

#define PIR_PIN BIT0
#define LED_PWM_PIN BIT1
#define LDR_PIN BIT0

volatile uint16_t ldr_value = 0;
volatile uint8_t pir_state = 0;
volatile char bt_command = 'A';
volatile uint8_t i2c_error_flag = 0;

void I2C_Init(void)
{
    P1SEL  |= BIT6 | BIT7;
    P1SEL2 |= BIT6 | BIT7;

    UCB0CTL1 |= UCSWRST;
    UCB0CTL0 = UCMST | UCMODE_3 | UCSYNC;
    UCB0CTL1 = UCSSEL_2 | UCSWRST;
    UCB0BR0 = 10;
    UCB0BR1 = 0;
    UCB0I2CSA = LCD_ADDR;
    UCB0CTL1 &= ~UCSWRST;
}

void I2C_Write(uint8_t data)
{
    uint16_t timeout;

    timeout = 10000;
    while ((UCB0CTL1 & UCTXSTP) && --timeout);
    if(timeout == 0) goto I2C_ERROR;

    UCB0CTL1 |= UCTR | UCTXSTT;

    timeout = 10000;
    while (!(IFG2 & UCB0TXIFG) && --timeout);
    if(timeout == 0) goto I2C_ERROR;

    UCB0TXBUF = data;

    timeout = 10000;
    while (!(IFG2 & UCB0TXIFG) && --timeout);
    if(timeout == 0) goto I2C_ERROR;

    UCB0CTL1 |= UCTXSTP;
    IFG2 &= ~UCB0TXIFG;
    return;

I2C_ERROR:
    UCB0CTL1 |= UCSWRST;
    __delay_cycles(100);
    UCB0CTL1 &= ~UCSWRST;
    i2c_error_flag = 1;
}

void LCD_Write_Nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t data = nibble | rs | 0x08;

    I2C_Write(data | 0x04);
    if(i2c_error_flag) return;
    __delay_cycles(1000);

    I2C_Write(data & ~0x04);
    if(i2c_error_flag) return;
    __delay_cycles(1000);
}

void LCD_Cmd(uint8_t cmd)
{
    LCD_Write_Nibble(cmd & 0xF0, 0x00);
    if(i2c_error_flag) return;
    LCD_Write_Nibble((cmd << 4) & 0xF0, 0x00);
}

void LCD_Data(uint8_t data)
{
    LCD_Write_Nibble(data & 0xF0, 0x01);
    if(i2c_error_flag) return;
    LCD_Write_Nibble((data << 4) & 0xF0, 0x01);
}

void LCD_Init(void)
{
    i2c_error_flag = 0;

    __delay_cycles(50000);

    LCD_Write_Nibble(0x30, 0);
    __delay_cycles(5000);

    LCD_Write_Nibble(0x30, 0);
    __delay_cycles(1000);

    LCD_Write_Nibble(0x30, 0);
    __delay_cycles(1000);

    LCD_Write_Nibble(0x20, 0);
    __delay_cycles(1000);

    LCD_Cmd(0x28);
    LCD_Cmd(0x0C);
    LCD_Cmd(0x06);
    LCD_Cmd(0x01);
    __delay_cycles(20000);

    i2c_error_flag = 0;
}

void LCD_String(char *str)
{
    while(*str && !i2c_error_flag)
    {
        LCD_Data(*str++);
    }
}

void LCD_PrintNum(uint16_t num)
{
    char buf[6];
    int i = 0;

    if(num == 0)
    {
        LCD_Data('0');
        return;
    }

    while(num > 0)
    {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    }

    while(i > 0 && !i2c_error_flag)
    {
        LCD_Data(buf[--i]);
    }
}

void UART_Init(void)
{
    P1SEL  |= BIT1 | BIT2;
    P1SEL2 |= BIT1 | BIT2;

    UCA0CTL1 |= UCSWRST;
    UCA0CTL1 |= UCSSEL_2;

    UCA0BR0 = 104;
    UCA0BR1 = 0;
    UCA0MCTL = UCBRS0;

    UCA0CTL1 &= ~UCSWRST;
    IE2 |= UCA0RXIE;
}

void ADC_Init(void)
{
    ADC10CTL0 = SREF_0 | ADC10SHT_2 | ADC10ON;
    ADC10CTL1 = INCH_0 | SHS_0 | ADC10DIV_0 | ADC10SSEL_0 | CONSEQ_0;
    ADC10AE0 |= BIT0;
}

uint16_t ADC_Read(void)
{
    ADC10CTL0 |= ENC | ADC10SC;
    while (ADC10CTL1 & ADC10BUSY);
    return ADC10MEM;
}

void PWM_Init(void)
{
    P2DIR |= LED_PWM_PIN;
    P2SEL |= LED_PWM_PIN;

    TA1CCR0 = 1000;
    TA1CCTL1 = OUTMOD_7;
    TA1CCR1 = 0;
    TA1CTL = TASSEL_2 | MC_1;
}

void PIR_Init(void)
{
    P2DIR &= ~PIR_PIN;
    P2SEL &= ~PIR_PIN;
    P2SEL2 &= ~PIR_PIN;
    P2REN &= ~PIR_PIN;
}

uint8_t PIR_Read(void)
{
    if(P2IN & PIR_PIN)
        return 1;
    else
        return 0;
}

int main(void)
{
    uint8_t last_pir_state = 0;
    uint16_t led_timeout = 0;

    WDTCTL = WDTPW | WDTHOLD;

    BCSCTL1 = CALBC1_1MHZ;
    DCOCTL = CALDCO_1MHZ;

    I2C_Init();
    LCD_Init();
    UART_Init();
    ADC_Init();
    PWM_Init();
    PIR_Init();

    __enable_interrupt();

    LCD_Cmd(0x80);
    LCD_String("SISTEM BASLADI");
    LCD_Cmd(0xC0);
    LCD_String("MOD: OTOMATIK ");
    __delay_cycles(1000000);
    LCD_Cmd(0x01);

    while(1)
    {
        if(i2c_error_flag)
        {
            I2C_Init();
            LCD_Init();
        }

        ldr_value = ADC_Read();
        pir_state = PIR_Read();

        if(bt_command == '1')
        {
            TA1CCR1 = 1000;
            led_timeout = 0;
        }
        else if(bt_command == '0')
        {
            TA1CCR1 = 0;
            led_timeout = 0;
        }
        else
        {
            if(ldr_value >= 500)
            {
                led_timeout = 0;
            }
            else
            {
                if(pir_state && !last_pir_state)
                {
                    led_timeout = 25;
                }
            }

            if(led_timeout > 0)
            {
                TA1CCR1 = 1000;
                led_timeout--;
            }
            else
            {
                TA1CCR1 = 0;
            }
        }

        last_pir_state = pir_state;

        LCD_Cmd(0x80);

        if(bt_command == '1')
        {
            LCD_String("MOD:MANUEL ACIK");
        }
        else if(bt_command == '0')
        {
            LCD_String("MOD:MANUEL KAP ");
        }
        else
        {
            LCD_String("MOD:OTOMATIK   ");
        }

        LCD_Cmd(0xC0);

        if(pir_state)
        {
            LCD_String("PIR:VAR ");
        }
        else
        {
            LCD_String("PIR:YOK ");
        }

        LCD_String("L:");
        LCD_PrintNum(ldr_value);
        LCD_String("   ");

        __delay_cycles(200000);
    }
}

#pragma vector=USCIAB0RX_VECTOR
__interrupt void USCI0RX_ISR(void)
{
    char rx_data = UCA0RXBUF;

    if(rx_data == '1')
    {
        bt_command = '1';
    }
    else if(rx_data == '0')
    {
        bt_command = '0';
    }
    else if(rx_data == 'A' || rx_data == 'a')
    {
        bt_command = 'A';
    }
}