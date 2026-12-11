CC=gcc
CFLAGS=-c -Wall -g -pthread
LDFLAGS=-ljpeg -pthread

SOURCES=mandel.c jpegrw.c
OBJECTS=$(SOURCES:.c=.o)
EXECUTABLE=mandel

all: $(EXECUTABLE) mandelmovie

-include $(OBJECTS:.o=.d) mandelmovie.d

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

mandelmovie: mandelmovie.o
	$(CC) mandelmovie.o -o $@

.c.o:
	$(CC) $(CFLAGS) $< -o $@
	$(CC) -MM $< > $*.d

clean:
	rm -rf $(OBJECTS) mandelmovie.o $(EXECUTABLE) mandelmovie *.d