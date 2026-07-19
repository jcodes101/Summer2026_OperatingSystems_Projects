CXX      = g++
CXXFLAGS = -std=c++17 -Wall -pthread
TARGET   = processor
SRCS     = $(wildcard src/*.cpp)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
