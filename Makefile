APP := SnapBack.exe
CXX ?= g++
WINDRES ?= windres
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
LDFLAGS ?= -mwindows
SOURCES := main.cpp config.cpp
OBJECTS := $(SOURCES:.cpp=.o)
RESOURCE := SnapBack.res

.PHONY: all clean run

all: $(APP)

$(APP): $(OBJECTS) $(RESOURCE)
	$(CXX) $(OBJECTS) $(RESOURCE) -o $@ $(LDFLAGS)

%.o: %.cpp includes.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(RESOURCE): SnapBack.rc SnapBack.ico
	$(WINDRES) SnapBack.rc -O coff -o $@

run: $(APP)
	./$(APP)

clean:
	$(RM) $(OBJECTS) $(RESOURCE) $(APP)
