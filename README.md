# Totem de Ponto - SENAI (C puro / AVR)

Firmware em **C puro** (avr-gcc + avr-libc, sem framework Arduino) para um totem
de registro de ponto com leitor biométrico e envio via Wi-Fi.

## Hardware assumido

- **Placa:** Arduino Mega2560 (ATmega2560) — escolhido por ter 4 UARTs de
  hardware, necessário porque o leitor biométrico e o módulo Wi-Fi usam serial
  ao mesmo tempo. Se você for usar um Uno/Nano, precisaria de um dos dois em
  software serial, o que complica bastante — me avise se for esse o caso que eu
  adapto.
- **Leitor biométrico:** sensor AS608 / R307 (protocolo serial padrão, os
  módulos "Adafruit Fingerprint" e clones chineses usam o mesmo protocolo) —
  ligado na **UART1** (pinos 18/19 do Mega), 57600 bps.
- **Wi-Fi:** módulo ESP8266 com firmware AT de fábrica — ligado na **UART2**
  (pinos 16/17 do Mega). **Atenção:** o ESP8266 opera em 3.3V, então use um
  level shifter ou divisor de tensão no RX dele.
- **Feedback:** LED verde, LED vermelho e buzzer no `PORTA` (pinos 22, 23, 24).

## Estrutura dos arquivos

| Arquivo           | Responsabilidade                                          |
|--------------------|-------------------------------------------------------------|
| `config.h`         | Todas as constantes ajustáveis (pinos, baud, Wi-Fi, servidor) |
| `uart.c/.h`        | Driver das 3 UARTs (polling, sem interrupção)              |
| `fingerprint.c/.h` | Protocolo do sensor AS608/R307 (GetImage, Img2Tz, Search)  |
| `esp8266.c/.h`     | Comandos AT: conectar Wi-Fi e enviar HTTP POST              |
| `main.c`           | Máquina de estados principal do totem                       |

## O que o firmware faz

1. Inicializa UARTs e o ESP8266, conecta na rede Wi-Fi configurada em `config.h`.
2. Fica em loop esperando um dedo no sensor (timeout de 10s por ciclo).
3. Ao detectar, captura a imagem, converte em template e busca na memória
   interna do sensor.
4. Se encontrar (`FP_OK`), pega o **ID cadastrado no sensor** (usado como
   matrícula) e o *score* de confiança, e manda um `POST` HTTP com JSON:
   ```json
   { "matricula": 12, "score": 187 }
   ```
   para `http://SERVER_HOST:SERVER_PORT/SERVER_PATH`.
5. Dá feedback visual/sonoro de sucesso ou erro e aguarda um cooldown de 3s
   antes de aceitar a próxima leitura.

## O que **não** está incluso (premissas a revisar com você)

- **Cadastro (enroll) das digitais**: este firmware só faz a *identificação*.
  O cadastro de novas digitais no sensor normalmente é feito uma vez por
  pessoa; posso adicionar uma rotina de enroll (com um botão físico ou
  comando via serial) se você quiser que o próprio totem cadastre.
- **Data/hora do registro**: como você não tem RTC no totem, assumi que o
  **servidor** carimba o horário ao receber a requisição. Se quiser timestamp
  local, dá pra adicionar um DS3231 (I2C) facilmente.
- **Lógica de entrada/saída**: o firmware só envia "bati o ponto", quem decide
  se é entrada ou saída é o servidor (baseado no histórico). Se quiser essa
  lógica no próprio totem, dá pra adicionar.
- **Segurança**: a requisição vai em HTTP puro (sem TLS), pois o ESP8266 com
  firmware AT básico tem suporte limitado a HTTPS. Para produção, considere
  usar `AT+CIPSSLCCONF` (se o firmware suportar) ou fazer o TLS terminar num
  proxy dentro da rede local do SENAI.
- **Robustez de rede**: se a conexão Wi-Fi cair, o firmware não reconecta
  automaticamente ainda — dá pra adicionar um `esp_connect_wifi()` de retry
  dentro do loop se cair muito.

## Como compilar e gravar

```bash
sudo apt install gcc-avr avr-libc avrdude   # se ainda não tiver
cd totem_ponto
make                    # gera totem_ponto.hex
make flash PORT=/dev/ttyUSB0   # grava na placa (ajuste a porta)
```

## Ajustes que você provavelmente vai querer fazer

- `WIFI_SSID` / `WIFI_PASS` / `SERVER_HOST` / `SERVER_PORT` / `SERVER_PATH`
  em `config.h`.
- Baud rate do sensor biométrico, se o seu módulo vier configurado diferente
  de 57600 (alguns permitem mudar via `AT+PS_SetBaudRate`, não implementado
  aqui).
- Endpoint do servidor: hoje espero um `POST` simples com JSON; ajuste
  `esp_enviar_ponto()` em `esp8266.c` se seu backend esperar outro formato
  (form-urlencoded, header de autenticação, etc.).

Qualquer coisa é só chamar — como só vai ser você mesmo mexendo nisso,
qualquer ajuste no protocolo/servidor eu adapto rapidinho.
