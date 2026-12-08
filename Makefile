CC = gcc
CFLAGS = -Wall -Wextra -g -pthread

LDFLAGS = -pthread
GUI_LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

TARGET = elevator
SRC = elevator.c

GUI_TARGET = elevator_gui
GUI_SRC = elevator_gui.c

all: $(TARGET) $(GUI_TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

$(GUI_TARGET): $(GUI_SRC)
	$(CC) $(CFLAGS) $(GUI_SRC) -o $(GUI_TARGET) $(GUI_LDFLAGS)

clean:
	rm -f $(TARGET) $(GUI_TARGET)

.PHONY: all clean
