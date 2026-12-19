# ==============================================================================
# Vendored libcurl build  (third_party/curl/Makefile)
#
# Compiles the trimmed curl sources in lib/ into one static library with no
# ./configure, CMake or autotools. Called by the top-level makefile, but also
# runnable alone:   make -C third_party/curl  [TLS=none]
#
# Output (paths relative to the project root):
#   lib/<Platform>/libcurl/libcurl.a   static library (TLS backend merged in)
#   include/libcurl/curl/*.h           public headers (use -Iinclude/libcurl)
#
# Targets: all (default), clean (this platform), purge (every platform), info
# Parallel builds: the top-level makefile calls this with -j<cores>.
# Standalone:  make -C third_party/curl -j8
#
# TLS backend (TLS=auto|schannel|mbedtls|none):
#   Windows -> schannel (built into Windows, ships nothing extra)
#   Linux   -> mbedtls  (vendored in third_party/mbedtls, merged into libcurl.a)
#              falls back to "none" (HTTP only) if that folder is missing
# ==============================================================================

.DEFAULT_GOAL := all

CC   ?= gcc
AR   ?= ar
MODE ?= release

ROOT    ?= ../..

ifeq ($(OS),Windows_NT)
    PLATFORM ?= Windows
else
    PLATFORM ?= Linux
endif

OUT_LIB     ?= $(ROOT)/lib/$(PLATFORM)/libcurl
OUT_INC_DIR ?= $(ROOT)/include/libcurl
OUT_INC     ?= $(OUT_INC_DIR)/curl
OBJ_BASE    ?= $(ROOT)/obj/curl
OBJ_DIR     ?= $(OBJ_BASE)/$(PLATFORM)/$(MODE)

ifeq ($(PLATFORM),Windows)
    ifeq ($(OS),Windows_NT)
        SHELL := cmd.exe
        MKDIR  = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
        CP     = copy /y "$(subst /,\,$(1))" "$(subst /,\,$(2))" >nul
        RMDIR  = if exist "$(subst /,\,$(1))" rmdir /s /q "$(subst /,\,$(1))"
        RMDIR_EMPTY = if exist "$(subst /,\,$(1))" rmdir "$(subst /,\,$(1))" 2>nul
    endif
endif
ifndef MKDIR
    MKDIR  = mkdir -p "$(1)"
    CP     = cp "$(1)" "$(2)"
    RMDIR  = rm -rf "$(1)"
    RMDIR_EMPTY = rmdir "$(1)" 2>/dev/null || true
endif

# ---------- TLS backend ---------------------------------------------------------
TLS ?= auto
MBEDTLS_DIR ?= ../mbedtls

ifeq ($(TLS),auto)
    ifeq ($(PLATFORM),Windows)
        TLS := schannel
    else ifneq ($(wildcard $(MBEDTLS_DIR)/library),)
        TLS := mbedtls
    else
        TLS := none
        $(warning third_party/mbedtls not found: building libcurl WITHOUT https support)
    endif
endif

TLS_DEFS :=
TLS_INC  :=
TLS_SRC  :=
ifeq ($(TLS),schannel)
    TLS_DEFS := -DUSE_SCHANNEL -DUSE_WINDOWS_SSPI -DUSE_WINDOWS_SSPI
else ifeq ($(TLS),mbedtls)
    TLS_DEFS := -DUSE_MBEDTLS -DMBEDTLS_CONFIG_FILE='"mbedtls_user_config.h"'
    TLS_INC  := -I$(MBEDTLS_DIR)/include -I$(MBEDTLS_DIR)/library -Iconfig/$(PLATFORM)
    TLS_SRC  := $(wildcard $(MBEDTLS_DIR)/library/*.c)
else ifneq ($(TLS),none)
    $(error Unknown TLS='$(TLS)'. Use auto, schannel, mbedtls or none)
endif

# ---------- feature switches (shared by every platform) -------------------------
# We only need HTTP(S) GET, redirects and basic proxy support. To re-enable
# something, delete its name here and restore the matching lib/ file(s) from a
# curl source tarball if the build complains.
DISABLE := DICT FILE FTP GOPHER IMAP KERBEROS_AUTH LDAP LDAPS MQTT NEGOTIATE_AUTH \
           POP3 RTSP SMB SMTP TELNET TFTP WEBSOCKETS
DISABLE_DEFS := $(addprefix -DCURL_DISABLE_,$(DISABLE))

ifeq ($(MODE),debug)
    OPT := -Og -g
else
    OPT := -Os -DNDEBUG
endif

# -ffunction-sections/-fdata-sections let the final link drop unused code
# (the top-level makefile links with -Wl,--gc-sections).
CFLAGS += -std=gnu17 $(OPT) -w -ffunction-sections -fdata-sections \
          -DBUILDING_LIBCURL -DCURL_STATICLIB $(DISABLE_DEFS) $(TLS_DEFS) \
          -Ilib -Iinclude $(TLS_INC)

# hand-written curl_config.h per platform (curl's own config-win32.h is MSVC-only)
CFLAGS += -DHAVE_CONFIG_H -Iconfig/$(PLATFORM)
ifeq ($(PLATFORM),Windows)
    CFLAGS += -D_WIN32_WINNT=0x0601
endif

# ---------- sources -------------------------------------------------------------
CURL_DIRS := lib lib/curlx lib/vauth lib/vdns lib/vquic lib/vtls
CURL_SRC  := $(foreach d,$(CURL_DIRS),$(wildcard $(d)/*.c))

# curl and mbedTLS both have md5.c, sha256.c ... so mbedTLS objects get a prefix
# (ar would otherwise treat same-named objects as one archive member and drop one)
CURL_OBJS := $(addprefix $(OBJ_DIR)/,$(notdir $(CURL_SRC:.c=.o)))
TLS_OBJS  := $(addprefix $(OBJ_DIR)/mbedtls_,$(notdir $(TLS_SRC:.c=.o)))
OBJS := $(CURL_OBJS) $(TLS_OBJS)
DEPS := $(OBJS:.o=.d)
HDRS := $(wildcard include/curl/*.h)
OUT_HDRS := $(patsubst include/curl/%,$(OUT_INC)/%,$(HDRS))
LIBFILE := $(OUT_LIB)/libcurl.a

# objects are flat (obj/.../name.o), so source file names must be unique
ifneq ($(words $(sort $(notdir $(CURL_SRC)))),$(words $(notdir $(CURL_SRC))))
    $(error Two source files share a file name; the flat object layout needs unique names)
endif

vpath %.c $(sort $(dir $(CURL_SRC)))

# flag / config changes must trigger a rebuild
$(OBJS): Makefile $(wildcard config/$(PLATFORM)/*.h)

.PHONY: all clean purge info
all: $(LIBFILE) $(OUT_HDRS)

info:
	@echo libcurl: platform=$(PLATFORM) tls=$(TLS) mode=$(MODE) sources=$(words $(CURL_SRC) $(TLS_SRC))

$(LIBFILE): $(OBJS) | $(OUT_LIB)
	@echo Archiving $@
	@$(AR) rcs "$@" $(OBJS)

$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	@echo Compiling $<
	$(CC) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

# explicit source dir (not vpath): mbedTLS md5.c must not resolve to curl's lib/md5.c
$(TLS_OBJS): $(OBJ_DIR)/mbedtls_%.o: $(MBEDTLS_DIR)/library/%.c | $(OBJ_DIR)
	@echo Compiling $<
	$(CC) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

$(OUT_INC)/%.h: include/curl/%.h | $(OUT_INC)
	@$(call CP,$<,$@)

$(OBJ_DIR) $(OUT_LIB) $(OUT_INC):
	@$(call MKDIR,$@)

# clean: this platform's objects, library and the copied headers
clean:
	@$(call RMDIR,$(OBJ_BASE)/$(PLATFORM))
	@$(call RMDIR,$(OUT_LIB))
	@$(call RMDIR,$(OUT_INC_DIR))
	@$(call RMDIR_EMPTY,$(ROOT)/lib/$(PLATFORM))
	@$(call RMDIR_EMPTY,$(ROOT)/lib)
	@$(call RMDIR_EMPTY,$(OBJ_BASE))

# purge: curl output for every platform
purge:
	@$(call RMDIR,$(OBJ_BASE))
	@$(call RMDIR,$(ROOT)/lib/Linux/libcurl)
	@$(call RMDIR,$(ROOT)/lib/Windows/libcurl)
	@$(call RMDIR,$(OUT_INC_DIR))
	@$(call RMDIR_EMPTY,$(ROOT)/lib/Linux)
	@$(call RMDIR_EMPTY,$(ROOT)/lib/Windows)
	@$(call RMDIR_EMPTY,$(ROOT)/lib)

-include $(DEPS)
