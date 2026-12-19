/* Automatically generated header! Do not edit! */

#ifndef CLIB_MESHCORE_PROTOS_H
#define CLIB_MESHCORE_PROTOS_H


/*
**	$VER: meshcore_protos.h 1.0 (19.12.2026)
**
**	C prototypes. For use with 32 bit integers only.
**
**	Copyright (C) 2026 Aidan Holmes
**	All Rights Reserved
*/

#ifndef  EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef  MESHCORE_LIBTYPES_H
#include <meshcore/libtypes.h>
#endif

APTR AllocateHandle(void);
VOID FreeHandle(APTR handle);
BOOL OpenSerial(APTR handle, char * deviceName, ULONG unit, ULONG baud);
BOOL CloseSerial(APTR handle);
BOOL Connected(APTR handle);
BOOL MuteEvent(APTR handle, ULONG event);
BOOL HearEvent(APTR handle, ULONG event);
ULONG GetEvents(APTR handle, LONG clear);
ULONG GetEventInfo(APTR handle, LONG event, struct EventInfo * info, LONG clear);
UWORD NewContactInfo(APTR handle, ULONG time, struct MeshContactInfo * info, ULONG contacts);
UWORD NewMessageInfo(APTR handle, LONG channelID, ULONG id, struct MeshMessageInfo * info,
	ULONG messages);
UWORD NextContactInfo(APTR handle, ULONG time, ULONG recno, struct MeshContactInfo * info,
	ULONG contacts);
UWORD NextMessageInfo(APTR handle, LONG channelID, ULONG id, ULONG recno,
	struct MeshMessageInfo * info, ULONG messages);
BYTE GetSignal(APTR handle);
struct MeshChannel* GetChannel(APTR handle, ULONG id);
UWORD GetContactInfo(APTR handle, ULONG recno, struct MeshContactInfo * info);
BOOL MessageToChannel(APTR handle, ULONG channelID, char * message);
UWORD GetMessageInfo(APTR handle, ULONG recno, ULONG channelid,
	struct MeshMessageInfo * info);
struct MeshcoreDevice* GetDeviceInfo(APTR handle);
struct MeshcoreRadio* GetRadioInfo(APTR handle);
struct MeshcoreConnectParam* GetSerialInfo(APTR handle);
BOOL SetRadioHashChannel(APTR handle, char * hashchan);
BOOL SetRadioChannel(APTR handle, char * name, UBYTE * pk);
BOOL DeleteRadioChannel(APTR handle, ULONG idx);
BOOL SendAdvert(APTR handle, LONG flood);
BOOL MessageToDirect(APTR handle, UBYTE * pkprefix, char * message);
BOOL ContactInRadio(APTR handle, UBYTE * pk);
BOOL GetContactInfoByPK(APTR handle, UBYTE * pk, struct MeshContactInfo * info);
BOOL AddContactToRadio(APTR handle, struct MeshContactInfo * info);
BOOL RemoveContactFromRadio(APTR handle, UBYTE * pk, LONG onlyFromRadio);
BOOL UpdateIdentity(APTR handle, char * name, LONG locationInAdvert, LONG lat, LONG lon);
BOOL SetRadioParams(APTR handle, ULONG freq, ULONG bw, ULONG sf, ULONG cr, LONG repeat,
	ULONG power);
BOOL UpdateContactConfig(APTR handle, LONG autoadd, ULONG bits, LONG maxhops);
struct MeshcoreAutoAdd* GetAutoAddConfig(APTR handle);
BOOL UpdateHashMode(APTR handle, ULONG hashsize);
BOOL SetFloodScope(APTR handle, char * name, UBYTE * key);
struct MeshcoreFloodScope* GetFloodScope(APTR handle);
UWORD PrevContactInfo(APTR handle, ULONG time, ULONG recno, struct MeshContactInfo * info,
	ULONG contacts);
UWORD PrevMessageInfo(APTR handle, LONG channelID, ULONG id, ULONG recno,
	struct MeshMessageInfo * info, ULONG messages);

#endif	/*  CLIB_MESHCORE_PROTOS_H  */
