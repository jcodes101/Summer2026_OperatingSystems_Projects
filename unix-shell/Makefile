CXX      = g++
CXXFLAGS = -std=c++17 -Wall
TARGET   = mysh
SRCS     = $(wildcard src/*.cpp)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
