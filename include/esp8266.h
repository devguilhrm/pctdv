#ifndef ESP8266_H
#define ESP8266_H

#include <stdint.h>

/* Inicializa a UART2 e reseta/testa o modulo. Retorna 1 se respondeu OK. */
uint8_t esp_init(void);

/* Conecta na rede Wi-Fi configurada em config.h. Retorna 1 em sucesso. */
uint8_t esp_connect_wifi(const char *ssid, const char *pass);

/* Envia o registro de ponto (id do funcionario + score do match) para o
 * servidor via HTTP POST (JSON). Retorna 1 se o servidor confirmou (2xx). */
uint8_t esp_enviar_ponto(uint16_t funcionario_id, uint16_t score);

#endif /* ESP8266_H */
