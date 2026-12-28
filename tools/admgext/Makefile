# `make` builds admgext, and `make clean` removes it

tool := admgext$(if $(filter Windows_NT,$(OS)),.exe)

# Prints nothing when the tool is already built
build: $(tool)
	@true

# The ELF definitions and miniz are admgsym's, so its folder has to be beside this one
shared := ../admgsym
# admgext uses miniz for CRC-32 only, so the rest of miniz is left out
miniz_options := $(addprefix -DMINIZ_NO_,ARCHIVE_APIS TIME STDIO ZLIB_COMPATIBLE_NAMES)

$(tool): admgext.c $(addprefix $(shared)/,miniz.c miniz.h elf.h)
	$(CC) $(CFLAGS) -O2 -I$(shared) $(miniz_options) $(filter %.c,$^) -o $@ $(LDFLAGS)

.PHONY: build clean
clean:
	rm -f admgext admgext.exe
