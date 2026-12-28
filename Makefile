BLOCKSDS ?= /opt/blocksds/core

NAME := shapez-dsi

GAME_TITLE := Shapez DSi
GAME_SUBTITLE := Factory Building
GAME_AUTHOR := DDS

GAME_ICON := graphics/icon.png

SOURCEDIRS := source

INCLUDEDIRS := source

LIBS := -lnds9

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile