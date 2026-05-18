main: main.cpp http.cpp http.h
	g++ -std=c++20 main.cpp http.h http.cpp -o main

run: main
	./main
