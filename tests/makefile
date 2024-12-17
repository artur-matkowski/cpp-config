CC := g++ -std=c++11
CFLAGS := -g

# Automatically include all directories under ./src/ and additional directory
INC := ../src
INCLUDES := $(addprefix -I, $(INC))

# Find all .cpp files under ./src/ and additional directory
SRC := ../src/Config.cpp

DEPS= -lcpp-debug


# Your executable name
TARGET := test_config.out

all: 
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) main.cpp -o $(TARGET) $(DEPS) $(FLAGS)

clean:
	rm -f $(TARGET)
