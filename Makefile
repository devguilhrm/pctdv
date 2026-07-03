# Makefile - Totem de Ponto (ATmega2560 / Arduino Mega)
#
# Requisitos: avr-gcc, avr-libc, avrdude (ex: `sudo apt install gcc-avr avr-libc avrdude`)

MCU      = atmega2560
F_CPU    = 16000000UL
PORT     = /dev/ttyUSB0
BAUD     = 115200
PROGRAMMER = wiring

CC       = avr-gcc
OBJCOPY  = avr-objcopy
CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -Wall -Wextra -std=c11
TARGET   = totem_ponto

SRCS     = main.c uart.c fingerprint.c esp8266.c
OBJS     = $(SRCS:.c=.o)

all: $(TARGET).hex

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

flash: $(TARGET).hex
	avrdude -c $(PROGRAMMER) -p m2560 -P $(PORT) -b $(BAUD) -U flash:w:$(TARGET).hex:i

clean:
	rm -f *.o *.elf *.hex

.PHONY: all flash clean
