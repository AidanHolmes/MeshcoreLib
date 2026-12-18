#ifndef _INLINE_MESHCORE_H
#define _INLINE_MESHCORE_H

#ifndef CLIB_MESHCORE_PROTOS_H
#define CLIB_MESHCORE_PROTOS_H
#endif

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif

#ifndef  EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef  MESHCORE_LIBTYPES_H
#include <meshcore/libtypes.h>
#endif

#ifndef MESHCORE_BASE_NAME
#define MESHCORE_BASE_NAME MeshcoreBase
#endif

#define AllocateHandle() \
	LP0(0x1e, APTR, AllocateHandle, \
	, MESHCORE_BASE_NAME)

#define FreeHandle(handle) \
	LP1NR(0x24, FreeHandle, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define OpenSerial(handle, deviceName, unit, baud) \
	LP4(0x2a, BOOL, OpenSerial, APTR, handle, a3, char *, deviceName, a0, ULONG, unit, d0, ULONG, baud, d1, \
	, MESHCORE_BASE_NAME)

#define CloseSerial(handle) \
	LP1(0x30, BOOL, CloseSerial, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define Connected(handle) \
	LP1(0x36, BOOL, Connected, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define MuteEvent(handle, event) \
	LP2(0x3c, BOOL, MuteEvent, APTR, handle, a3, ULONG, event, d0, \
	, MESHCORE_BASE_NAME)

#define HearEvent(handle, event) \
	LP2(0x42, BOOL, HearEvent, APTR, handle, a3, ULONG, event, d0, \
	, MESHCORE_BASE_NAME)

#define GetEvents(handle, clear) \
	LP2(0x48, ULONG, GetEvents, APTR, handle, a3, LONG, clear, d0, \
	, MESHCORE_BASE_NAME)

#define GetEventInfo(handle, event, info, clear) \
	LP4(0x4e, ULONG, GetEventInfo, APTR, handle, a3, LONG, event, d0, struct EventInfo *, info, a1, LONG, clear, d1, \
	, MESHCORE_BASE_NAME)

#define NewContactInfo(handle, time, info, contacts) \
	LP4(0x54, UWORD, NewContactInfo, APTR, handle, a3, ULONG, time, d0, struct MeshContactInfo *, info, a1, ULONG, contacts, d1, \
	, MESHCORE_BASE_NAME)

#define NewMessageInfo(handle, channelID, id, info, messages) \
	LP5(0x5a, UWORD, NewMessageInfo, APTR, handle, a3, LONG, channelID, d0, ULONG, id, d1, struct MeshMessageInfo *, info, a1, ULONG, messages, d2, \
	, MESHCORE_BASE_NAME)

#define NextContactInfo(handle, time, recno, info, contacts) \
	LP5(0x60, UWORD, NextContactInfo, APTR, handle, a3, ULONG, time, d0, ULONG, recno, d1, struct MeshContactInfo *, info, a1, ULONG, contacts, d2, \
	, MESHCORE_BASE_NAME)

#define NextMessageInfo(handle, channelID, id, recno, info, messages) \
	LP6(0x66, UWORD, NextMessageInfo, APTR, handle, a3, LONG, channelID, d0, ULONG, id, d1, ULONG, recno, d2, struct MeshMessageInfo *, info, a1, ULONG, messages, d3, \
	, MESHCORE_BASE_NAME)

#define GetSignal(handle) \
	LP1(0x6c, BYTE, GetSignal, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define GetChannel(handle, id) \
	LP2(0x72, struct MeshChannel*, GetChannel, APTR, handle, a3, ULONG, id, d0, \
	, MESHCORE_BASE_NAME)

#define GetContactInfo(handle, recno, info) \
	LP3(0x78, UWORD, GetContactInfo, APTR, handle, a3, ULONG, recno, d0, struct MeshContactInfo *, info, a1, \
	, MESHCORE_BASE_NAME)

#define MessageToChannel(handle, channelID, message) \
	LP3(0x7e, BOOL, MessageToChannel, APTR, handle, a3, ULONG, channelID, d0, char *, message, a1, \
	, MESHCORE_BASE_NAME)

#define GetMessageInfo(handle, recno, channelid, info) \
	LP4(0x84, UWORD, GetMessageInfo, APTR, handle, a3, ULONG, recno, d0, ULONG, channelid, d1, struct MeshMessageInfo *, info, a1, \
	, MESHCORE_BASE_NAME)

#define GetDeviceInfo(handle) \
	LP1(0x8a, struct MeshcoreDevice*, GetDeviceInfo, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define GetRadioInfo(handle) \
	LP1(0x90, struct MeshcoreRadio*, GetRadioInfo, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define GetSerialInfo(handle) \
	LP1(0x96, struct MeshcoreConnectParam*, GetSerialInfo, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define SetRadioHashChannel(handle, hashchan) \
	LP2(0x9c, BOOL, SetRadioHashChannel, APTR, handle, a3, char *, hashchan, a1, \
	, MESHCORE_BASE_NAME)

#define SetRadioChannel(handle, name, pk) \
	LP3(0xa2, BOOL, SetRadioChannel, APTR, handle, a3, char *, name, a1, UBYTE *, pk, a2, \
	, MESHCORE_BASE_NAME)

#define DeleteRadioChannel(handle, idx) \
	LP2(0xa8, BOOL, DeleteRadioChannel, APTR, handle, a3, ULONG, idx, d1, \
	, MESHCORE_BASE_NAME)

#define SendAdvert(handle, flood) \
	LP2(0xae, BOOL, SendAdvert, APTR, handle, a3, LONG, flood, d1, \
	, MESHCORE_BASE_NAME)

#define MessageToDirect(handle, pkprefix, message) \
	LP3(0xb4, BOOL, MessageToDirect, APTR, handle, a3, UBYTE *, pkprefix, a0, char *, message, a1, \
	, MESHCORE_BASE_NAME)

#define ContactInRadio(handle, pk) \
	LP2(0xba, BOOL, ContactInRadio, APTR, handle, a3, UBYTE *, pk, a0, \
	, MESHCORE_BASE_NAME)

#define GetContactInfoByPK(handle, pk, info) \
	LP3(0xc0, BOOL, GetContactInfoByPK, APTR, handle, a3, UBYTE *, pk, a0, struct MeshContactInfo *, info, a1, \
	, MESHCORE_BASE_NAME)

#define AddContactToRadio(handle, info) \
	LP2(0xc6, BOOL, AddContactToRadio, APTR, handle, a3, struct MeshContactInfo *, info, a0, \
	, MESHCORE_BASE_NAME)

#define RemoveContactFromRadio(handle, pk, onlyFromRadio) \
	LP3(0xcc, BOOL, RemoveContactFromRadio, APTR, handle, a3, UBYTE *, pk, a0, LONG, onlyFromRadio, d0, \
	, MESHCORE_BASE_NAME)

#define UpdateIdentity(handle, name, locationInAdvert, lat, lon) \
	LP5(0xd2, BOOL, UpdateIdentity, APTR, handle, a3, char *, name, a0, LONG, locationInAdvert, d1, LONG, lat, d2, LONG, lon, d3, \
	, MESHCORE_BASE_NAME)

#define SetRadioParams(handle, freq, bw, sf, cr, repeat, power) \
	LP7(0xd8, BOOL, SetRadioParams, APTR, handle, a3, ULONG, freq, d0, ULONG, bw, d1, ULONG, sf, d2, ULONG, cr, d3, LONG, repeat, d4, ULONG, power, d5, \
	, MESHCORE_BASE_NAME)

#define UpdateContactConfig(handle, autoadd, bits, maxhops) \
	LP4(0xde, BOOL, UpdateContactConfig, APTR, handle, a3, LONG, autoadd, d0, ULONG, bits, d1, LONG, maxhops, d2, \
	, MESHCORE_BASE_NAME)

#define GetAutoAddConfig(handle) \
	LP1(0xe4, struct MeshcoreAutoAdd*, GetAutoAddConfig, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#define UpdateHashMode(handle, hashsize) \
	LP2(0xea, BOOL, UpdateHashMode, APTR, handle, a3, ULONG, hashsize, d0, \
	, MESHCORE_BASE_NAME)

#define SetFloodScope(handle, name, key) \
	LP3(0xf0, BOOL, SetFloodScope, APTR, handle, a3, char *, name, a0, UBYTE *, key, a1, \
	, MESHCORE_BASE_NAME)

#define GetFloodScope(handle) \
	LP1(0xf6, struct MeshcoreFloodScope*, GetFloodScope, APTR, handle, a3, \
	, MESHCORE_BASE_NAME)

#endif /*  _INLINE_MESHCORE_H  */
