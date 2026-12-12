CXX      = g++
CXXFLAGS = -std=c++17 -g -Wall -Wextra
SRCS     = main.cpp console.cpp diary.cpp game_time.cpp globals.cpp \
           inventory.cpp items.cpp parser.cpp adventure.cpp map.cpp
OBJS     = $(SRCS:.cpp=.o)
TARGET   = farmgame

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean