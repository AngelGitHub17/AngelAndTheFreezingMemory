.SUFFIXES:
-include $(DEVKITARM)/3ds_rules
VERSION:=0.17
# version à publier comme jeu complet, même si une petite mise à jour suffirait
COMPLET:=0.17
APP_TITLE:=Angel and the Freezing Memory
APP_DESCRIPTION:=Demo $(VERSION) - Un jeu de DidiKaria
APP_AUTHOR:=DidiKaria - NounoursCorp
T:=build$(SUF)
ARCH:=-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CF:=-O2 -Wall -Wno-unused-function -mword-relocations -ffunction-sections -ffast-math $(ARCH) -D__3DS__ -I$(CTRULIB)/include -I$(T) -Isource -DVERSION=\"$(VERSION)\" $(DEF)
all: $(T)/jeu.3dsx
# même arrondi sur tous les processeurs : sinon, les mises à jour contiendraient des fichiers « changés » pour rien
donnees: export OPENBLAS_CORETYPE=Haswell
donnees: ; python3 outils/modeles.py && python3 outils/sons.py && python3 outils/interface.py
$(T): ; mkdir -p $(T)
$(T)/scene.shbin: source/scene.v.pica | $(T) ; picasso -o $@ $<
romfs/atlas.t3x: gfx/atlas.png ; tex3ds -f rgba8 -z auto -o $@ $<
romfs/logo.t3x: gfx/logo.png ; tex3ds -f rgba8 -z auto -o $@ $<
romfs/portraits.t3x: gfx/portraits.png ; tex3ds -f rgb8 -z auto -o $@ $<
romfs/carte.t3x: gfx/carte.png ; tex3ds -f rgb565 -z auto -o $@ $<
romfs/pixel.bcfnt: gfx/pixel.ttf ; mkbcfnt -s 13 -o $@ $<
romfs/scene.shbin: $(T)/scene.shbin ; cp $< $@
RF:=romfs/atlas.t3x romfs/logo.t3x romfs/portraits.t3x romfs/carte.t3x romfs/pixel.bcfnt romfs/scene.shbin
$(T)/main.o: source/main.c source/genere.h source/maj.h Makefile | $(T) ; arm-none-eabi-gcc $(CF) -c $< -o $@
$(T)/jeu.elf: $(T)/main.o ; arm-none-eabi-gcc -specs=3dsx.specs $(ARCH) $< -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm -o $@
$(T)/jeu.smdh: gfx/icon.png ; smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $< $@
$(T)/jeu.3dsx: $(T)/jeu.elf $(T)/jeu.smdh $(RF) $(wildcard romfs/*) ; 3dsxtool $(T)/jeu.elf $@ --smdh=$(T)/jeu.smdh --romfs=romfs
