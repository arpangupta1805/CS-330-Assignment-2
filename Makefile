CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -Isrc

TARGET = 24110051


SRCS = src/main.cpp \
       src/shell.cpp \
       src/builtins.cpp \
       src/executor.cpp \
       src/parser.cpp \
       src/completion.cpp

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)
