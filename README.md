# Meshcore library
Library to connect to companion USB/serial radios to an Amiga 3.x system.
Amiga systems with a Poseidon USB stack can associate their companion radio with cdcacm.class to provide a serial interface to
the Amiga OS. Poseidon exposes the serial interface as a **usbmodem.device**.

## Supported devices
Any USB device should in theory work when connected to an Amiga with a USB controller and
the Poseidon USB stack.  
Tested devices:
- Seed studio Xiao nRF52840 connected directly to Rapidroad USB controller
- Waveshare SX1262 Rpi 2040 connected via MAX3232 using custom firmware

## Shared library
The shared library should be installed into the **LIBS:** directory.
This library waits for an application to open the library, specify a serial device and unit to use as a source for Meshcore data. 
As with all libraries, this will continue to be in memory until all applications have closed the library and it is flushed by the OS.
You can force a flush (assuming no applications have the library open) with a shell command: 
> avail flush

The shared library allows many applications to access the Meshcore radio at once without needing to juggle access to the serial device.

Prototypes for the library exist in the **MeshcoreLib/Includes** directory. The library also requires inclusion of **MeshcoreLib/Includes/meshcore/libtypes.h**.

## Building
All files are written for SAS/C and VBCC compilers. 
The root directory has a standard makefile which generates the required debug and release makefiles in the directories
```
/meshcore/Release
/meshcore/Debug
```

Building Debug and Release targets gives you a meshcore.library.

### SAS/C 6.5
Simple usage from root directory to build everything:
```
smake
```

Valid build targets are:
```
smake all
smake clean
smake Release/makefile
smake Debug/makefile
```

The **all** build will invoke the build for Debug and Release targets.
The **makefile** builds will only create the makefiles in Release or Debug target directories and not invoke a build

### VBCC
You will need the standard Linux make build tool. 
Simple usage to build everything:
> make -f makefile.vbcc

Valid build targets are:
```
make -f makefile.vbcc all
make -f makefile.vbcc clean
make -f makefile.vbcc Release/makefile
make -f makefile.vbcc Debug/makefile
```
The **all** build will invoke the build for Debug and Release targets.
The **makefile** builds will only create the makefiles in Release or Debug target directories and not invoke a build