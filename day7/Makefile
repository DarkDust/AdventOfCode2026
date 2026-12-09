include ../Makefile.defines

Z3_LIB = /opt/homebrew/lib
Z3_INC = /opt/homebrew/include

TARGET := $(notdir $(CURDIR))
SOURCES := $(wildcard *.cpp)

.PHONY: all
all: $(TARGET)

$(TARGET): $(SOURCES) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -I$(Z3_INC) $(LDFLAGS) -L$(Z3_LIB) -o $@ $(SOURCES) $(LDLIBS) -lz3
