CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread -O2

LIB_NAME = liblogger.so
APP_NAME = app

HEADERS = Logger.h SafeQueue.h

.PHONY: all lib app clean test

all: lib app

lib: $(LIB_NAME)

$(LIB_NAME): Logger.cpp Logger.h
	$(CXX) $(CXXFLAGS) -fPIC -shared Logger.cpp -o $(LIB_NAME)

app: main.cpp $(HEADERS) $(LIB_NAME)
	$(CXX) $(CXXFLAGS) main.cpp -L. -llogger -Wl,-rpath,. -o $(APP_NAME)

test: all
	@echo "--- Запуск тестирования приложения ---"
	./$(APP_NAME) test_log.txt WARNING

clean:
	rm -f $(LIB_NAME) $(APP_NAME) test_log.txt