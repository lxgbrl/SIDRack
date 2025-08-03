SLUG = SIDRack
VERSION = 2.0.0

# Must point to your Rack SDK
RACK_DIR ?= /Users/Alex/Documents/PROJEKTE/Rack-SDK

# Compiler flags
FLAGS += -DUSING_VCV_RACK_2
CXXFLAGS += -std=c++11

# Source files
SOURCES += $(wildcard src/*.cpp)
SOURCES += plugin.cpp

# Resources to include in distribution
DISTRIBUTABLES += res

# Include the VCV Rack plugin makefile
include $(RACK_DIR)/plugin.mk