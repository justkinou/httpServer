main: main.cpp http.cpp http.h
	g++ -std=c++20 main.cpp http.h http.cpp -o main

debug: main.cpp http.cpp http.h
	g++ -std=c++20 -g main.cpp http.h http.cpp -o main-debug

run: main
	./main
