CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude
TARGET   = test_client
SRCS     = src/allocator.cpp tests/test_client.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
