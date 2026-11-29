CC = g++
CFLAGS = -std=c++23 -O3 -ffast-math -g -DNO_LINE_GLSL_DIRECTIVES -DX11 #-DGENERATE_NEW_MAP #-DPROGRESS_TIME #-DTRACK_SUN

LIBS = -lglfw -lGL -lpugixml -lm -ldl -pthread -Iglad/include

CPP_SOURCES = main.cpp src/graphics.cpp src/physics.cpp src/utils.cpp
C_SOURCES = glad/src/gl.c

OBJECTS = $(CPP_SOURCES:.cpp=.o) $(C_SOURCES:.c=.o)

all: program

program: $(OBJECTS)
	$(CC) $(OBJECTS) $(LIBS) -o program

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) program

