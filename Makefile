# Makefile for SMMarble (Sookmyung Marble)
#
#   make        : build the game
#   make run    : build and run the game
#   make clean  : remove object files and the executable

CC      = gcc
CFLAGS  = -Wall -g
OBJS    = main.o smm_object.o smm_database.o

ifeq ($(OS),Windows_NT)
    TARGET = SMMarble.exe
    RM     = del /Q /F
    RUN    = $(TARGET)
else
    TARGET = SMMarble
    RM     = rm -f
    RUN    = ./$(TARGET)
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

main.o: main.c smm_common.h smm_object.h smm_database.h
	$(CC) $(CFLAGS) -c main.c

smm_object.o: smm_object.c smm_common.h smm_object.h
	$(CC) $(CFLAGS) -c smm_object.c

smm_database.o: smm_database.c smm_common.h smm_database.h
	$(CC) $(CFLAGS) -c smm_database.c

run: $(TARGET)
	$(RUN)

clean:
	$(RM) $(OBJS) $(TARGET)

.PHONY: all run clean
