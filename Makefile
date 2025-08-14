CFLAGS = -g3 -Wall -Wextra -Wconversion -Wcast-qual -Wcast-align -g
CFLAGS += -Winline -Wfloat-equal -Wnested-externs
CFLAGS += -pedantic -std=gnu99 -Werror
CLFAGS += -D_GNU_SOURCE
CFLAGS += -std=gnu99

CC = gcc

PROMPT = -DPROMPT

SHELLS = 33sh 33noprompt

.PHONY = all clean

all: $(SHELLS)

33sh: sh.c jobs.c
	#TODO: compile your program, including the -DPROMPT macro
	$(CC) $(CFLAGS) $(PROMPT) -o 33sh sh.c jobs.c
33noprompt: sh.c jobs.c
	#TODO: compile your program without the prompt macro
	$(CC) $(CFLAGS) -o 33noprompt sh.c jobs.c

clean:
	#TODO: clean up any executable files that this Makefile has produced
	rm -f $(SHELLS)
