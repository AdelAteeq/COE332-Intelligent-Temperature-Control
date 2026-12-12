/* COE332 - Intelligent Temperature Control System
 * ATmega328P @ 16 MHz, AVR C (no Arduino libraries).
 * LCD RS=PB0, E=PB1, D4..D7=PB2..PB5, RW=GND.
 * LM35=PC0/ADC0. MODE=PD2, UP=PD3, DOWN=PD4 (active-low).
 * Fan=PD5, Heater=PD6 (active-high MOSFET drivers).
 */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "control.h"

#define LCD_RS (1u << PB0)
#define LCD_E  (1u << PB1)
#define LCD_DATA 0x3Cu
#define BTN_MODE (1u << PD2)
#define BTN_UP   (1u << PD3)
#define BTN_DOWN (1u << PD4)
#define BUTTONS (BTN_MODE | BTN_UP | BTN_DOWN)
#define FAN (1u << PD5)
#define HEATER (1u << PD6)
#define OUTPUTS (FAN | HEATER)
#define ADC_SAMPLES 8u

static void lcd_nibble(uint8_t nibble)
{
    PORTB = (PORTB & (uint8_t)~LCD_DATA) | ((nibble & 0x0Fu) << 2);
    PORTB |= LCD_E;
    _delay_us(1);
    PORTB &= (uint8_t)~LCD_E;
    _delay_us(50);
}

static void lcd_write(uint8_t value, uint8_t rs)
{
    if (rs) PORTB |= LCD_RS;
    else PORTB &= (uint8_t)~LCD_RS;
    lcd_nibble(value >> 4);
    lcd_nibble(value & 0x0F);
    if (!rs && (value == 0x01 || value == 0x02)) _delay_ms(2);
}
static void lcd_cmd(uint8_t cmd) { lcd_write(cmd, 0); }
static void lcd_init(void)
{
    DDRB |= LCD_RS | LCD_E | LCD_DATA;
    PORTB &= (uint8_t)~(LCD_RS | LCD_E | LCD_DATA);
    _delay_ms(40);
    lcd_nibble(3); _delay_ms(5);
    lcd_nibble(3); _delay_us(150);
    lcd_nibble(3); lcd_nibble(2);
    lcd_cmd(0x28); /* 4-bit, 2 lines, 5x8 dots */
    lcd_cmd(0x08); /* display off during initialization */
    lcd_cmd(0x01); /* clear */
    lcd_cmd(0x06); /* increment cursor */
    lcd_cmd(0x0C); /* display on, cursor off */
}
static void lcd_line(uint8_t address, const char *text)
{
    lcd_cmd(address);
    for (uint8_t i = 0; i < 16; ++i) {
        char ch = *text;
        if (ch) ++text;
        lcd_write(ch ? (uint8_t)ch : (uint8_t)' ', 1);
    }
}
static void lcd_show(uint16_t t, uint8_t sp, climate_state state, uint8_t menu)
{
    /* Fixed-width fields fit a physical 16-character display. */
    char row1[] = "T:000.0C S:00C";
    row1[2] = (char)('0' + (t / 1000) % 10);
    row1[3] = (char)('0' + (t / 100) % 10);
    row1[4] = (char)('0' + (t / 10) % 10);
    row1[6] = (char)('0' + t % 10);
    if (row1[2] == '0') row1[2] = ' ';
    if (row1[2] == ' ' && row1[3] == '0') row1[3] = ' ';
    row1[11] = (char)('0' + sp / 10);
    row1[12] = (char)('0' + sp % 10);
    lcd_line(0x80, row1);
    if (menu) {
        lcd_line(0xC0, "UP/DN  MODE=EXIT");
    } else if (state == COOLING) {
        lcd_line(0xC0, "Fan:ON Heat:OFF");
    } else if (state == HEATING) {
        lcd_line(0xC0, "Fan:OFF Heat:ON");
    } else {
        lcd_line(0xC0, "Fan:OFF Heat:OFF");
    }
}
static uint16_t adc_read(void)
{
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) { }
    return ADC;
}
static void adc_init(void)
{
    DDRC &= (uint8_t)~(1 << PC0);
    PORTC &= (uint8_t)~(1 << PC0);
    ADMUX = (1 << REFS1) | (1 << REFS0); /* internal 1.1 V, ADC0 */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
    /* 16 MHz / 128 = 125 kHz ADC clock. */
    DIDR0 |= (1 << ADC0D);
    _delay_ms(5);
    (void)adc_read(); /* discard first reading after reference selection */
}
static uint16_t measure_temperature(void)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < ADC_SAMPLES; ++i) sum += adc_read();
    uint16_t reading = adc_sum_to_tenths(sum, ADC_SAMPLES);
#ifdef PROTEUS_LM35
    /* Measured +0.2 C bias around 18-22 C in this Proteus 8.13 model. */
    return reading > 2u ? reading - 2u : 0u;
#else
    return reading;
#endif
}
static void apply_state(climate_state state)
{
    /* Both outputs updated together; never energize both devices. */
    uint8_t mask = state == COOLING ? FAN : state == HEATING ? HEATER : 0;
    PORTD = (PORTD & (uint8_t)~OUTPUTS) | mask;
}
static uint8_t button_events(void)
{
    /* Poll every ~20 ms; require two consecutive identical samples.
     * Return one event per debounced press, not continuously on hold. */
    static uint8_t previous = 0, stable = 0;
    uint8_t now = (uint8_t)~PIND & BUTTONS;
    uint8_t events = 0;
    if (now == previous) {
        events = now & (uint8_t)~stable;
        stable = now;
    }
    previous = now;
    return events;
}
int main(void)
{
    uint8_t setpoint = DEFAULT_SETPOINT, menu = 0, tick = 0;
    climate_state state = IDLE;
    PORTD &= (uint8_t)~OUTPUTS;
    DDRD = (DDRD & (uint8_t)~BUTTONS) | OUTPUTS;
    PORTD |= BUTTONS; /* internal pull-ups for active-low switches */
    apply_state(state);
    lcd_init();
    adc_init();
    uint16_t temperature = measure_temperature();
    state = control_step(state, temperature, setpoint);
    apply_state(state);
    lcd_show(temperature, setpoint, state, menu);
    while (1) {
        _delay_ms(20);
        uint8_t keys = button_events();
        if (keys & BTN_MODE) menu ^= 1u;
        else if (menu) {
            if ((keys & (BTN_UP | BTN_DOWN)) == BTN_UP)
                setpoint = adjust_setpoint(setpoint, 1);
            if ((keys & (BTN_UP | BTN_DOWN)) == BTN_DOWN)
                setpoint = adjust_setpoint(setpoint, -1);
        }
        /* Continue regulating while settings are open. */
        if (++tick >= 10 || keys) {
            tick = 0;
            temperature = measure_temperature();
            state = control_step(state, temperature, setpoint);
            apply_state(state);
            lcd_show(temperature, setpoint, state, menu);
        }
    }
}

