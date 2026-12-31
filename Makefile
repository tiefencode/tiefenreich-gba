export DEVKITPRO ?= /opt/devkitpro
export DEVKITARM ?= $(DEVKITPRO)/devkitARM

#---------------------------------------------------------------------------------------------------------------------
# TARGET is the name of the output.
# BUILD is the directory where object files & intermediate files will be placed.
# LIBBUTANO is the main directory of butano library (https://github.com/GValiente/butano).
# PYTHON is the path to the python interpreter.
# SOURCES is a list of directories containing source code.
# INCLUDES is a list of directories containing extra header files.
# DATA is a list of directories containing binary data files with *.bin extension.
# GRAPHICS is a list of files and directories containing files to be processed by grit.
# AUDIO is a list of files and directories containing files to be processed by the audio backend.
# AUDIOBACKEND specifies the backend used for audio playback. Supported backends: maxmod, aas, null.
# AUDIOTOOL is the path to the tool used process the audio files.
# DMGAUDIO is a list of files and directories containing files to be processed by the DMG audio backend.
# DMGAUDIOBACKEND specifies the backend used for DMG audio playback. Supported backends: default, null.
# ROMTITLE is a uppercase ASCII, max 12 characters text string containing the output ROM title.
# ROMCODE is a uppercase ASCII, max 4 characters text string containing the output ROM code.
# USERFLAGS is a list of additional compiler flags:
#     Pass -flto to enable link-time optimization.
#     Pass -O0 or -Og to try to make debugging work.
# USERCXXFLAGS is a list of additional compiler flags for C++ code only.
# USERASFLAGS is a list of additional assembler flags.
# USERLDFLAGS is a list of additional linker flags:
#     Pass -flto=<number_of_cpu_cores> to enable parallel link-time optimization.
# USERLIBDIRS is a list of additional directories containing libraries.
#     Each libraries directory must contains include and lib subdirectories.
# USERLIBS is a list of additional libraries to link with the project.
# DEFAULTLIBS links standard system libraries when it is not empty.
# STACKTRACE enables stack trace logging when it is not empty.
# USERBUILD is a list of additional directories to remove when cleaning the project.
# EXTTOOL is an optional command executed before processing audio, graphics and code files.
#
# All directories are specified relative to the project directory where the makefile is found.
#---------------------------------------------------------------------------------------------------------------------
TARGET      	:=  $(notdir $(CURDIR))
BUILD       	:=  build
LIBBUTANO   	:=  third_party/butano/butano
PYTHON      	:=  python3
SOURCES     	:=  src
INCLUDES    	:=  include third_party/butano/common/include
DATA        	:=
GRAPHICS    	:=  graphics third_party/butano/common/graphics
AUDIO       	:=  audio
AUDIOBACKEND	:=  maxmod
AUDIOTOOL		:=  
DMGAUDIO    	:=  dmg_audio
DMGAUDIOBACKEND	:=  default
ROMTITLE    	:=  TIEFENREICH
ROMCODE     	:=  STFP
USERFLAGS   	:=  -DBN_CFG_SPRITES_MAX_SORT_LAYERS=128 -DBN_CFG_SPRITES_MAX_ITEMS=240 -DBN_CFG_AUDIO_MAX_SOUND_CHANNELS=8 $(EXTRAFLAGS)
USERCXXFLAGS	:=  -fconstexpr-ops-limit=200000000
USERASFLAGS 	:=  
USERLDFLAGS 	:=  
USERLIBDIRS 	:=  
USERLIBS    	:=  
DEFAULTLIBS 	:=  
STACKTRACE		:=	
USERBUILD   	:=  
EXTTOOL     	:=  

#---------------------------------------------------------------------------------------------------------------------
# Export absolute butano path:
#---------------------------------------------------------------------------------------------------------------------
ifndef LIBBUTANOABS
	export LIBBUTANOABS	:=	$(realpath $(LIBBUTANO))
endif

#---------------------------------------------------------------------------------------------------------------------
# Include main makefile:
#---------------------------------------------------------------------------------------------------------------------
include $(LIBBUTANOABS)/butano.mak

#---------------------------------------------------------------------------------------------------------------------
# Butano's .gba rule plus the maker code: without -m the header keeps Nintendo's 01 from the start code.
#---------------------------------------------------------------------------------------------------------------------
%.gba: %.elf
	$(SILENTCMD)$(OBJCOPY) -O binary $< $@
	@echo Fixing $(notdir $@)...
	$(SILENTCMD)gbafix -t"$(ROMTITLE)" -c"$(ROMCODE)" -m00 $@

#---------------------------------------------------------------------------------------------------------------------
# Changed flags rebuild everything: objects of the engine kept from before would keep its old limits.
#---------------------------------------------------------------------------------------------------------------------
ifeq ($(BUILD),$(notdir $(CURDIR)))
$(shell echo '$(USERFLAGS)' | cmp -s - flags || echo '$(USERFLAGS)' > flags)
$(OFILES)	:	flags
endif

#---------------------------------------------------------------------------------------------------------------------
# The ROM for the cartridge, without the debug menu, and its copy for Tiefenreich without the header's logo at 0x04 to 0x9F:
#---------------------------------------------------------------------------------------------------------------------
.PHONY: cartridge
cartridge:
	@$(MAKE) BUILD=build-cartridge TARGET=tiefenreich-gba-cartridge EXTRAFLAGS=-DCARTRIDGE
	@{ head -c 4 tiefenreich-gba-cartridge.gba; head -c 156 /dev/zero; tail -c +161 tiefenreich-gba-cartridge.gba; } > tiefenreich-gba-app.gba
