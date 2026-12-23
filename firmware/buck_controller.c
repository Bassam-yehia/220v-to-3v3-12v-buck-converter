#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

/* Closed-loop Digital Buck Converter Controller (ATMEGA328P @ 8 MHz)
 *   Input:  220V AC -> TR1 -> 2W04G -> C1 (~21V DC VBUS)
 *   Power:  PB1 (OC1A) 8 kHz Fast PWM -> Q1 (2N2222) -> Q2 (IRF6215 P-MOSFET)
 *           + D1 (6TQ045 Schottky) + L1 (1 mH) + C3 (100 uF)
 *   Sense:  PC0 (ADC0) <- R5(20k) / R6(10k) divider (0..15.00V -> 0..5.00V)
 *   Target: PC1 (ADC1) <- RV1 (POT-HG, 0..5.00V -> 3.30V..12.00V)
 *   Screen: LM016L 16x2 LCD in 4-bit mode (PD2=RS, PD3=E, PD4..PD7=D4..D7)
 */
#define LCD_DDR  DDRD
#define LCD_PORT PORTD
#define LCD_RS   PD2
#define LCD_E    PD3
#define LCD_MASK ((1 << LCD_RS) | (1 << LCD_E) | 0xF0)

#define PWM_TOP  999U   /* 8 MHz / (1 * 1000) = 8.0 kHz */
#define DUTY_MIN 5
#define DUTY_MAX 880

static void lcd_pulse_enable(void) {
    LCD_PORT |= (1 << LCD_E);
    _delay_us(1);
    LCD_PORT &= ~(1 << LCD_E);
    _delay_us(30);
}

static void lcd_send_nibble(uint8_t nibble) {
    LCD_PORT = (LCD_PORT & 0x0F) | (nibble & 0xF0);
    lcd_pulse_enable();
}

static void lcd_cmd(uint8_t cmd) {
    LCD_PORT &= ~(1 << LCD_RS);
    lcd_send_nibble(cmd & 0xF0);
    lcd_send_nibble((uint8_t)(cmd << 4));
    if (cmd == 0x01 || cmd == 0x02) {
        _delay_ms(1);
    } else {
        _delay_us(35);
    }
}

static void lcd_data(uint8_t data) {
    LCD_PORT |= (1 << LCD_RS);
    lcd_send_nibble(data & 0xF0);
    lcd_send_nibble((uint8_t)(data << 4));
    _delay_us(35);
}

static void lcd_puts(const char *s) {
    while (*s) {
        lcd_data((uint8_t)*s++);
    }
}

static void lcd_print_mv(uint32_t mv) {
    uint16_t whole = (uint16_t)(mv / 1000UL);
    uint16_t centi = (uint16_t)((mv % 1000UL) / 10UL);
    if (whole >= 10) {
        lcd_data((uint8_t)('0' + (whole / 10)));
    } else {
        lcd_data(' ');
    }
    lcd_data((uint8_t)('0' + (whole % 10)));
    lcd_data('.');
    lcd_data((uint8_t)('0' + (centi / 10)));
    lcd_data((uint8_t)('0' + (centi % 10)));
    lcd_data('V');
}

static void lcd_init(void) {
    LCD_DDR |= LCD_MASK;
    LCD_PORT &= ~LCD_MASK;
    _delay_ms(1);
    lcd_send_nibble(0x30);
    _delay_us(200);
    lcd_send_nibble(0x30);
    _delay_us(100);
    lcd_send_nibble(0x30);
    _delay_us(100);
    lcd_send_nibble(0x20);
    _delay_us(100);

    lcd_cmd(0x28); /* 4-bit, 2 lines, 5x8 */
    lcd_cmd(0x0C); /* Display ON, cursor OFF */
    lcd_cmd(0x06); /* Entry mode: increment */
    lcd_cmd(0x01); /* Clear display */
}

static void pwm_init(void) {
    DDRB |= (1 << PB1);
    ICR1 = PWM_TOP;
    OCR1A = 300;
    /* Fast PWM Mode 14 (TOP=ICR1), non-inverting on OC1A, prescaler = 1 */
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
}

static void adc_init(void) {
    ADMUX = (1 << REFS0);
    /* Prescaler 32 => 250 kHz ADC clock (fast transient settling in Proteus) */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS0);
    DIDR0 = (1 << ADC0D) | (1 << ADC1D);
}

static uint16_t adc_read(uint8_t ch) {
    ADMUX = (1 << REFS0) | (ch & 0x07);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
    }
    return ADC;
}

static void lcd_refresh(uint32_t target_mv, uint32_t vout_mv) {
    lcd_cmd(0x80);
    lcd_puts("SET: ");
    lcd_print_mv(target_mv);
    lcd_puts(" BUCK");

    lcd_cmd(0xC0);
    lcd_puts("OUT: ");
    lcd_print_mv(vout_mv);
    lcd_puts("     ");
}

int main(void) {
    pwm_init();
    adc_init();
    lcd_init();

    /* Discard first conversion on each channel */
    (void)adc_read(0);
    (void)adc_read(1);

    int32_t integral = (int32_t)300 << 10;
    const int32_t int_min = (int32_t)DUTY_MIN << 10;
    const int32_t int_max = (int32_t)DUTY_MAX << 10;
    uint8_t tick = 0;

    while (1) {
        uint16_t adc_out = adc_read(0);
        uint16_t adc_set = adc_read(1);

        /* Vout divider 20k / 10k => 15.000V full scale */
        uint32_t vout_mv = ((uint32_t)adc_out * 15000UL + 511UL) / 1023UL;
        /* Setpoint pot 0..5V => 3.300V..12.000V linear range */
        uint32_t target_mv = 3300UL + ((uint32_t)adc_set * 8700UL + 511UL) / 1023UL;

        int32_t err = (int32_t)target_mv - (int32_t)vout_mv;
        integral += err * 2;
        if (integral < int_min) integral = int_min;
        if (integral > int_max) integral = int_max;

        int32_t duty = (integral >> 10) + (err / 24);
        if (duty < DUTY_MIN) duty = DUTY_MIN;
        if (duty > DUTY_MAX) duty = DUTY_MAX;
        OCR1A = (uint16_t)duty;

        if (tick == 0) {
            lcd_refresh(target_mv, vout_mv);
        }
        tick = (uint8_t)((tick + 1) & 0x1F);
    }
}
