#ifndef UART_H
#define UART_H

#include <stdint.h>

/* ===================== UART0 - Debug/Console ===================== */
void uart0_init(uint32_t baud);
void uart0_putc(char c);
void uart0_puts(const char *s);
void uart0_put_uint(uint16_t v);

/* ===================== UART1 - Leitor biometrico ===================== */
void uart1_init(uint32_t baud);
void uart1_putc(char c);
void uart1_write(const uint8_t *data, uint16_t len);
uint8_t uart1_available(void);
char uart1_getc(void);
/* Le 1 byte com timeout (ms). Retorna 1 em sucesso, 0 se estourou o tempo */
uint8_t uart1_getc_timeout(char *c, uint16_t timeout_ms);

/* ===================== UART2 - Modulo ESP8266 ===================== */
void uart2_init(uint32_t baud);
void uart2_putc(char c);
void uart2_puts(const char *s);
uint8_t uart2_available(void);
char uart2_getc(void);
uint8_t uart2_getc_timeout(char *c, uint16_t timeout_ms);

#endif /* UART_H */
