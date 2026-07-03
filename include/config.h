#ifndef CONFIG_H
#define CONFIG_H

/* =====================================================================
 * config.h - Configuracoes gerais do Totem de Ponto
 * Alvo: Arduino Mega2560 (ATmega2560), 16 MHz, C puro (avr-gcc/avr-libc)
 * ===================================================================== */

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* ---------------- UARTs -----------------
 * UART0 -> console de debug (USB / monitor serial)      -> 115200 bps
 * UART1 -> leitor biometrico AS608 / R307                -> 57600 bps
 * UART2 -> modulo ESP8266 (firmware AT)                   -> 115200 bps
 * (ajuste os baud rates conforme o firmware do seu ESP8266)
 */
#define UART0_BAUD      115200UL
#define UART1_BAUD      57600UL
#define UART2_BAUD      115200UL

/* ---------------- Rede / Servidor ---------------- */
#define WIFI_SSID       "NOME_DA_SUA_REDE"
#define WIFI_PASS       "SENHA_DA_SUA_REDE"

#define SERVER_HOST     "192.168.0.100"   /* IP ou host do servidor SENAI */
#define SERVER_PORT     8080
#define SERVER_PATH     "/api/ponto"      /* endpoint que recebe o registro */

/* ---------------- Feedback (LED/Buzzer) ----------------
 * Usando PORTA do Mega (pinos digitais 22-29) por simplicidade.
 */
#define FEEDBACK_DDR    DDRA
#define FEEDBACK_PORT   PORTA
#define LED_OK_PIN      PA0   /* pino 22 - LED verde: sucesso            */
#define LED_ERR_PIN     PA1   /* pino 23 - LED vermelho: erro/nao lido   */
#define BUZZER_PIN      PA2   /* pino 24 - buzzer                        */

/* Tempo de bloqueio apos uma leitura valida, pra nao registrar 2x */
#define COOLDOWN_MS     3000

#endif /* CONFIG_H */
