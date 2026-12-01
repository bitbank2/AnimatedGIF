CXX=c++
LIBS=-lAnimatedGIF
CXXFLAGS= -D__LINUX__ -Wall

all: perf_test

perf_test: main.o
	${CXX} main.o $(LIBS) -o perf_test

main: main.cpp
	${CXX} ${CXXFLAGS} main.cpp

clean:
	rm -f main *.o perf_test
