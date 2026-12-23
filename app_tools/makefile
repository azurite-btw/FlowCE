APP_TOOLS_DIR := $(realpath $(dir $(lastword $(MAKEFILE_LIST))))

INIT_LOC = 0
OUTPUT_MAP = NO

DEPS := $(APP_TOOLS_DIR)/makefile $(DEPS)

include $(shell cedev-config --makefile)
