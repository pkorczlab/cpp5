#!/bin/bash

g++ -std=c++20 -Wall -Wextra -Wshadow \
    -Wconversion -Wno-sign-conversion -Wfloat-equal \
    -D_GLIBCXX_DEBUG -fsanitize=address,undefined \
    -ggdb3 -DDEBUG -DLOCAL \
    *.cpp -o binder_example

