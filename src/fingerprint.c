#include <util/delay.h>
#include "fingerprint.h"
#include "uart.h"
#include "config.h"

/* =====================================================================
 * fingerprint.c - Implementacao minima do protocolo do sensor AS608/R307
 * (o mesmo usado nos modulos "Adafruit Fingerprint" / "Waveshare UART
 * Fingerprint Reader"). So implementa os comandos que o totem precisa:
 * GetImage, Img2Tz e Search.
 *
 * Formato do pacote (todos os campos big-endian):
 *   [0xEF 0x01][endereco 4 bytes][PID 1 byte][LEN 2 bytes][conteudo...][checksum 2 bytes]
 *   checksum = soma de (PID + LEN_hi + LEN_lo + conteudo) truncada em 16 bits
 * ===================================================================== */

#define FP_HEADER_HI 0xEF
#define FP_HEADER_LO 0x01
#define FP_ADDR0 0xFF
#define FP_ADDR1 0xFF
#define FP_ADDR2 0xFF
#define FP_ADDR3 0xFF

#define PID_COMMAND 0x01
#define PID_DATA    0x02
#define PID_ACK     0x07
#define PID_END     0x08

#define CMD_GET_IMAGE 0x01
#define CMD_IMG2TZ    0x02
#define CMD_SEARCH    0x04

static void fp_send_packet(uint8_t pid, const uint8_t *content, uint16_t content_len) {
    uint16_t len = content_len + 2; /* +2 do checksum */
    uint16_t checksum = pid + (len >> 8) + (len & 0xFF);

    uart1_putc((char)FP_HEADER_HI);
    uart1_putc((char)FP_HEADER_LO);
    uart1_putc((char)FP_ADDR0);
    uart1_putc((char)FP_ADDR1);
    uart1_putc((char)FP_ADDR2);
    uart1_putc((char)FP_ADDR3);
    uart1_putc((char)pid);
    uart1_putc((char)(len >> 8));
    uart1_putc((char)(len & 0xFF));

    for (uint16_t i = 0; i < content_len; i++) {
        uart1_putc((char)content[i]);
        checksum += content[i];
    }

    uart1_putc((char)(checksum >> 8));
    uart1_putc((char)(checksum & 0xFF));
}

/* Le a resposta (pacote ACK) do sensor. Copia o conteudo (sem PID/LEN/checksum)
 * em out_buf (deve caber ate out_max bytes) e devolve o tamanho do conteudo lido.
 * Retorna -1 em caso de timeout/erro de framing. */
static int16_t fp_read_packet(uint8_t *out_buf, uint8_t out_max, uint16_t timeout_ms) {
    char c;

    /* sincroniza com o cabecalho 0xEF 0x01 */
    if (!uart1_getc_timeout(&c, timeout_ms) || (uint8_t)c != FP_HEADER_HI) return -1;
    if (!uart1_getc_timeout(&c, timeout_ms) || (uint8_t)c != FP_HEADER_LO) return -1;

    /* endereco (4 bytes) - ignorado */
    for (uint8_t i = 0; i < 4; i++) {
        if (!uart1_getc_timeout(&c, timeout_ms)) return -1;
    }

    /* PID */
    if (!uart1_getc_timeout(&c, timeout_ms)) return -1;

    /* LEN (2 bytes) */
    char len_hi, len_lo;
    if (!uart1_getc_timeout(&len_hi, timeout_ms)) return -1;
    if (!uart1_getc_timeout(&len_lo, timeout_ms)) return -1;
    uint16_t len = ((uint8_t)len_hi << 8) | (uint8_t)len_lo;

    if (len < 2) return -1;
    uint16_t content_len = len - 2; /* sem o checksum */

    uint8_t n = 0;
    for (uint16_t i = 0; i < content_len; i++) {
        if (!uart1_getc_timeout(&c, timeout_ms)) return -1;
        if (n < out_max) out_buf[n++] = (uint8_t)c;
    }

    /* checksum (2 bytes) - lido e descartado (nao validamos por simplicidade) */
    if (!uart1_getc_timeout(&c, timeout_ms)) return -1;
    if (!uart1_getc_timeout(&c, timeout_ms)) return -1;

    return (int16_t)n;
}

void fp_init(void) {
    uart1_init(UART1_BAUD);
}

uint8_t fp_get_image(void) {
    uint8_t cmd[1] = { CMD_GET_IMAGE };
    fp_send_packet(PID_COMMAND, cmd, 1);

    uint8_t resp[1];
    int16_t n = fp_read_packet(resp, sizeof(resp), 500);
    if (n < 1) return FP_COMM_ERROR;
    return resp[0];
}

uint8_t fp_img2tz(uint8_t buffer_id) {
    uint8_t cmd[2] = { CMD_IMG2TZ, buffer_id };
    fp_send_packet(PID_COMMAND, cmd, 2);

    uint8_t resp[1];
    int16_t n = fp_read_packet(resp, sizeof(resp), 500);
    if (n < 1) return FP_COMM_ERROR;
    return resp[0];
}

uint8_t fp_search(uint8_t buffer_id, uint16_t *finger_id, uint16_t *score) {
    /* busca em toda a capacidade da memoria do sensor (ate 1000 posicoes) */
    uint8_t cmd[5] = {
        CMD_SEARCH,
        buffer_id,
        0x00, 0x00,      /* posicao inicial = 0            */
        (1000 >> 8) & 0xFF /* nota: 1000 cabe em 2 bytes, ver abaixo */
    };
    /* pageNum precisa de 2 bytes: vamos montar certinho */
    uint8_t cmd2[6] = {
        CMD_SEARCH,
        buffer_id,
        0x00, 0x00,             /* start page (16 bits) */
        (1000 >> 8) & 0xFF, 1000 & 0xFF /* page number (16 bits) */
    };
    (void)cmd; /* descarta o rascunho acima */

    fp_send_packet(PID_COMMAND, cmd2, sizeof(cmd2));

    uint8_t resp[5];
    int16_t n = fp_read_packet(resp, sizeof(resp), 1000);
    if (n < 1) return FP_COMM_ERROR;

    uint8_t confirmation = resp[0];
    if (confirmation == FP_OK && n >= 5) {
        *finger_id = ((uint16_t)resp[1] << 8) | resp[2];
        *score     = ((uint16_t)resp[3] << 8) | resp[4];
    }
    return confirmation;
}

uint8_t fp_identificar(uint16_t *finger_id, uint16_t *score, uint16_t timeout_ms) {
    uint16_t waited = 0;
    uint8_t status;

    /* espera ate detectar um dedo no sensor (ou estourar o timeout) */
    do {
        status = fp_get_image();
        if (status == FP_OK) break;
        if (status != FP_NO_FINGER) return status; /* erro de comunicacao real */
        _delay_ms(50);
        waited += 50;
    } while (waited < timeout_ms);

    if (status != FP_OK) return FP_TIMEOUT;

    status = fp_img2tz(1);
    if (status != FP_OK) return status;

    return fp_search(1, finger_id, score);
}
