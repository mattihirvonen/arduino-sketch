
PROJECT = arduino-sketch

all: Debug

Debug: $(PROJECT).exe

cleanDebug: clean

#-----------------------------------

$(PROJECT).exe:  main.cpp  Makefile
	$(CXX) --static main.cpp -o $(PROJECT).exe

clean:
	del *.exe
