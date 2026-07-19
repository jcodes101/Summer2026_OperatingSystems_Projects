CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude
TARGET   = fs_shell
SRCS     = src/fs.cpp shell/fs_shell.cpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
