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
TEST := test_config_asserts.out

.PHONY: all test run clean

all:
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) main.cpp -o $(TARGET) $(DEPS) $(FLAGS)

# No $(DEPS): Config.cpp includes no cpp-debug header, and a suite that cannot link on a
# fresh clone is not a suite.
test:
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) test_config.cpp -o $(TEST) $(FLAGS)

run: test
	./$(TEST)

clean:
	rm -f $(TARGET) $(TEST)
