# `make` builds admgsym, and `make clean` removes it

tool := admgsym$(if $(filter Windows_NT,$(OS)),.exe)

# Prints nothing when the tool is already built
build: $(tool)
	@true

# admgsym uses miniz for compression and CRC-32 only, so the rest of miniz is left out
miniz_options := $(addprefix -DMINIZ_NO_,ARCHIVE_APIS TIME STDIO ZLIB_COMPATIBLE_NAMES)

$(tool): admgsym.c miniz.c miniz.h elf.h
	$(CC) $(CFLAGS) -O2 $(miniz_options) $(filter %.c,$^) -o $@ $(LDFLAGS)

.PHONY: build clean
clean:
	rm -f admgsym admgsym.exe
