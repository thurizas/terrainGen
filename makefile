CC=g++
CCFLAGS=--std=c++20 -pedantic -Wall -fopenmp
CCINCS=-I/opt/libs/SFML/sfml-3.1.0/include -I./thirdParty/glad/include/glad

LK=g++
LKFLAGS=-Wl,-rpath=/opt/libs/SFML/sfml-3.1.0/lib -fopenmp
LIBS=-L/opt/libs/SFML/sfml-3.1.0/lib -lsfml-graphics -lsfml-system -lsfml-window -lGL

OBJS= console.o dxfExporter.o equalEarthProj.o grid.o icosaTess.o icosahedralProj.o logger.o \
      main.o noise.o rectTess.o tectonics.o utility.o Mollweide.o glad.o

PROJ=terrainSim

$(PROJ) : $(OBJS)
	$(LK) $(LKFLAGS) $(OBJS) $(LIBS) -o $(PROJ)

all : clean $(PROJ)

Mollweide.o : Mollweide.cpp Mollweide.h projection.h
	$(CC) -c $(CCFLAGS) $(CCINCS) Mollweide.cpp -o Mollweide.o

console.o : console.cpp console.h
	$(CC) -c $(CCFLAGS) $(CCINCS) console.cpp -o console.o

dxfExporter.o : dxfExporter.cpp dxfExporter.h
	$(CC) -c $(CCFLAGS) $(CCINCS) dxfExporter.cpp -o dxfExporter.o

equalEarthProj.o : equalEarthProj.cpp equalEarthProj.h projection.h
	$(CC) -c $(CCFLAGS) $(CCINCS) equalEarthProj.cpp -o equalEarthProj.o

grid.o : grid.cpp grid.h
	$(CC) -c $(CCFLAGS) $(CCINCS) grid.cpp -o grid.o

icosaTess.o : icosaTess.cpp icosaTess.h tessellation.h
	$(CC) -c $(CCFLAGS) $(CCINCS) icosaTess.cpp -o icosaTess.o

icosahedralProj.o : icosahedralProj.cpp icosahedralProj.h projection.h
	$(CC) -c $(CCFLAGS) $(CCINCS) icosahedralProj.cpp -o icosahedralProj.o

logger.o : logger.cpp logger.h
	$(CC) -c $(CCFLAGS) $(CCINCS) logger.cpp -o logger.o

main.o : main.cpp
	$(CC) -c $(CCFLAGS) $(CCINCS) main.cpp -o main.o

noise.o : noise.cpp noise.h
	$(CC) -c $(CCFLAGS) $(CCINCS) noise.cpp -o noise.o

rectTess.o : rectTess.cpp rectTess.h tessellation.h
	$(CC) -c $(CCFLAGS) $(CCINCS) rectTess.cpp -o rectTess.o

tectonics.o : tectonics.cpp tectonics.h
	$(CC) -c $(CCFLAGS) $(CCINCS) tectonics.cpp -o tectonics.o

utility.o : utility.cpp utility.h
	$(CC) -c $(CCFLAGS) $(CCINCS) utility.cpp -o utility.o

glad.o : ./thirdParty/glad/src/glad.c
	$(CC) -c $(CCFLAGS) $(CCINCS) ./thirdParty/glad/src/glad.c -o glad.o

clean:
	rm -f *.*~ *.o $(PROJ)