# Wardrobe clothes payloads 1.0 for GTA VI (PPSA38500). Build: PS5_PAYLOAD_SDK=/path/to/sdk make
ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
else
    $(error PS5_PAYLOAD_SDK is undefined)
endif

CFLAGS := -Wall -Werror -O2
LDADD  := -lkernel_sys

all: mandy-wardrobe.elf vicki-wardrobe.elf

mandy-wardrobe.elf: wardrobe.c lines_mandy.h
	$(CC) $(CFLAGS) -DWHO_MANDY -o $@ wardrobe.c $(LDADD)

vicki-wardrobe.elf: wardrobe.c lines_vicki.h
	$(CC) $(CFLAGS) -DWHO_VICKI -o $@ wardrobe.c $(LDADD)

clean:
	rm -f mandy-wardrobe.elf vicki-wardrobe.elf
