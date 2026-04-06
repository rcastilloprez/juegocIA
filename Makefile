CC = gcc
CFLAGS = -Wall -Wextra -O3 -std=c99 -ffast-math -D_DEFAULT_SOURCE
LDFLAGS = -lGL -lX11 -lm

all: dungeon_quest_gl

dungeon_quest_gl: main_gl.o gl_engine.o enemy_models.o
	$(CC) $(CFLAGS) -o dungeon_quest_gl main_gl.o gl_engine.o enemy_models.o $(LDFLAGS)

main_gl.o: main_gl.c gl_engine.h enemy_models.h
	$(CC) $(CFLAGS) -c main_gl.c

gl_engine.o: gl_engine.c gl_engine.h enemy_models.h
	$(CC) $(CFLAGS) -c gl_engine.c

enemy_models.o: enemy_models.c enemy_models.h gl_engine.h
	$(CC) $(CFLAGS) -c enemy_models.c

clean:
	rm -f *.o dungeon_quest_gl

run: dungeon_quest_gl
	./dungeon_quest_gl

.PHONY: all clean run
