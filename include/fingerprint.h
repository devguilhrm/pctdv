#ifndef FINGERPRINT_H
#define FINGERPRINT_H

#include <stdint.h>

/* Codigos de confirmacao mais usados no protocolo AS608/R307 */
#define FP_OK           0x00
#define FP_ERR_PACKET   0x01
#define FP_NO_FINGER    0x02
#define FP_ERR_ENROLL   0x03
#define FP_ERR_IMG_MESS 0x06
#define FP_NO_MATCH     0x08
#define FP_NOT_FOUND    0x09
#define FP_TIMEOUT      0xFE
#define FP_COMM_ERROR   0xFF

void fp_init(void);

/* Tenta capturar a imagem do dedo no sensor. Retorna FP_OK se conseguiu. */
uint8_t fp_get_image(void);

/* Converte a imagem capturada em template, guardando no buffer indicado (1 ou 2) */
uint8_t fp_img2tz(uint8_t buffer_id);

/* Busca o template do buffer indicado na biblioteca do sensor (todas as posicoes).
 * Se encontrar, preenche finger_id (posicao na memoria do sensor) e score. */
uint8_t fp_search(uint8_t buffer_id, uint16_t *finger_id, uint16_t *score);

/* Atalho: espera dedo, captura, converte e busca. Bloqueia ate detectar um dedo
 * (com timeout) ou terminar o processo. */
uint8_t fp_identificar(uint16_t *finger_id, uint16_t *score, uint16_t timeout_ms);

#endif /* FINGERPRINT_H */
