#
# Native check of integer moire effect against its float reference
#

.PHONY: run clean

SKETCH_DIR ?= ../sketch/src
FASTLED_DIR ?= ../FastLED/src
OUTPUTFILE ?= ./moire_check

CXXFLAGS += \
	-O2 \
	-I$(SKETCH_DIR) \
	-I$(FASTLED_DIR) \
	-I../fl-headers \
	-D FASTLED_NO_MCU \
	-D ARDUINO \

SOURCES = \
	moire_check.cpp \
	moire_reference.cpp \
	$(SKETCH_DIR)/effects/moire.cpp \

$(OUTPUTFILE): $(SOURCES) $(SKETCH_DIR)/effects/moire.h
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

run: $(OUTPUTFILE)
	$(OUTPUTFILE) $(DUMP_DIR)

clean:
	rm -f $(OUTPUTFILE)
