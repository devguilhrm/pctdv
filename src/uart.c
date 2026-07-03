#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include "uart.h"
#include "config.h"

/* =====================================================================
 * uart.c - Driver simples, sem interrupcao (polling), para as 3 UARTs
 * de hardware do ATmega2560 usadas neste projeto.
 * ===================================================================== */

/* ---------------------------- UART0 ---------------------------- */
void uart0_init(uint32_t baud) {
    uint16_t ubrr = (F_CPU / (16UL * baud)) - 1;
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)(ubrr & 0xFF);
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); /* 8N1 */
}

void uart0_putc(char c) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

void uart0_puts(const char *s) {
    while (*s) uart0_putc(*s++);
}

void uart0_put_uint(uint16_t v) {
    char buf[6];
    snprintf(buf, sizeof(buf), "%u", v);
    uart0_puts(buf);
}

/* ---------------------------- UART1 (biometria) ---------------------------- */
void uart1_init(uint32_t baud) {
    uint16_t ubrr = (F_CPU / (16UL * baud)) - 1;
    UBRR1H = (uint8_t)(ubrr >> 8);
    UBRR1L = (uint8_t)(ubrr & 0xFF);
    UCSR1B = (1 << RXEN1) | (1 << TXEN1);
    UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);
}

void uart1_putc(char c) {
    while (!(UCSR1A & (1 << UDRE1)));
    UDR1 = c;
}

void uart1_write(const uint8_t *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) uart1_putc((char)data[i]);
}

uint8_t uart1_available(void) {
    return (UCSR1A & (1 << RXC1)) ? 1 : 0;
}

char uart1_getc(void) {
    while (!(UCSR1A & (1 << RXC1)));
    return UDR1;
}

uint8_t uart1_getc_timeout(char *c, uint16_t timeout_ms) {
    /* espera em passos de 1ms ate chegar dado ou estourar o timeout */
    while (timeout_ms--) {
        if (UCSR1A & (1 << RXC1)) {
            *c = UDR1;
            return 1;
        }
        _delay_ms(1);
    }
    return 0;
}

/* ---------------------------- UART2 (ESP8266) ---------------------------- */
void uart2_init(uint32_t baud) {
    uint16_t ubrr = (F_CPU / (16UL * baud)) - 1;
    UBRR2H = (uint8_t)(ubrr >> 8);
    UBRR2L = (uint8_t)(ubrr & 0xFF);
    UCSR2B = (1 << RXEN2) | (1 << TXEN2);
    UCSR2C = (1 << UCSZ21) | (1 << UCSZ20);
}

void uart2_putc(char c) {
    while (!(UCSR2A & (1 << UDRE2)));
    UDR2 = c;
}

void uart2_puts(const char *s) {
    while (*s) uart2_putc(*s++);
}

uint8_t uart2_available(void) {
    return (UCSR2A & (1 << RXC2)) ? 1 : 0;
}

char uart2_getc(void) {
    while (!(UCSR2A & (1 << RXC2)));
    return UDR2;
}

uint8_t uart2_getc_timeout(char *c, uint16_t timeout_ms) {
    while (timeout_ms--) {
        if (UCSR2A & (1 << RXC2)) {
            *c = UDR2;
            return 1;
        }
        _delay_ms(1);
    }
    return 0;
}
