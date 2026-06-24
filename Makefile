CC = gcc
CFLAGS += -fPIC
BUILDDIR ?= $(PWD)/build

# Check MRC_H_PATH only if target is not format, lint, or clean
ifneq ($(filter-out format lint clean install,$(MAKECMDGOALS)),)
ifndef MRC_H_PATH
$(error MRC_H_PATH is not defined. Please set it to the path of the header path of the MRC library.)
else
$(info MRC_H_PATH set to $(MRC_H_PATH))
endif
endif



INCDIR := $(BUILDDIR)/include
OBJDIR := $(BUILDDIR)/obj
BINDIR := $(BUILDDIR)/bin
LIBDIR := $(BUILDDIR)/lib


CFLAGS += -I$(MRC_H_PATH) -g

SRCS := src/vmrc_symbols.c \
	src/vmrc_ibv_overwrites.c \
	src/vmrc_ht.c \
	src/vmrc_provider.c

HEADERS := src/include/vmrc_symbols.h \
	src/include/vmrc_ht.h \
	src/include/vmrc_log.h \
	src/include/vmrc_provider.h \
	src/include/vmrc_version.h

OBJECTS := $(patsubst src/%.c, $(OBJDIR)/%.o, $(SRCS))
DEBUG_OBJECTS := $(patsubst src/%.c, $(OBJDIR)/%_debug.o, $(SRCS))

# Objects fed to the linker (core objects plus any provider overlay object).
LINK_OBJECTS := $(OBJECTS)
LINK_DEBUG_OBJECTS := $(DEBUG_OBJECTS)

# Optional provider overlay, e.g. `make VMRC_PROVIDER=ionic`. This keeps all
# provider-specific symbol bindings out of the provider-neutral core. When set,
# the overlay's translation unit and its version-script fragment are merged in.
VERSION_MAP := version_script.map
ifdef VMRC_PROVIDER
PROVIDER_DIR := providers/$(VMRC_PROVIDER)
PROVIDER_SRC := $(PROVIDER_DIR)/vmrc_$(VMRC_PROVIDER).c
PROVIDER_MAP := $(PROVIDER_DIR)/$(VMRC_PROVIDER).map
PROVIDER_OBJ := $(OBJDIR)/provider_$(VMRC_PROVIDER).o
PROVIDER_DEBUG_OBJ := $(OBJDIR)/provider_$(VMRC_PROVIDER)_debug.o
LINK_OBJECTS += $(PROVIDER_OBJ)
LINK_DEBUG_OBJECTS += $(PROVIDER_DEBUG_OBJ)
VERSION_MAP := $(BUILDDIR)/version_script_$(VMRC_PROVIDER).map
endif

TARGETS := $(LIBDIR)/libibverbs.so $(LIBDIR)/debug/libibverbs_debug.so

all: build tests

build: $(TARGETS)

$(LIBDIR)/libibverbs.so: $(LINK_OBJECTS) $(VERSION_MAP)
	@printf "Linking %s\n" $@
	@mkdir -p `dirname $@`
	$(CC) -fPIC -shared -o $@ $(LINK_OBJECTS) $(LDFLAGS) -Wl,--version-script=$(VERSION_MAP)

$(LIBDIR)/debug/libibverbs_debug.so: $(LINK_DEBUG_OBJECTS) $(VERSION_MAP)
	@printf "Linking %s\n" $@
	@mkdir -p `dirname $@`
	$(CC) -fPIC -shared -o $@ $(LINK_DEBUG_OBJECTS) $(LDFLAGS) -Wl,--version-script=$(VERSION_MAP)

$(OBJECTS): $(OBJDIR)/%.o: src/%.c $(HEADERS)
	@printf "Compiling %-35s > %s\n" $< $@
	@mkdir -p `dirname $@`
	$(CC) -c $(CFLAGS) -fvisibility=hidden $< -o $@

$(DEBUG_OBJECTS): $(OBJDIR)/%_debug.o: src/%.c $(HEADERS)
	@printf "Compiling debug %-35s > %s\n" $< $@
	@mkdir -p `dirname $@`
	$(CC) -c $(CFLAGS) -DVMRC_DEBUG -fvisibility=hidden $< -o $@

ifdef VMRC_PROVIDER
$(PROVIDER_OBJ): $(PROVIDER_SRC) $(HEADERS)
	@printf "Compiling provider %-26s > %s\n" $< $@
	@mkdir -p `dirname $@`
	$(CC) -c $(CFLAGS) -Isrc -fvisibility=hidden $< -o $@

$(PROVIDER_DEBUG_OBJ): $(PROVIDER_SRC) $(HEADERS)
	@printf "Compiling provider debug %-20s > %s\n" $< $@
	@mkdir -p `dirname $@`
	$(CC) -c $(CFLAGS) -Isrc -DVMRC_DEBUG -fvisibility=hidden $< -o $@

# Merge the core IBVERBS version nodes with the provider's symbol fragment.
$(VERSION_MAP): version_script.map $(PROVIDER_MAP)
	@mkdir -p `dirname $@`
	@{ cat version_script.map; echo; cat $(PROVIDER_MAP); } > $@
endif

TESTS=tests/check_sanity.c

TESTS_OBJ=$(TESTS:.c=)

tests: $(TESTS_OBJ)

$(TESTS_OBJ): %: %.c build
	$(CC) $(CFLAGS) $< -o $@ -libverbs $(LDFLAGS)

install: build
	mkdir -p $(PREFIX)/lib
	cp $(LIBDIR)/libibverbs.so $(PREFIX)/lib/

# Formatting.
FORMAT_SOURCES=$(SRCS) $(HEADERS) $(TESTS) $(PROVIDER_SRC)

.PHONY: format
format: 
	clang-format --verbose -i $(FORMAT_SOURCES)

.PHONY: lint
lint:
	clang-format --verbose --dry-run $(FORMAT_SOURCES)

.PHONY: clean
clean:
	rm -rf $(OBJDIR) $(LIBDIR) $(BINDIR) $(INCDIR) $(TESTS_OBJ)