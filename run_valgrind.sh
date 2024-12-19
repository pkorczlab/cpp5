#!/bin/bash

valgrind --error-exitcode=123 --leak-check=full --show-leak-kinds=all \
        --errors-for-leak-kinds=all --run-cxx-freeres=yes -q ./binder_example