CC = gcc
TARGET = app
SRC = main.c

RAYLIB_PATH = C:/raylib/raylib

CFLAGS = -Wall -std=c11 -I. -I$(RAYLIB_PATH)/src
LDFLAGS = -L$(RAYLIB_PATH)/src -lraylib -lopengl32 -lgdi32 -lwinmm

all:
	$(CC) $(SRC) -o $(TARGET).exe $(CFLAGS) $(LDFLAGS)

clean:
	del /Q $(TARGET).exe