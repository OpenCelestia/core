#
# Makefile for system/core
# System-level public interface layer
#
include $(COMPILATION_RULES)
include $(PROJECT_CONFIG_FILE)

INSTALL_DIR = $(SYSTEM_CORE_INSTALL_DIR)

PROJ = system_core

MODULE_ROOT ?= $(shell pwd)
# BUILD_DIR can be passed from build.sh (e.g., out/build/system/core)
# If not provided, use local build directory
BUILD_DIR ?= $(MODULE_ROOT)/build
BIN_DIR := $(BUILD_DIR)/bin

# THIRD_PARTY_INSTALL_DIR must be passed from build.sh (e.g., out/install/third_party)
# All third-party headers and libraries must be from install directory, not source directory
# This variable is required and must be provided by build.sh
ifndef THIRD_PARTY_INSTALL_DIR
$(error THIRD_PARTY_INSTALL_DIR is not defined. It must be passed from build.sh)
endif

STATIC_LIB := lib$(PROJ).a
DYNAMIC_LIB := lib$(PROJ).so

TARGET_STATIC_LIB := $(BUILD_DIR)/$(STATIC_LIB)
TARGET_DYNAMIC_LIB := $(BUILD_DIR)/$(DYNAMIC_LIB)

# Source file list (modules migrated from hardware/common)
# Note: Third-party library source files (iniparser.c, dictionary.c) are compiled in third_party
#       and linked via third_party libraries, not compiled here.
SOURCES := \
	$(wildcard config/*.c) \
	$(wildcard crypto/*.c) \
	$(wildcard file/*.c) \
	$(wildcard geometry/*.c) \
	$(wildcard image_convert/*.c) \
	$(wildcard log/*.c) \
	$(wildcard memory/*.c) \
	$(wildcard str/*.c) \
	$(wildcard thread/*.c) \
	$(wildcard time/*.c) \
	$(wildcard watchdog/*.c) \
	$(wildcard memory/hal/$(CONFIG_SOC_PLATFORM)/*.c)  # Platform HAL implementation

# Header file list
HEADERS := $(wildcard include/*.h)

# Object files - all in BUILD_DIR
# Convert source paths to build paths: config/file.c -> $(BUILD_DIR)/config/file.o
OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SOURCES))

# Include paths
INCLUDE := -I$(MODULE_ROOT)/include
INCLUDE += -I$(MODULE_ROOT)/memory                      # HAL header path (dma_memory_hal.h)
# Product-generated config.h (out/<product>/build/project/include, exported by
# build.sh). Lets per-product resource knobs (e.g. CONFIG_MEM_COMPACT in
# thread/thread.c) gate without leaking config.h into install/include.
ifdef PROJECT_GEN_INCLUDE_DIR
INCLUDE += -I$(PROJECT_GEN_INCLUDE_DIR)
endif
# Third-party library headers (from install directory, not source directory)
# Note: Always add include paths even if conditionally used, so conditional compilation in source files works
# All third-party headers must be installed to $(THIRD_PARTY_INSTALL_DIR) before compiling system/core
INCLUDE += -I$(THIRD_PARTY_INSTALL_DIR)/iniparser/include
INCLUDE += -I$(THIRD_PARTY_INSTALL_DIR)/cjson/include

# Platform SDK header files
# Priority: 1. SOC_PLATFORM_INSTALL_DIR/include (preferred, from install directory)
#           2. SOC_PLATFORM_DIR/platform/include (fallback, from source directory)
# Platform SDK headers (ak_mem.h, ak_common.h, etc.) are needed for HAL implementations
ifdef SOC_PLATFORM_INSTALL_DIR
    INCLUDE += -I$(SOC_PLATFORM_INSTALL_DIR)/include
endif
# Fallback to source directory if install directory not available or incomplete
ifdef SOC_PLATFORM_DIR
    INCLUDE += -I$(SOC_PLATFORM_DIR)/platform/include
endif

# Library paths and linking
# Third-party libraries required by system/core (from install directory, not source directory)
# Note: Headers are always needed for compilation, libraries are needed for linking dynamic library
# All third-party libraries must be installed to $(THIRD_PARTY_INSTALL_DIR) before compiling system/core
# IMPORTANT: Only use install directory paths, NEVER reference build directory for third-party libraries
INIPARSER_LIB_DIR := $(THIRD_PARTY_INSTALL_DIR)/iniparser/lib
INIPARSER_INCLUDE_DIR := $(THIRD_PARTY_INSTALL_DIR)/iniparser/include
CJSON_LIB_DIR := $(THIRD_PARTY_INSTALL_DIR)/cjson/lib
CJSON_INCLUDE_DIR := $(THIRD_PARTY_INSTALL_DIR)/cjson/include

# Clear any LDFLAGS that might reference build directories (from COMPILATION_RULES or PROJECT_CONFIG_FILE)
# IMPORTANT: system/core should NEVER reference build directories for third-party libraries
# Strategy: Filter out any build directory references and rebuild with ONLY install directory paths
# Remove all -L flags pointing to build directories or third_party in build
LDFLAGS := $(filter-out -L%/build/%,$(LDFLAGS))
LDFLAGS := $(filter-out -L%build/third_party/%,$(LDFLAGS))
LDFLAGS := $(filter-out %/build/third_party/%lib%.a,$(LDFLAGS))
LDFLAGS := $(filter-out %build/third_party/%lib%.a,$(LDFLAGS))

# Add only install directory library paths for dynamic library linking
ifeq ($(CONFIG_OS_NAME), linux)
ifneq ($(wildcard $(INIPARSER_LIB_DIR)/libiniparser.a),)
LDFLAGS += -L$(INIPARSER_LIB_DIR)
LDFLAGS += -liniparser
endif
ifeq ($(CONFIG_THIRD_PARTY_CJSON), y)
ifneq ($(wildcard $(CJSON_LIB_DIR)/libcjson.a),)
LDFLAGS += -L$(CJSON_LIB_DIR)
LDFLAGS += -lcjson
endif
endif
endif

# Compilation options
CFLAGS += $(INCLUDE)
CFLAGS += -fPIC  # Enable position-independent code for shared library
ifeq ($(CONFIG_THIRD_PARTY_CJSON), y)
CFLAGS += -DCONFIG_THIRD_PARTY_CJSON
endif

## Build rules
.PHONY: all install clean

all: $(TARGET_STATIC_LIB) $(TARGET_DYNAMIC_LIB)

# Build static library
# Note: Static library includes only system/core object files.
# Third-party libraries (libiniparser.a, libcjson.a) will be linked by the final application.
$(TARGET_STATIC_LIB): $(OBJS)
	@echo "Building static library: $(TARGET_STATIC_LIB)"
	@mkdir -p $(BUILD_DIR)
	@echo "Objects to include: $(words $(OBJS)) files"
	@echo "Checking for cjson_extend.o..."
	@if echo "$(OBJS)" | grep -q "cjson_extend.o"; then \
		echo "  ✓ cjson_extend.o found in object list"; \
	else \
		echo "  ✗ cjson_extend.o NOT found in object list"; \
		echo "  Source files: $(filter config/cjson_extend.c,$(SOURCES))"; \
	fi
	$(AR) -rsv $(TARGET_STATIC_LIB) $(OBJS)
	@echo "Verifying cJSON_GetItemInt in library..."
	@if command -v nm >/dev/null 2>&1; then \
		if nm $(TARGET_STATIC_LIB) 2>/dev/null | grep -q "cJSON_GetItemInt"; then \
			echo "  ✓ cJSON_GetItemInt found in $(TARGET_STATIC_LIB)"; \
		else \
			echo "  ✗ cJSON_GetItemInt NOT found in $(TARGET_STATIC_LIB)"; \
			echo "  Note: This function requires CONFIG_THIRD_PARTY_CJSON to be defined during compilation"; \
		fi; \
	fi

# Build dynamic library (Linux only)
# Note: Dynamic library must link against third-party libraries at build time
$(TARGET_DYNAMIC_LIB): $(OBJS)
ifeq ($(CONFIG_OS_NAME), linux)
	@echo "Building dynamic library: $(TARGET_DYNAMIC_LIB)"
	@mkdir -p $(BUILD_DIR)
	$(CC) -shared -fPIC -o $(TARGET_DYNAMIC_LIB) $(OBJS) $(LDFLAGS)
else
	@echo "Dynamic library not supported on $(CONFIG_OS_NAME)"
endif

# Build object files - output to BUILD_DIR
# Note: $(CFLAGS) already includes $(INCLUDE), which contains third-party library header paths
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Install: copy library files and header files
install: $(TARGET_STATIC_LIB) $(TARGET_DYNAMIC_LIB)
	@echo "Installing system/core..."
	@mkdir -p $(INSTALL_DIR)/lib
	@mkdir -p $(INSTALL_DIR)/include
	@cp -f $(TARGET_STATIC_LIB) $(INSTALL_DIR)/lib/
ifeq ($(CONFIG_OS_NAME), linux)
	@cp -f $(TARGET_DYNAMIC_LIB) $(INSTALL_DIR)/lib/
endif
	@cp -rf $(MODULE_ROOT)/include/* $(INSTALL_DIR)/include/
	@rm -f $(INSTALL_DIR)/include/config.h
	@echo "Installed to $(INSTALL_DIR)"

clean:
	@echo "Cleaning system/core build files..."
	$(RM) -rf $(BUILD_DIR)
	# Clean any leftover files in source directory
	@find $(MODULE_ROOT) -name "*.o" -type f -delete 2>/dev/null || true
	@find $(MODULE_ROOT) -name "*.d" -type f -delete 2>/dev/null || true
	@find $(MODULE_ROOT) -name "*.a" -type f -delete 2>/dev/null || true
	@find $(MODULE_ROOT) -name "*.so" -type f -delete 2>/dev/null || true
