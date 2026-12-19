 /*
 * Product:     Amiga Meshcore library
 * File:        libdev.h
 * Description: Library creation code for meshcore.library
 * Changes:     v1.0 code for Amiga OS 3
 *              v1.1 Flood Scope and Hash Mode additional functions
 *
 *
 * Copyright 2026 Aidan Holmes
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */ 

#ifndef __H_LIBDEV_
#define __H_LIBDEV_
#include <exec/types.h>
#include <exec/resident.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <exec/semaphores.h>
#include <exec/devices.h>
#include <devices/serial.h>
#include "meshcore.h"
#include "compatibility.h"

#ifndef LIBDEVNAME
#define LIBDEVNAME none.device
#endif

#ifndef LIBDEVMAJOR
#define LIBDEVMAJOR 1
#endif

#ifndef LIBDEVMINOR
#define LIBDEVMINOR 0
#endif

#ifndef LIBDEVDATE
#define LIBDEVDATE "1.1.2024"
#endif

#ifndef LIBDEV_VALIDATE_EXEC
#define LIBDEV_VALIDATE_EXEC 36
#endif

struct LibDevBase;

#include "meshlibtypes.h"

__SAVE_DS__ APTR __ASM__ AllocateHandle (__REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ VOID __ASM__ FreeHandle (__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ OpenSerial(__REG__(a3, APTR) handle, __REG__(a0, char*) deviceName, __REG__(d0, ULONG) unit, __REG__(d1, ULONG) baud, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ CloseSerial(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ Connected(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ MuteEvent(__REG__(a3, APTR) handle, __REG__(d0, ULONG) event, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ HearEvent(__REG__(a3, APTR) handle, __REG__(d0, BYTE) event, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ ULONG __ASM__ GetEvents(__REG__(a3, APTR) handle, __REG__(d0, BOOL) clear, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ ULONG __ASM__ GetEventInfo(__REG__(a3, APTR) handle, __REG__(d0, BYTE) event, __REG__(a1, struct EventInfo*) info, __REG__(d1, BOOL) clear, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ NewContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(a1, struct MeshContactInfo*) info, __REG__(d1, UWORD) contacts, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ NewMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d2, UWORD) messages, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ NextContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(d1, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(d2, UWORD) contacts, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ NextMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(d2, ULONG) recno, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d3, UWORD) messages, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BYTE __ASM__ GetSignal(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshChannel* __ASM__ GetChannel(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) id, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ GetContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ MessageToChannel(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) channelID, __REG__(a1, char*) message, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ GetMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) recno, __REG__(d1, ULONG) channelid, __REG__(a1, struct MeshMessageInfo*) info, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshcoreDevice* __ASM__ GetDeviceInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshcoreRadio* __ASM__ GetRadioInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshcoreConnectParam* __ASM__ GetSerialInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SetRadioHashChannel(__REG__(a3, APTR) handle, __REG__(a1, char*) hashchan, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SetRadioChannel(__REG__(a3, APTR) handle, __REG__(a1, char*) name, __REG__(a2, UBYTE*) pk, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ DeleteRadioChannel(__REG__(a3, APTR) handle, __REG__(d1, UBYTE) idx, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SendAdvert(__REG__(a3, APTR) handle, __REG__(d1, BOOL) flood, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ MessageToDirect(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pkprefix, __REG__(a1, char*) message, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ ContactInRadio(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pk, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ GetContactInfoByPK(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pk, __REG__(a1, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ AddContactToRadio(__REG__(a3, APTR) handle, __REG__(a0, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ RemoveContactFromRadio(__REG__(a3, APTR) handle, __REG__(a0, char*) pk, __REG__(d0, BOOL) onlyFromRadio, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ UpdateIdentity(__REG__(a3, APTR) handle, __REG__(a0, char*) name, __REG__(d1, BOOL) locationInAdvert, __REG__(d2, LONG) lat, __REG__(d3, LONG) lon, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SetRadioParams(__REG__(a3, APTR) handle, __REG__(d0, ULONG) freq, __REG__(d1, ULONG) bw, __REG__(d2, UBYTE) sf, __REG__(d3, UBYTE) cr, __REG__(d4, BOOL) repeat, __REG__(d5, UBYTE) power, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ UpdateContactConfig(__REG__(a3, APTR) handle, __REG__(d0, BOOL) autoadd, __REG__(d1, UBYTE) configBits, __REG__(d2, BYTE) maxhops, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshcoreAutoAdd* __ASM__ GetAutoAddConfig(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ UpdateHashMode(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) hashsize, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ BOOL __ASM__ SetFloodScope(__REG__(a3, APTR) handle, __REG__(a0, char*) name, __REG__(a1, UBYTE*) key, __REG__(d2, BYTE) maxhops, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ struct MeshcoreFloodScope* __ASM__ GetFloodScope(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ PrevContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(d1, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(d2, UWORD) contacts, __REG__(a6, struct LibDevBase *)base);
__SAVE_DS__ UWORD __ASM__ PrevMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(d2, ULONG) recno, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d3, UWORD) messages, __REG__(a6, struct LibDevBase *)base);

/* Customise base according to requirements */
struct LibDevBase
{
	struct Device device;
	APTR seg_list;
	struct ExecBase *sys_base;
	struct Process *drvProc;
	struct Library *dosbase;
	struct MsgPort *drvPort;
	struct IORequest *timer ;
	struct SignalSemaphore sem;
	ULONG idle_sec;
	ULONG idle_microsec;
	BYTE sigTerm;
	UBYTE *buffer;
	
	struct IOExtSer *serior;
	struct IOExtSer *ser_write_ior;
	struct MsgPort *serport ;
	ULONG next_read_length;
	UWORD status_bits;
	ULONG baud;
	ULONG drvbuffsize;
	UBYTE stopbits;
	UBYTE writelen;
	UBYTE readlen;
	BOOL initialised;
	BOOL iorUsed;
	BYTE lastSerialError;
	char deviceName[108];
	ULONG unitID;
	ULONG serialBaud;
	
	struct SignalSemaphore libsem;
	struct Meshcore *mesh;
	struct List usrHandles;
	struct IOStdReq *dbContactReq;
	struct IOStdReq *dbMessageReq;
};

#endif