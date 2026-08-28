#!/bin/bash

# g++ -std=c++17 -O2 -pthread 2205131.cpp -o 2205131.out && ./2205131.out input.txt
orb -m ubuntu bash -c 'g++ -std=c++17 -O2 -pthread 2205131.cpp -o 2205131.out && ./2205131.out input.txt'