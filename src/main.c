#include <avr/io.h>
#include <util/delay.h>
#include "config.h"
#include "uart.h"
#include "fingerprint.h"
#include "esp8266.h"

/* =====================================================================
 * main.c - Totem de Ponto (SENAI)
 * Fluxo: inicializa perifericos -> conecta Wi-Fi -> loop:
 *   espera dedo -> identifica no sensor -> se reconhecido, envia pro
 *   servidor via HTTP -> feedback (LED/buzzer) -> cooldown.
 *
 * OBS: este codigo assume que o cadastro das digitais (enroll) ja foi
 * feito previamente no sensor (ex: usando o software de configuracao
 * do proprio modulo, ou uma rotina de enroll separada). Aqui so fazemos
 * a IDENTIFICACAO.
 * ===================================================================== */

static void feedback_init(void) {
    FEEDBACK_DDR |= (1 << LED_OK_PIN) | (1 << LED_ERR_PIN) | (1 << BUZZER_PIN);
    FEEDBACK_PORT &= ~((1 << LED_OK_PIN) | (1 << LED_ERR_PIN) | (1 << BUZZER_PIN));
}

static void feedback_sucesso(void) {
    FEEDBACK_PORT |= (1 << LED_OK_PIN);
    FEEDBACK_PORT |= (1 << BUZZER_PIN);
    _delay_ms(150);
    FEEDBACK_PORT &= ~(1 << BUZZER_PIN);
    _delay_ms(350);
    FEEDBACK_PORT &= ~(1 << LED_OK_PIN);
}

static void feedback_erro(void) {
    for (uint8_t i = 0; i < 3; i++) {
        FEEDBACK_PORT |= (1 << LED_ERR_PIN) | (1 << BUZZER_PIN);
        _delay_ms(80);
        FEEDBACK_PORT &= ~((1 << LED_ERR_PIN) | (1 << BUZZER_PIN));
        _delay_ms(80);
    }
}

int main(void) {
    /* ---------- inicializacao ---------- */
    uart0_init(UART0_BAUD);   /* debug */
    feedback_init();
    fp_init();                /* UART1 - sensor biometrico */

    uart0_puts("Totem de Ponto - iniciando...\r\n");

    uart0_puts("Inicializando ESP8266...\r\n");
    uart2_init(UART2_BAUD);
    if (!esp_init()) {
        uart0_puts("Falha ao iniciar o ESP8266!\r\n");
    }

    uart0_puts("Conectando ao Wi-Fi...\r\n");
    if (esp_connect_wifi(WIFI_SSID, WIFI_PASS)) {
        uart0_puts("Wi-Fi conectado.\r\n");
    } else {
        uart0_puts("Falha ao conectar no Wi-Fi. Vou continuar tentando no loop.\r\n");
    }

    uart0_puts("Pronto. Aguardando digitais...\r\n");

    /* ---------- loop principal ---------- */
    while (1) {
        uint16_t finger_id = 0;
        uint16_t score = 0;

        /* espera ate 10s por um dedo no sensor */
        uint8_t status = fp_identificar(&finger_id, &score, 10000);

        if (status == FP_TIMEOUT) {
            /* ninguem colocou o dedo nesse ciclo, so continua esperando */
            continue;
        }

        if (status == FP_OK) {
            uart0_puts("Digital reconhecida! Matricula: ");
            uart0_put_uint(finger_id);
            uart0_puts(" Score: ");
            uart0_put_uint(score);
            uart0_puts("\r\n");

            if (esp_enviar_ponto(finger_id, score)) {
                uart0_puts("Ponto enviado ao servidor com sucesso.\r\n");
                feedback_sucesso();
            } else {
                uart0_puts("Falha ao enviar o ponto para o servidor.\r\n");
                feedback_erro();
            }

            /* evita registrar o mesmo ponto varias vezes seguidas */
            _delay_ms(COOLDOWN_MS);
        } else {
            /* FP_NOT_FOUND, FP_NO_MATCH, erro de comunicacao, etc. */
            uart0_puts("Digital nao reconhecida (codigo 0x");
            /* imprime o codigo de status em hex simples */
            char hex[3] = { "0123456789ABCDEF"[(status >> 4) & 0xF],
                             "0123456789ABCDEF"[status & 0xF], '\0' };
            uart0_puts(hex);
            uart0_puts(").\r\n");
            feedback_erro();
        }
    }

    return 0;
}
