#ifndef _INCLUDE_PRAGMA_MESHCORE_LIB_H
#define _INCLUDE_PRAGMA_MESHCORE_LIB_H

#ifndef CLIB_MESHCORE_PROTOS_H
#include <clib/meshcore_protos.h>
#endif

#if defined(AZTEC_C) || defined(__MAXON__) || defined(__STORM__)
#pragma amicall(MeshcoreBase,0x01e,AllocateHandle())
#pragma amicall(MeshcoreBase,0x024,FreeHandle(a3))
#pragma amicall(MeshcoreBase,0x02a,OpenSerial(a3,a0,d0,d1))
#pragma amicall(MeshcoreBase,0x030,CloseSerial(a3))
#pragma amicall(MeshcoreBase,0x036,Connected(a3))
#pragma amicall(MeshcoreBase,0x03c,MuteEvent(a3,d0))
#pragma amicall(MeshcoreBase,0x042,HearEvent(a3,d0))
#pragma amicall(MeshcoreBase,0x048,GetEvents(a3,d0))
#pragma amicall(MeshcoreBase,0x04e,GetEventInfo(a3,d0,a1,d1))
#pragma amicall(MeshcoreBase,0x054,NewContactInfo(a3,d0,a1,d1))
#pragma amicall(MeshcoreBase,0x05a,NewMessageInfo(a3,d0,d1,a1,d2))
#pragma amicall(MeshcoreBase,0x060,NextContactInfo(a3,d0,d1,a1,d2))
#pragma amicall(MeshcoreBase,0x066,NextMessageInfo(a3,d0,d1,d2,a1,d3))
#pragma amicall(MeshcoreBase,0x06c,GetSignal(a3))
#pragma amicall(MeshcoreBase,0x072,GetChannel(a3,d0))
#pragma amicall(MeshcoreBase,0x078,GetContactInfo(a3,d0,a1))
#pragma amicall(MeshcoreBase,0x07e,MessageToChannel(a3,d0,a1))
#pragma amicall(MeshcoreBase,0x084,GetMessageInfo(a3,d0,d1,a1))
#pragma amicall(MeshcoreBase,0x08a,GetDeviceInfo(a3))
#pragma amicall(MeshcoreBase,0x090,GetRadioInfo(a3))
#pragma amicall(MeshcoreBase,0x096,GetSerialInfo(a3))
#pragma amicall(MeshcoreBase,0x09c,SetRadioHashChannel(a3,a1))
#pragma amicall(MeshcoreBase,0x0a2,SetRadioChannel(a3,a1,a2))
#pragma amicall(MeshcoreBase,0x0a8,DeleteRadioChannel(a3,d1))
#pragma amicall(MeshcoreBase,0x0ae,SendAdvert(a3,d1))
#pragma amicall(MeshcoreBase,0x0b4,MessageToDirect(a3,a0,a1))
#pragma amicall(MeshcoreBase,0x0ba,ContactInRadio(a3,a0))
#pragma amicall(MeshcoreBase,0x0c0,GetContactInfoByPK(a3,a0,a1))
#pragma amicall(MeshcoreBase,0x0c6,AddContactToRadio(a3,a0))
#pragma amicall(MeshcoreBase,0x0cc,RemoveContactFromRadio(a3,a0,d0))
#pragma amicall(MeshcoreBase,0x0d2,UpdateIdentity(a3,a0,d1,d2,d3))
#pragma amicall(MeshcoreBase,0x0d8,SetRadioParams(a3,d0,d1,d2,d3,d4,d5))
#pragma amicall(MeshcoreBase,0x0de,UpdateContactConfig(a3,d0,d1,d2))
#pragma amicall(MeshcoreBase,0x0e4,GetAutoAddConfig(a3))
#pragma amicall(MeshcoreBase,0x0ea,UpdateHashMode(a3,d0))
#pragma amicall(MeshcoreBase,0x0f0,SetFloodScope(a3,a0,a1))
#pragma amicall(MeshcoreBase,0x0f6,GetFloodScope(a3))
#endif
#if defined(_DCC) || defined(__SASC)
#pragma  libcall MeshcoreBase AllocateHandle         01e 00
#pragma  libcall MeshcoreBase FreeHandle             024 b01
#pragma  libcall MeshcoreBase OpenSerial             02a 108b04
#pragma  libcall MeshcoreBase CloseSerial            030 b01
#pragma  libcall MeshcoreBase Connected              036 b01
#pragma  libcall MeshcoreBase MuteEvent              03c 0b02
#pragma  libcall MeshcoreBase HearEvent              042 0b02
#pragma  libcall MeshcoreBase GetEvents              048 0b02
#pragma  libcall MeshcoreBase GetEventInfo           04e 190b04
#pragma  libcall MeshcoreBase NewContactInfo         054 190b04
#pragma  libcall MeshcoreBase NewMessageInfo         05a 2910b05
#pragma  libcall MeshcoreBase NextContactInfo        060 2910b05
#pragma  libcall MeshcoreBase NextMessageInfo        066 39210b06
#pragma  libcall MeshcoreBase GetSignal              06c b01
#pragma  libcall MeshcoreBase GetChannel             072 0b02
#pragma  libcall MeshcoreBase GetContactInfo         078 90b03
#pragma  libcall MeshcoreBase MessageToChannel       07e 90b03
#pragma  libcall MeshcoreBase GetMessageInfo         084 910b04
#pragma  libcall MeshcoreBase GetDeviceInfo          08a b01
#pragma  libcall MeshcoreBase GetRadioInfo           090 b01
#pragma  libcall MeshcoreBase GetSerialInfo          096 b01
#pragma  libcall MeshcoreBase SetRadioHashChannel    09c 9b02
#pragma  libcall MeshcoreBase SetRadioChannel        0a2 a9b03
#pragma  libcall MeshcoreBase DeleteRadioChannel     0a8 1b02
#pragma  libcall MeshcoreBase SendAdvert             0ae 1b02
#pragma  libcall MeshcoreBase MessageToDirect        0b4 98b03
#pragma  libcall MeshcoreBase ContactInRadio         0ba 8b02
#pragma  libcall MeshcoreBase GetContactInfoByPK     0c0 98b03
#pragma  libcall MeshcoreBase AddContactToRadio      0c6 8b02
#pragma  libcall MeshcoreBase RemoveContactFromRadio 0cc 08b03
#pragma  libcall MeshcoreBase UpdateIdentity         0d2 3218b05
#pragma  libcall MeshcoreBase SetRadioParams         0d8 543210b07
#pragma  libcall MeshcoreBase UpdateContactConfig    0de 210b04
#pragma  libcall MeshcoreBase GetAutoAddConfig       0e4 b01
#pragma  libcall MeshcoreBase UpdateHashMode         0ea 0b02
#pragma  libcall MeshcoreBase SetFloodScope          0f0 98b03
#pragma  libcall MeshcoreBase GetFloodScope          0f6 b01
#endif

#endif	/*  _INCLUDE_PRAGMA_MESHCORE_LIB_H  */
