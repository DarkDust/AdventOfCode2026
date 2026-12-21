include ../Makefile.defines

TARGET := $(notdir $(CURDIR))
SOURCES := $(wildcard *.cpp)

.PHONY: all
all: $(TARGET)

$(TARGET): $(SOURCES) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)
