# Makefile - TrabFinal (OpenCV + Qt6)
# Uso:
#   make        -> compila (só recompila o que mudou)
#   make run    -> compila e executa
#   make clean  -> apaga os arquivos gerados
#
# Qualquer .cpp novo na pasta é incluído automaticamente,
# e mudanças em .h/.hpp também disparam recompilação.

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -I. -Icalculo -Iselecao -Icena -Iinterface $(shell pkg-config --cflags opencv4 Qt6Widgets)
LDLIBS   := $(shell pkg-config --libs opencv4 Qt6Widgets)

TARGET := trabfinal.exe
BUILD  := build

# .cpp da raiz + .cpp de cada subpasta (calculo/, selecao/, ...)
SRCS := $(wildcard *.cpp) $(filter-out $(BUILD)/%,$(wildcard */*.cpp))
OBJS := $(SRCS:%.cpp=$(BUILD)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDLIBS)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD) $(TARGET)

-include $(DEPS)
