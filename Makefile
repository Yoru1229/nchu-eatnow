CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
SOURCES = $(wildcard *.cpp)

eatnow: $(SOURCES) $(wildcard *.h)
	$(CXX) $(CXXFLAGS) -o $@ $(SOURCES)

test: eatnow
	./eatnow --test

clean:
	rm -f eatnow eatnow.exe
