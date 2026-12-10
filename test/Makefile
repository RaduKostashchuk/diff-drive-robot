# test/Makefile
CC = gcc

LDLIBS  = -lm

# 🔹 Определите корень Unity (папка, куда вы скопировали репозиторий Unity)
UNITY_DIR = Unity

# 🔹 Добавьте путь к заголовкам Fixture и базовым заголовкам Unity
CFLAGS = -I../Core/Inc \
         -I$(UNITY_DIR)/src \
         -I$(UNITY_DIR)/extras/fixture/src \
         -I$(UNITY_DIR)/extras/memory/src \
         -Wall -Wextra -g

# 🔹 Добавьте unity_fixture.c в список исходников Unity
UNITY_SRC = $(UNITY_DIR)/src/unity.c \
            $(UNITY_DIR)/extras/fixture/src/unity_fixture.c \
            $(UNITY_DIR)/extras/memory/src/unity_memory.c

# Заголовочные файлы (для зависимостей, если нужно)
UNITY_HDR = $(UNITY_DIR)/src/unity.h \
            $(UNITY_DIR)/src/unity_internals.h \
            $(UNITY_DIR)/extras/fixture/src/unity_fixture.h \
            $(UNITY_DIR)/extras/memory/src/unity_memory.h

# Список тестовых файлов
TEST_SRCS = main_test.c test_reader.c test_parser.c test_format.c test_estimator.c test_vel_controller.c test_pos_controller.c \
	test_kinematic.c test_odometry.c

# Исходники тестируемых модулей (только не зависящие от HAL)
APP_SRCS = ../Core/Src/reader.c ../Core/Src/parser.c ../Core/Src/format.c ../Core/Src/estimator.c ../Core/Src/vel_controller.c \
	../Core/Src/pos_controller.c ../Core/Src/kinematic.c ../Core/Src/odometry.c

MOCK_SRCS = mocks/critical_mock.c

# 🔹 Объединяем все исходники: тесты, приложение, Unity (включая fixture)
SRCS = $(TEST_SRCS) $(APP_SRCS) $(UNITY_SRC) $(MOCK_SRCS)
OBJS = $(SRCS:.c=.o)
TARGET = test_runner

all: clean test

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
		./$(TARGET)

ifeq ($(OS),Windows_NT)
clean:
	-del /Q /F *.o $(TARGET) 2>nul
	-del /Q /F $(subst /,\,$(UNITY_DIR))\src\*.o 2>nul
	-del /Q /F $(subst /,\,$(UNITY_DIR))\extras\fixture\src\*.o 2>nul
	-del /Q /F $(subst /,\,$(UNITY_DIR))\extras\memory\src\*.o 2>nul
else
clean:
	-rm -f *.o $(TARGET)
	-rm -f $(UNITY_DIR)/src/*.o
	-rm -f $(UNITY_DIR)/extras/fixture/src/*.o
	-rm -f $(UNITY_DIR)/extras/memory/src/*.o
endif