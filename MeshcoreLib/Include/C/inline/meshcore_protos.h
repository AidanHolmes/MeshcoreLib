#ifndef _VBCCINLINE_MESHCORE_H
#define _VBCCINLINE_MESHCORE_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

APTR __AllocateHandle(__reg("a6") struct Library *)="\tjsr\t-30(a6)";
#define AllocateHandle() __AllocateHandle(MeshcoreBase)

VOID __FreeHandle(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-36(a6)";
#define FreeHandle(handle) __FreeHandle(MeshcoreBase, (handle))

BOOL __OpenSerial(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") char * deviceName, __reg("d0") ULONG unit, __reg("d1") ULONG baud)="\tjsr\t-42(a6)";
#define OpenSerial(handle, deviceName, unit, baud) __OpenSerial(MeshcoreBase, (handle), (deviceName), (unit), (baud))

BOOL __CloseSerial(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-48(a6)";
#define CloseSerial(handle) __CloseSerial(MeshcoreBase, (handle))

BOOL __Connected(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-54(a6)";
#define Connected(handle) __Connected(MeshcoreBase, (handle))

BOOL __MuteEvent(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG event)="\tjsr\t-60(a6)";
#define MuteEvent(handle, event) __MuteEvent(MeshcoreBase, (handle), (event))

BOOL __HearEvent(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG event)="\tjsr\t-66(a6)";
#define HearEvent(handle, event) __HearEvent(MeshcoreBase, (handle), (event))

ULONG __GetEvents(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") LONG clear)="\tjsr\t-72(a6)";
#define GetEvents(handle, clear) __GetEvents(MeshcoreBase, (handle), (clear))

ULONG __GetEventInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") LONG event, __reg("a1") struct EventInfo * info, __reg("d1") LONG clear)="\tjsr\t-78(a6)";
#define GetEventInfo(handle, event, info, clear) __GetEventInfo(MeshcoreBase, (handle), (event), (info), (clear))

UWORD __NewContactInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG time, __reg("a1") struct MeshContactInfo * info, __reg("d1") ULONG contacts)="\tjsr\t-84(a6)";
#define NewContactInfo(handle, time, info, contacts) __NewContactInfo(MeshcoreBase, (handle), (time), (info), (contacts))

UWORD __NewMessageInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") LONG channelID, __reg("d1") ULONG id, __reg("a1") struct MeshMessageInfo * info, __reg("d2") ULONG messages)="\tjsr\t-90(a6)";
#define NewMessageInfo(handle, channelID, id, info, messages) __NewMessageInfo(MeshcoreBase, (handle), (channelID), (id), (info), (messages))

UWORD __NextContactInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG time, __reg("d1") ULONG recno, __reg("a1") struct MeshContactInfo * info, __reg("d2") ULONG contacts)="\tjsr\t-96(a6)";
#define NextContactInfo(handle, time, recno, info, contacts) __NextContactInfo(MeshcoreBase, (handle), (time), (recno), (info), (contacts))

UWORD __NextMessageInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") LONG channelID, __reg("d1") ULONG id, __reg("d2") ULONG recno, __reg("a1") struct MeshMessageInfo * info, __reg("d3") ULONG messages)="\tjsr\t-102(a6)";
#define NextMessageInfo(handle, channelID, id, recno, info, messages) __NextMessageInfo(MeshcoreBase, (handle), (channelID), (id), (recno), (info), (messages))

BYTE __GetSignal(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-108(a6)";
#define GetSignal(handle) __GetSignal(MeshcoreBase, (handle))

struct MeshChannel* __GetChannel(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG id)="\tjsr\t-114(a6)";
#define GetChannel(handle, id) __GetChannel(MeshcoreBase, (handle), (id))

UWORD __GetContactInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG recno, __reg("a1") struct MeshContactInfo * info)="\tjsr\t-120(a6)";
#define GetContactInfo(handle, recno, info) __GetContactInfo(MeshcoreBase, (handle), (recno), (info))

BOOL __MessageToChannel(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG channelID, __reg("a1") char * message)="\tjsr\t-126(a6)";
#define MessageToChannel(handle, channelID, message) __MessageToChannel(MeshcoreBase, (handle), (channelID), (message))

UWORD __GetMessageInfo(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG recno, __reg("d1") ULONG channelid, __reg("a1") struct MeshMessageInfo * info)="\tjsr\t-132(a6)";
#define GetMessageInfo(handle, recno, channelid, info) __GetMessageInfo(MeshcoreBase, (handle), (recno), (channelid), (info))

struct MeshcoreDevice* __GetDeviceInfo(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-138(a6)";
#define GetDeviceInfo(handle) __GetDeviceInfo(MeshcoreBase, (handle))

struct MeshcoreRadio* __GetRadioInfo(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-144(a6)";
#define GetRadioInfo(handle) __GetRadioInfo(MeshcoreBase, (handle))

struct MeshcoreConnectParam* __GetSerialInfo(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-150(a6)";
#define GetSerialInfo(handle) __GetSerialInfo(MeshcoreBase, (handle))

BOOL __SetRadioHashChannel(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a1") char * hashchan)="\tjsr\t-156(a6)";
#define SetRadioHashChannel(handle, hashchan) __SetRadioHashChannel(MeshcoreBase, (handle), (hashchan))

BOOL __SetRadioChannel(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a1") char * name, __reg("a2") UBYTE * pk)="\tjsr\t-162(a6)";
#define SetRadioChannel(handle, name, pk) __SetRadioChannel(MeshcoreBase, (handle), (name), (pk))

BOOL __DeleteRadioChannel(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d1") ULONG idx)="\tjsr\t-168(a6)";
#define DeleteRadioChannel(handle, idx) __DeleteRadioChannel(MeshcoreBase, (handle), (idx))

BOOL __SendAdvert(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d1") LONG flood)="\tjsr\t-174(a6)";
#define SendAdvert(handle, flood) __SendAdvert(MeshcoreBase, (handle), (flood))

BOOL __MessageToDirect(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") UBYTE * pkprefix, __reg("a1") char * message)="\tjsr\t-180(a6)";
#define MessageToDirect(handle, pkprefix, message) __MessageToDirect(MeshcoreBase, (handle), (pkprefix), (message))

BOOL __ContactInRadio(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") UBYTE * pk)="\tjsr\t-186(a6)";
#define ContactInRadio(handle, pk) __ContactInRadio(MeshcoreBase, (handle), (pk))

BOOL __GetContactInfoByPK(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") UBYTE * pk, __reg("a1") struct MeshContactInfo * info)="\tjsr\t-192(a6)";
#define GetContactInfoByPK(handle, pk, info) __GetContactInfoByPK(MeshcoreBase, (handle), (pk), (info))

BOOL __AddContactToRadio(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") struct MeshContactInfo * info)="\tjsr\t-198(a6)";
#define AddContactToRadio(handle, info) __AddContactToRadio(MeshcoreBase, (handle), (info))

BOOL __RemoveContactFromRadio(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") UBYTE * pk, __reg("d0") LONG onlyFromRadio)="\tjsr\t-204(a6)";
#define RemoveContactFromRadio(handle, pk, onlyFromRadio) __RemoveContactFromRadio(MeshcoreBase, (handle), (pk), (onlyFromRadio))

BOOL __UpdateIdentity(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") char * name, __reg("d1") LONG locationInAdvert, __reg("d2") LONG lat, __reg("d3") LONG lon)="\tjsr\t-210(a6)";
#define UpdateIdentity(handle, name, locationInAdvert, lat, lon) __UpdateIdentity(MeshcoreBase, (handle), (name), (locationInAdvert), (lat), (lon))

BOOL __SetRadioParams(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG freq, __reg("d1") ULONG bw, __reg("d2") ULONG sf, __reg("d3") ULONG cr, __reg("d4") LONG repeat, __reg("d5") ULONG power)="\tjsr\t-216(a6)";
#define SetRadioParams(handle, freq, bw, sf, cr, repeat, power) __SetRadioParams(MeshcoreBase, (handle), (freq), (bw), (sf), (cr), (repeat), (power))

BOOL __UpdateContactConfig(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") LONG autoadd, __reg("d1") ULONG bits, __reg("d2") LONG maxhops)="\tjsr\t-222(a6)";
#define UpdateContactConfig(handle, autoadd, bits, maxhops) __UpdateContactConfig(MeshcoreBase, (handle), (autoadd), (bits), (maxhops))

struct MeshcoreAutoAdd* __GetAutoAddConfig(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-228(a6)";
#define GetAutoAddConfig(handle) __GetAutoAddConfig(MeshcoreBase, (handle))

BOOL __UpdateHashMode(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("d0") ULONG hashsize)="\tjsr\t-234(a6)";
#define UpdateHashMode(handle, hashsize) __UpdateHashMode(MeshcoreBase, (handle), (hashsize))

BOOL __SetFloodScope(__reg("a6") struct Library *, __reg("a3") APTR handle, __reg("a0") char * name, __reg("a1") UBYTE * key)="\tjsr\t-240(a6)";
#define SetFloodScope(handle, name, key) __SetFloodScope(MeshcoreBase, (handle), (name), (key))

struct MeshcoreFloodScope* __GetFloodScope(__reg("a6") struct Library *, __reg("a3") APTR handle)="\tjsr\t-246(a6)";
#define GetFloodScope(handle) __GetFloodScope(MeshcoreBase, (handle))

#endif /*  _VBCCINLINE_MESHCORE_H  */
