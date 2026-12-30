
# Use GNU make command syntax

APP =  arduino-sketch
OPT =  -std=c++17 -Wall -Wextra -static -static-libgcc -static-libstdc++

DBG =  -g        # Debug   build options
REL =  -O2       # Release build options

# Collect here source file dependencies

SRC =  main.cpp
INC =

# libpthread not required now, byt it is handy in other projects

LIB =  -lpthread

#-----------------------------------
# CodeBlocks tricks

Debug:        debug    # Force rebuild every time
Release:      all
cleanDebug:   clean
cleanRelease: clean

# Override Makefile's default compiler CXX definition (for plain command line usage).
# My Windows CodeBlock/MinGW compiler tool is extracted into non default (non PATH) directory location.
# If use CodeBlocks IDE build, you can omit (comment following CXX definition line).
#
# CXX := C:\pgm\CodeBlocks-25.03\MinGW\bin\g++.exe
#
# NOTE: This CXX trick is not yet tuned to work

#-----------------------------------

all: $(APP).exe

$(APP).exe:  $(SRC)  Makefile
	$(CXX) $(REL) $(OPT) $(INC) $(SRC) -o $(APP).exe $(LIB)

debug:
	$(CXX) $(DBG) $(OPT) $(INC) $(SRC) -o $(APP).exe $(LIB)

clean:
	del /Q /S *.exe *.o bin obj
