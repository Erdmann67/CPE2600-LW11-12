CC=gcc
CFLAGS=-c -Wall -g
LDFLAGS=-ljpeg

SOURCES=mandel.c jpegrw.c
OBJECTS=$(SOURCES:.c=.o)
EXECUTABLE=mandel

all: $(EXECUTABLE) mandelmovie

# pull in dependency info
-include $(OBJECTS:.o=.d) mandelmovie.d

# build mandel
$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

# build mandelmovie
mandelmovie: mandelmovie.o
	$(CC) mandelmovie.o -o $@

# compile source files
.c.o:
	$(CC) $(CFLAGS) $< -o $@
	$(CC) -MM $< > $*.d

clean:
	rm -rf $(OBJECTS) mandelmovie.o $(EXECUTABLE) mandelmovie *.d