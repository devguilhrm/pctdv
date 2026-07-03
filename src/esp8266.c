#include <string.h>
#include <stdio.h>
#include <util/delay.h>
#include "esp8266.h"
#include "uart.h"
#include "config.h"

/* =====================================================================
 * esp8266.c - Camada bem simples sobre comandos AT do firmware padrao
 * do ESP8266. Funciona em modo estacao (STA), abrindo uma conexao TCP
 * e mandando um HTTP POST cru com um JSON pequeno no corpo.
 *
 * Assumido: firmware AT "de fabrica" (AT+CWMODE, AT+CWJAP, AT+CIPSTART,
 * AT+CIPSEND). Se seu modulo tiver outro firmware (ex: NodeMCU/Lua ou
 * esp-link) esses comandos vao mudar.
 * ===================================================================== */

#define RESP_BUF_SIZE 96

/* Le da UART2 ate achar "token" na resposta, ou estourar o timeout.
 * Retorna 1 se achou o token, 0 caso contrario. */
static uint8_t esp_wait_for(const char *token, uint16_t timeout_ms) {
    char buf[RESP_BUF_SIZE];
    uint8_t pos = 0;
    uint16_t elapsed = 0;
    memset(buf, 0, sizeof(buf));

    while (elapsed < timeout_ms) {
        char c;
        if (uart2_getc_timeout(&c, 20)) {
            if (pos < RESP_BUF_SIZE - 1) {
                buf[pos++] = c;
            } else {
                /* desliza o buffer, mantendo so o final (janela deslizante) */
                memmove(buf, buf + 1, RESP_BUF_SIZE - 2);
                buf[RESP_BUF_SIZE - 2] = c;
            }
            buf[pos < RESP_BUF_SIZE ? pos : RESP_BUF_SIZE - 1] = '\0';

            if (strstr(buf, token) != NULL) return 1;
        } else {
            elapsed += 20;
        }
    }
    return 0;
}

static void esp_send_cmd(const char *cmd) {
    uart2_puts(cmd);
    uart2_puts("\r\n");
}

uint8_t esp_init(void) {
    esp_send_cmd("AT+RST");
    _delay_ms(1500); /* tempo do modulo reiniciar */

    esp_send_cmd("ATE0"); /* desliga eco, facilita parsear respostas */
    esp_wait_for("OK", 1000);

    esp_send_cmd("AT+CWMODE=1"); /* modo estacao */
    return esp_wait_for("OK", 2000);
}

uint8_t esp_connect_wifi(const char *ssid, const char *pass) {
    char cmd[96];
    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", ssid, pass);
    esp_send_cmd(cmd);
    /* conectar + obter IP pode demorar alguns segundos */
    return esp_wait_for("OK", 15000);
}

uint8_t esp_enviar_ponto(uint16_t funcionario_id, uint16_t score) {
    char cmd[64];
    char json[80];
    char http_req[192];

    /* monta o corpo JSON */
    snprintf(json, sizeof(json),
             "{\"matricula\":%u,\"score\":%u}", funcionario_id, score);

    /* monta a requisicao HTTP crua */
    int json_len = strlen(json);
    snprintf(http_req, sizeof(http_req),
             "POST %s HTTP/1.1\r\n"
             "Host: %s\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %d\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             SERVER_PATH, SERVER_HOST, json_len, json);

    /* abre conexao TCP com o servidor */
    snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%d",
             SERVER_HOST, SERVER_PORT);
    esp_send_cmd(cmd);
    if (!esp_wait_for("OK", 5000) && !esp_wait_for("CONNECT", 5000)) {
        return 0;
    }

    /* avisa quantos bytes vamos mandar */
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d", (int)strlen(http_req));
    esp_send_cmd(cmd);
    if (!esp_wait_for(">", 2000)) return 0;

    uart2_puts(http_req);

    /* espera confirmacao de envio e uma resposta HTTP com status 2xx */
    if (!esp_wait_for("SEND OK", 3000)) return 0;

    /* procura por "HTTP/1.1 2" (200, 201, etc.) na resposta do servidor */
    return esp_wait_for("HTTP/1.1 2", 5000);
}
