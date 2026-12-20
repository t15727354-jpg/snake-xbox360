ifeq ($(strip $(DEVKITXENON)),)
$(error "Defina DEVKITXENON, ex: export DEVKITXENON=/usr/local/xenon")
endif

include $(DEVKITXENON)/rules

TARGET   := snake
BUILD    := build
SOURCES  := .
INCLUDES :=

CFLAGS   = -g -O2 -Wall $(MACHDEP) $(INCLUDE)
LDFLAGS  = -g $(MACHDEP) -Wl,-Map,$(notdir $@).map
LIBS     := -lxenon -lm

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(CURDIR)
export DEPSDIR  := $(CURDIR)/$(BUILD)
export CFILES   := $(notdir $(wildcard *.c))
export OFILES   := $(CFILES:.c=.o)
export LD       := $(CC)
export INCLUDE  := -I$(CURDIR) -I$(LIBXENON_INC)
export LIBPATHS := -L$(LIBXENON_LIB)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).elf32 $(OUTPUT).xex

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).elf32: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
