 # Product:     Amiga Meshcore library
 # File:        makefile.master
 # Description: meshcore package makefile template for SAS/C Release 
 #              and Debug builds. The is used to generate the actual
 #              build makefile.
 # Changes:     Initial version
 #
 # Copyright 2026 Aidan Holmes
 #
 # Licensed under the Apache License, Version 2.0 (the "License");
 # you may not use this file except in compliance with the License.
 # You may obtain a copy of the License at
 #
 #     http://www.apache.org/licenses/LICENSE-2.0
 #
 # Unless required by applicable law or agreed to in writing, software
 # distributed under the License is distributed on an "AS IS" BASIS,
 # WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 # See the License for the specific language governing permissions and
 # limitations under the License.
 
SRC = /Src
BIN = Bin
OBJ = Objs

BUILD = Release
AMINETNAME = MeshcoreLib
DEVICENAME = meshcore
LIBNAME = meshcore.lib

LIBDEVNAME = $(DEVICENAME).library

MINIDBLIB=///lib/miniDB
MINIDBLIBH=$(MINIDBLIB)/miniDB/Include
MINIDBLIBH2=$(MINIDBLIB)/miniDB/Include/C

EXTRA_H = IncludeDirectory=$(MINIDBLIBH) IncludeDirectory=$(MINIDBLIBH2) IncludeDirectory=/$(AMINETNAME)/Include IncludeDirectory=/$(AMINETNAME)/Include/C
DEFSTD = DEFINE=__NOLIBBASE__ DEFINE=AS_LIBRARY DEFINE=LIBDEVMAJOR=$(LIBDEVMAJOR) DEFINE=LIBDEVMINOR=$(LIBDEVMINOR) DEFINE=LIBDEVDATE=$(LIBDEVDATE) DEFINE=LIBDEVNAME=$(LIBDEVNAME)

OBJS = $(OBJ)/crypto.o $(OBJ)/sha256acc.o $(OBJ)/channel.o $(OBJ)/meshcore.o $(OBJ)/events.o $(OBJ)/radiocfg.o $(OBJ)/command.o $(OBJ)/queue.o $(OBJ)/serialise.o
LIBOBJS = $(OBJ)/timing.o $(OBJ)/libdev.o $(OBJ)/meshcorelib.o
OBJSTest = $(OBJ)/main.o
OBJSSerialTest = $(OBJ)/serialtest.o
OBJSCommsTest = $(OBJ)/commstest.o
OBJSTestLib = $(OBJ)/testlib.o $(OBJ)/timing.o

# Enable for non-debug and optimised code
SCOPTS = nocheckabort NOSTACKCHECK OPTIMIZE Optimizerinline OptimizerComplexity=30 OptimizerGlobal OptimizerDepth=6 OptimizerLoop OptimizerTime OptimizerSchedule OptimizerPeephole IGNORE=193 IncludeDirectory=//NDK3.2R4/Include_H
all: dirs $(BIN)/$(LIBNAME) $(BIN)/$(LIBDEVNAME) $(BIN)/CommsTest $(BIN)/Test $(BIN)/TestLib $(BIN)/SerialTest

dirs:
	- makedir $(BIN)
	- makedir $(OBJ)

clean:
	- delete $(OBJ)/\#?.o $(OBJ)/\#?.asm $(BIN)/\#?.lnk $(BIN)/\#?.info $(BIN)/\#?.map $(BIN)/\#?.gst $(BIN)/$(LIBNAME) $(BIN)/$(LIBDEVNAME) $(BIN)/Test $(BIN)/TestLib $(BIN)/SerialTest $(BIN)/CommsTest

lib: $(BIN)/$(LIBDEVNAME)
	copy $(BIN)/$(LIBDEVNAME) /$(AMINETNAME)/$(LIBDEVNAME)
	copy $(SRC)/meshlibtypes.h /$(AMINETNAME)/Include/meshcore/libtypes.h
	
$(BIN)/$(LIBDEVNAME): $(BIN)/$(LIBNAME) $(LIBOBJS)
	sc link to $@ $(LIBOBJS) library=$(BIN)/$(LIBNAME)
	
$(BIN)/Test: $(BIN)/$(LIBNAME) $(OBJSTest)
	sc link to $@ $(OBJSTest) library=$(BIN)/$(LIBNAME)
	
$(BIN)/TestLib: $(BIN)/$(LIBDEVNAME) $(OBJSTestLib)
	sc link to $@ $(OBJSTestLib)
	
$(BIN)/CommsTest: $(OBJSCommsTest)
	sc link to $@ $(OBJSCommsTest)

$(BIN)/SerialTest: $(BIN)/$(LIBNAME) $(OBJSSerialTest)
	sc link to $@ $(OBJSSerialTest) library=$(BIN)/$(LIBNAME)

$(BIN)/$(LIBNAME): $(OBJS)
	oml $(BIN)/$(LIBNAME) $(OBJS)
	
.c.o:
	sc $(SCOPTS) $(DEFSTD) $(EXTRA_H) $? ObjectName=$(OBJ)/ # DisAssemble=$(OBJ)/$>.asm

.asm.o:
	sc $? ObjectName=$(OBJ)/

$(OBJ)/main.o: $(SRC)/main.c 
$(OBJ)/meshcore.o: $(SRC)/meshcore.c 
$(OBJ)/queue.o: $(SRC)/queue.c 
$(OBJ)/timing.o: $(SRC)/timing.c
$(OBJ)/libdev.o: $(SRC)/libdev.c
$(OBJ)/meshcorelib.o: $(SRC)/meshcorelib.c
$(OBJ)/testlib.o: $(SRC)/testlib.c
$(OBJ)/serialise.o: $(SRC)/serialise.c
$(OBJ)/serialtest.o: $(SRC)/serialtest.c
$(OBJ)/command.o: $(SRC)/command.c
$(OBJ)/events.o: $(SRC)/events.c
$(OBJ)/radiocfg.o: $(SRC)/radiocfg.c
$(OBJ)/channel.o: $(SRC)/channel.c
$(OBJ)/commstest.o: $(SRC)/commstest.c
$(OBJ)/crypto.o: $(SRC)/crypto.c
$(OBJ)/sha256acc.o: $(SRC)/sha256acc.asm