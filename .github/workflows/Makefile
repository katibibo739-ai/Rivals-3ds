TARGET		:= rivals-demake
BUILD		:= build
SOURCES		:= source
DATA		:= data
INCLUDES	:= include
ROMFS		:= romfs

ARCHFLAGS	:= -march=armv6k -mtune=mpcore -mfloat-abi=hard
CFLAGS		:= -Wall -O2 -ffunction-sections $(ARCHFLAGS)
CXXFLAGS	:= $(CFLAGS)
ASFLAGS		:= -g $(ARCHFLAGS)
LDFLAGS		:= -specs=3dsx.specs -g $(ARCHFLAGS)

LIBS		:= -lcitro2d -lcitro3d -lm -lctru

include $(DEVKITPRO)/libctru/switch_rules

%.3dsx: %.elf
