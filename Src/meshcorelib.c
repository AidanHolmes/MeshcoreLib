 /*
 * Product:     Amiga Meshcore library
 * File:        meshcorelib.c
 * Description: meshcore exported library functions and singleton process
 * Changes:     v1.0 Amiga Meshcore library for Amiga OS 3
 *              v1.1 Configuration fixes, flood scope and hash mode extensions
 *                   Muted events now mute from events bit mask as well as the signal
 *                   PrevContactInfo and PrevMessageInfo added to fetch latest records first
 *              v1.2 Close radio connection when last handle released by user
 *                   Faster command processing with okmore responses from cmd functions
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
 
#include "meshcorelib.h"
#include "meshcore.h"
#include "meshlibtypes.h"
#include <dos/dos.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <string.h>
#include "timing.h"
#include "serialise.h"
#include "channel.h"
#include <clib/alib_protos.h>
#include "crypto.h"
#include "events.h"
#include "radiocfg.h"

#define _STR(A) #A
#define STR(A) _STR(A)

#define MiniDBBase root->libminiDB

#define MAX_EVENTS 		16
#define CONTACT_IDX		4
#define CONTACT_PK_IDX	2
#define MESSAGE_IDX		1

// Some custom command (this isn't a driver so numbers don't matter)
#define CMD_CONNECT 			CMD_NONSTD + 0
#define CMD_DISCONNECT			CMD_NONSTD + 1
#define CMD_SEARCHCONTACT		CMD_NONSTD + 2
#define CMD_GETCHANNEL			CMD_NONSTD + 3
#define CMD_SEARCHMESSAGE		CMD_NONSTD + 4
#define CMD_GETMESSAGE			CMD_NONSTD + 5
#define CMD_GETCONTACT			CMD_NONSTD + 6
#define CMD_NEXTCONTACT			CMD_NONSTD + 7
#define CMD_NEXTMESSAGE			CMD_NONSTD + 8
#define CMD_SENDCHANNELMESSAGE	CMD_NONSTD + 9
#define CMD_GETSERIALINFO		CMD_NONSTD + 10
#define CMD_SETCHANNEL			CMD_NONSTD + 11
#define CMD_DELETECHANNEL		CMD_NONSTD + 12
#define CMD_ADVERT				CMD_NONSTD + 13
#define CMD_SENDDIRECTMESSAGE	CMD_NONSTD + 14
#define CMD_CONTACTINRADIO		CMD_NONSTD + 15
#define CMD_GETCONTACTBYPK		CMD_NONSTD + 16
#define CMD_ADDCONTACT			CMD_NONSTD + 17
#define CMD_REMOVECONTACT		CMD_NONSTD + 18
#define CMD_UPDATEIDENTITY		CMD_NONSTD + 19
#define CMD_UPDATERADIOPARAMS	CMD_NONSTD + 20
#define CMD_UPDATECONTACTCONFIG	CMD_NONSTD + 21
#define CMD_UPDATEHASHSIZE		CMD_NONSTD + 22
#define CMD_SETFLOODSCOPE		CMD_NONSTD + 23
#define CMD_PREVCONTACT			CMD_NONSTD + 24
#define CMD_PREVMESSAGE			CMD_NONSTD + 25

extern struct ExecBase *SysBase;

struct InitProcessMessage 
{
	struct Message _msg;
	ULONG devbase;
};

struct MeshFloodScope
{
	char *name;
	UBYTE *key;
};

struct MeshDirectMessage
{
	UBYTE *pkprefix;
	char *message;
};

struct MeshContactConfig
{
	BOOL autoadd;
	UBYTE bits;
	BYTE maxhops;
};

struct MeshRadioIdentity
{
	char *name;
	BOOL locationInAdvert;
	LONG lat;
	LONG lon;
};

struct MeshRadioParams
{
	ULONG freq;
	ULONG bw;
	UBYTE sf;
	UBYTE cr;
	UBYTE power;
	BOOL repeat;
};

static void closeSerialDevice(struct LibDevBase *base);

struct UserMeshcore{
	struct MinNode n;
	struct IOStdReq *std;
	struct MeshcoreConnectParam param;
	void *context;
	struct Task *usrTask;
	BYTE usrSignal;
	ULONG eventMask;
	ULONG events;
	struct EventInfo eventInfo[MAX_EVENTS];
	struct MeshChannel tmpChannelInf;
	struct MeshcoreDevice deviceinf;
	struct MeshcoreRadio radioinf;
	struct MeshcoreAutoAdd autoaddcfg;
	struct MeshcoreFloodScope floodscope;
};

__SAVE_DS__ void cmdHandler(void);

__INLINE__ static BYTE SERDRV_get_config(struct LibDevBase *base)
{
	BYTE ret = 0;
	base->serior->IOSer.io_Command = SDCMD_QUERY;
	ret = DoIO((struct IORequest *)base->serior);
	if (ret == 0){
		base->status_bits = base->serior->io_Status;
		base->baud = base->serior->io_Baud;
		base->drvbuffsize = base->serior->io_RBufLen;
		base->stopbits = base->serior->io_StopBits;
		base->writelen = base->serior->io_WriteLen;
		base->readlen = base->serior->io_ReadLen;
	}
	base->iorUsed = TRUE;
	
	return ret;
}

__INLINE__ static BYTE SERDRV_set_config(struct LibDevBase *base)
{
	BYTE ret = 0;
	base->serior->io_Status = base->status_bits ;
	base->serior->io_Baud = base->baud;
	base->serior->io_RBufLen = base->drvbuffsize;
	base->serior->io_StopBits = base->stopbits;
	base->serior->io_WriteLen = base->writelen;
	base->serior->io_ReadLen = base->readlen;
	
	base->serior->IOSer.io_Command = SDCMD_QUERY;
	ret = DoIO((struct IORequest *)base->serior);
	base->iorUsed = TRUE;
	
	return ret;
}

__INLINE__ static void SERDRV_read_config(struct LibDevBase *base)
{
	// Will be in serior request
	base->status_bits = base->serior->io_Status;
	base->baud = base->serior->io_Baud;
	base->drvbuffsize = base->serior->io_RBufLen;
	base->stopbits = base->serior->io_StopBits;
	base->writelen = base->serior->io_WriteLen;
	base->readlen = base->serior->io_ReadLen;
}

static BOOL openSerialDriver(struct LibDevBase *base, char *szDriver, ULONG unit, ULONG baud)
{
	if (base->initialised){
		closeSerialDevice(base);
	}
	
	base->next_read_length = 1;
	base->initialised = FALSE;
	
	if (OpenDevice(szDriver,unit,(struct IORequest*)base->serior,0) != 0){
		goto exit;
	}
	
	// Clone the read IOR
	memcpy(base->ser_write_ior, base->serior, sizeof(struct IOExtSer));

	if (SERDRV_get_config(base) != 0){
		goto exit;
	}
	
	base->drvbuffsize = 102400; // large buffer for debug
	
	if (SERDRV_set_config(base) != 0){
		goto exit;
	}	
	
	// Set Baud and no xON/xOFF (swallows bytes 0x11 and 0x13 if enabled)
	base->serior->io_SerFlags |= SERF_XDISABLED;
	base->serior->io_Baud = baud;
	base->serior->IOSer.io_Command = SDCMD_SETPARAMS;
	if (DoIO((struct IORequest*)base->serior) != 0){
		goto exit;
	}
		
	
	base->serior->IOSer.io_Command = CMD_READ;
	base->serior->IOSer.io_Length = 1;
	base->serior->IOSer.io_Data = base->buffer ;
	SendIO((struct IORequest *)base->serior);	
	
	base->lastSerialError = 0;
	
	strcpy(base->deviceName, szDriver);
	base->unitID = unit;
	base->serialBaud = baud;
	base->initialised = TRUE;
exit:
	if(!base->initialised){
		closeSerialDevice(base);
	}
	return base->initialised ;
}


static void closeSerialDevice(struct LibDevBase *base)
{
	// Close state of meshcore
	meshcoreDisconnect(base->mesh);
	
	// Close serial device
	if (base->serior){
		if (base->initialised){
			if (base->iorUsed){
				if (!CheckIO((struct IORequest *)base->serior)){ 
					AbortIO((struct IORequest *)base->serior);
					WaitIO((struct IORequest *)base->serior);
				}
			}
			CloseDevice((struct IORequest *)base->serior);
			base->initialised = FALSE ;
		}
	}
	base->deviceName[0] = 0;
	base->unitID = 0;
	base->serialBaud = 0;	
}


static BOOL startProcess(struct LibDevBase *base)
{
	struct Library *DOSBase = NULL;
	struct InitProcessMessage initmes ;
	BOOL success = FALSE;
	
	SysBase = *(struct ExecBase **)4;
	
	initmes._msg.mn_ReplyPort = NULL ;
	base->drvProc = NULL ;
	base->drvPort = NULL ;
	base->timer = NULL ;
	base->idle_sec = 1;
	base->idle_microsec = 0;
	base->sigTerm = -1;	
	DOSBase = (struct Library*)OpenLibrary("dos.library", 36);
	if (!DOSBase){
		goto end;
	}
	
	
	initmes._msg.mn_ReplyPort = CreateMsgPort();
	if (!initmes._msg.mn_ReplyPort){
		goto end;
	}
	
	InitSemaphore(&base->sem);
	base->drvProc = CreateNewProcTags(NP_Entry, cmdHandler,
                                 NP_StackSize, 4096,
                                 NP_Name, STR(LIBDEVNAME),
								 NP_Priority, 0,
                                 TAG_DONE);
	if (base->drvProc == NULL){
		goto end;
	}
		
	// Send the startup message with the library base pointer
	initmes._msg.mn_Length = sizeof(struct InitProcessMessage) - 
						sizeof (struct Message);

	initmes._msg.mn_Node.ln_Type = NT_MESSAGE;
	initmes.devbase = (ULONG)base;
	PutMsg(&base->drvProc->pr_MsgPort, (struct Message *)&initmes);
	WaitPort(initmes._msg.mn_ReplyPort);

	DeleteMsgPort(initmes._msg.mn_ReplyPort);
	initmes._msg.mn_ReplyPort = NULL;
	if (base->drvPort == NULL){ // cmdHandler allocates this
		goto end;
	};

	success = TRUE ;
end:
	if (!success){
		if (initmes._msg.mn_ReplyPort){
			DeleteMsgPort(initmes._msg.mn_ReplyPort);
		}
		if (base->drvProc){
			Signal(&base->drvProc->pr_Task, 1 << base->sigTerm); 
			base->drvProc = NULL ;
		}
		
		base = NULL;
	}
	if (DOSBase){
		CloseLibrary((struct Library*)DOSBase);
	}
	
	return success;
}

static void freeMeshcore(struct LibDevBase *base)
{
	if (base->mesh){
		meshcoreFree(base->mesh);
	}
}

enum meshcore_return writeSerial(void *context, UBYTE *data, UWORD len)
{
	struct LibDevBase *base = context;
	UBYTE err = 0;
  
	base->ser_write_ior->IOSer.io_Length = len ;
	base->ser_write_ior->IOSer.io_Data = (APTR)data;
	base->ser_write_ior->IOSer.io_Command = CMD_WRITE ;
	err = DoIO((struct IORequest *)base->ser_write_ior); // Needs to be DoIO to avoid write overlaps

	// Avoid any race conditions and just push a signal to check reads
    Signal(FindTask(NULL), (1 << base->serport->mp_SigBit));
  
	return (err>0?internal_error:ok);
}

ULONG getEpochTime(void *context)
{
	struct LibDevBase *base = context;
	struct TimeVal t;
	struct Device *TimerBase = base->timer->io_Device;

	GetSysTime(&t);
    return t.tv_secs + AMIGA_EPOCH_OFFSET_SECS;
}

void meshEvent(void *context, struct Meshcore *root, struct EventInfo *info)
{
	struct LibDevBase *base = context;
	struct UserMeshcore *um;
	ULONG originalCreatedTime, originalKey;
	UWORD originalCount;
	
	ObtainSemaphore(&base->libsem);
	if (!IsListEmpty(&base->usrHandles)){
		for (um=(struct UserMeshcore*)base->usrHandles.lh_Head; um->n.mln_Succ; um=(struct UserMeshcore*)um->n.mln_Succ){
			um->events |= (1 << info->eventID); // Set the event bit flag
			if (info->eventID <= MAX_EVENTS){
				// Cache data from older record
				originalCreatedTime = um->eventInfo[info->eventID].createdTime;
				originalKey = um->eventInfo[info->eventID].key ;
				originalCount = um->eventInfo[info->eventID].count;
				um->eventInfo[info->eventID] = *info ; // shallow copy all data
				if (originalCreatedTime == 0){
					um->eventInfo[info->eventID].createdTime = root->lastEpochTime;
				}
				um->eventInfo[info->eventID].updatedTime = root->lastEpochTime;
				
				// increment count this event has happened
				um->eventInfo[info->eventID].count = originalCount + 1;
				
				// Set the lowest/smallest key in event
				if (originalKey != 0 && originalKey < um->eventInfo[info->eventID].key){
					um->eventInfo[info->eventID].key = originalKey;
				}
			}
			if(um->usrSignal >= 0 && um->usrTask != 0){ // If signal info set
				if (um->eventMask & (1 << info->eventID)){ // tell the client if they registered to hear this
					Signal(um->usrTask, 1 << um->usrSignal);
				}
			}
		}
	}
	ReleaseSemaphore(&base->libsem);
}

__SAVE_DS__ static void libMDBfn(char *dbname, char type, ULONG id, char *data, LONG code, void *ctx)
{
	//id:i6|pk:c64|type:n3|flags:c2|pathlen:n3|path:c64|name:c32|lastadvert:n10|lat:n10|lon:n10|lastmod:n10
	//id:i6|snr:n4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|topk:c12|status:c2|text:c255
	char fmtContact[] = "Il:X32:Ib:X1:Ib:p1:c64:c32:Il:Il:Il:Il";
	char fmtMessage[] = "Il:Ib:X6:Ib:Ib:#:Ib:Il:X4:X6:X1:c255";
	struct LibDevBase *base = ctx;
	UBYTE *out;
	struct MeshObjInfo *hdr;
	
	if (base->dbContactReq){
		if (base->dbContactReq->io_Actual + sizeof(struct MeshContactInfo) <= base->dbContactReq->io_Length){ // check we have space
			out = (UBYTE*)base->dbContactReq->io_Data+base->dbContactReq->io_Actual;
			hdr = (struct MeshObjInfo*)out;
			
			hdr->recno = id;
			hdr->type = type;
			hdr->code = code;
			memset(out+sizeof(struct MeshObjInfo), 0, sizeof(struct MeshContactInfo)-sizeof(struct MeshObjInfo));
			if (code == MDB_RETURN_OK){
				deserialiseData(out+sizeof(struct MeshObjInfo), fmtContact, data, '|');
			}
			base->dbContactReq->io_Actual += sizeof(struct MeshContactInfo);
		}
	}else if(base->dbMessageReq){
		if (base->dbMessageReq->io_Actual + sizeof(struct MeshMessageInfo) <= base->dbMessageReq->io_Length){ // check we have space
			out = (UBYTE*)base->dbMessageReq->io_Data+base->dbMessageReq->io_Actual;
			hdr = (struct MeshObjInfo*)out;
			
			hdr->recno = id;
			hdr->type = type;
			hdr->code = code;
			memset(out+sizeof(struct MeshObjInfo), 0, sizeof(struct MeshMessageInfo)-sizeof(struct MeshObjInfo));
			if (code == MDB_RETURN_OK){
				deserialiseData(out+sizeof(struct MeshObjInfo), fmtMessage, data, '|');
			}
			base->dbMessageReq->io_Actual += sizeof(struct MeshMessageInfo);
		}
	}
}

static BOOL createPublicChannel(struct LibDevBase *base)
{
	// Create holding public channel. This will update when
	// querying radio but this gives some access to old public channel
	// before radio sync
	struct MeshcoreChannel *chan = NULL;
	
	if (!(chan=addChannel(base->mesh, 0))){
		return FALSE;
	}
	strcpy(chan->name, "Public");
	chan->channel_idx = 0;
	return openChannelMessages(base->mesh, 0);
}

static BOOL initMeshcore(struct LibDevBase *base)
{
	BOOL bOK = FALSE ;
	struct MeshcoreInterface fns;
	struct Meshcore *root = NULL;
	
	base->mesh = AllocVec(sizeof(struct Meshcore), MEMF_CLEAR | MEMF_ANY);
	if (!base->mesh){
		goto exit;
	}
	
	memset(&fns, 0, sizeof(struct MeshcoreInterface));
	fns.context = base;
	fns.fnToRadio = writeSerial;
	fns.fnEpochTime = getEpochTime;
	fns.fnEvent = meshEvent;
	
	if (meshcoreInit(base->mesh, companion_serial, &fns) != ok){
		goto exit;
	}
	root = base->mesh; // required for MiniDB macro to set base
	
	if (!createPublicChannel(base)){
		goto exit;
	}
	
	if (!MDBSetCallback(libMDBfn, base)){
		goto exit;
	}
	

	bOK = TRUE ;
	
exit:
	if (!bOK){
		freeMeshcore(base);
	}
	
	return bOK;
}

static BYTE cmdUpdateHashSize(struct LibDevBase *base, struct IOStdReq *std)
{
	UBYTE hashsize = std->io_Offset;
	std->io_Error = 0;
	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreUpdateHashMode(base->mesh, hashsize))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdSetFloodScope(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshFloodScope *config;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshFloodScope)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	config = (struct MeshFloodScope*)std->io_Data;

	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreSetFloodScope(base->mesh, config->name, config->key))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdUpdateContactConfig(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshContactConfig *config;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshContactConfig)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	config = (struct MeshContactConfig*)std->io_Data;

	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreUpdateContactConfig(base->mesh, config->autoadd, config->bits, config->maxhops))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdUpdateRadioParams(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshRadioParams *params;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshRadioParams)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	params = (struct MeshRadioParams*)std->io_Data;

	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreUpdateRadioParams(base->mesh, params->freq, params->bw, params->sf, params->cr, params->repeat, params->power))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdUpdateIdentity(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshRadioIdentity *id;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshRadioIdentity)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	id = (struct MeshRadioIdentity*)std->io_Data;

	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreUpdateIdentity(base->mesh, id->name, id->locationInAdvert, id->lat, id->lon))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdRemoveContact(struct LibDevBase *base, struct IOStdReq *std)
{
	std->io_Error = 0;
		
	if (std->io_Length < 32){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	std->io_Actual = 0;
	
	if (!isMeshcoreOK(meshcoreRemoveContact(base->mesh, std->io_Data, std->io_Offset==0?FALSE:TRUE))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdAddContact(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	struct MeshContactInfo *contact;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro
	
	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	contact = (struct MeshContactInfo*)std->io_Data ;

	std->io_Actual = 0;
	if (!isMeshcoreOK(meshcoreAddUpdateContact(root, contact, TRUE))){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdGetContactByPK(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	struct MeshContactInfo *contact;
	int ret ;
	char hex[65];
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro
	
	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	contact = (struct MeshContactInfo*)std->io_Data ;
	if (serialByteToHex(hex, contact->pk, 32) > 0){
		std->io_Actual = 0;
		base->dbContactReq = std; // store in base for callback
		if (MDB_ISSTOP_RET(ret = MDBFind(MESHCORE_CONTACT_DB, CONTACT_PK_IDX, hex))){
			std->io_Error = IOERR_OPENFAIL;
		}
		base->dbContactReq = NULL; // Clear the request pointer
	}else{
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdGetContact(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	int ret ;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro
	
	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	std->io_Actual = 0;
	base->dbContactReq = std; // store in base for callback
	if (MDB_ISSTOP_RET(ret = MDBGetRecord(MESHCORE_CONTACT_DB,(ULONG)std->io_Offset))){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbContactReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

static BYTE cmdGetMessage(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	int ret ;
	ULONG channelID ;
	char *dbname = MESHCORE_MESSAGEGENERAL_DB;
	struct MeshcoreChannel *chan = NULL;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro
	
	if (std->io_Length < sizeof(struct MeshMessageInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	channelID = (ULONG)std->io_Unit;
	if (channelID != 0xFFFFFFFF){
		if ((chan=getChannel(root, (UBYTE)channelID))){
			dbname = chan->messageStoreName;
		}
	}
	
	std->io_Actual = 0;
	base->dbMessageReq = std; // store in base for callback
	if (MDB_ISSTOP_RET(ret = MDBGetRecord(dbname,(ULONG)std->io_Offset))){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbMessageReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

static BYTE cmdSendChannelMessage(struct LibDevBase *base, struct IOStdReq *std)
{
	enum meshcore_return ret ;
	LONG channelID = (LONG)std->io_Unit;
	
	std->io_Error = 0;
	
	if (channelID < 0){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
		
	
	ret = meshcoreSendChannelText(base->mesh, (UBYTE)channelID, std->io_Data);
	if (!isMeshcoreOK(ret)){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdSendDirectMessage(struct LibDevBase *base, struct IOStdReq *std)
{
	enum meshcore_return ret ;
	struct MeshDirectMessage *msg = NULL ;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshDirectMessage)){
		std->io_Error = IOERR_BADLENGTH;
	}
	
	msg = (struct MeshDirectMessage*)std->io_Data;
	
	ret = meshcoreSendText(base->mesh, msg->pkprefix, msg->message);
	if (!isMeshcoreOK(ret)){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdSearchContacts(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	char strTime[11];
	UWORD len ;
	int ret, rows ;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro

	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	len = serialUnsignedToStr(strTime, 11, std->io_Offset);
	if (len == 0){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	std->io_Actual = 0;
	base->dbContactReq = std; // store in base for callback
	rows = std->io_Length / sizeof(struct MeshContactInfo);
	if (MDB_ISSTOP_RET(ret = MDBSearch(MESHCORE_CONTACT_DB,CONTACT_IDX,strTime,rows))){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbContactReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

static BYTE cmdNextContacts(struct LibDevBase *base, struct IOStdReq *std, BOOL forward)
{
	struct Meshcore *root;
	char strTime[11], *key = NULL;
	UWORD len ;
	ULONG recno ;
	int ret, rows ;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro

	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	// Set key if offset time isn't zero, otherwise MDBNext provides first record
	if (std->io_Offset != 0xFFFFFFFF){
		len = serialUnsignedToStr(strTime, 11, std->io_Offset);
		if (len == 0){
			std->io_Error = IOERR_BADLENGTH;
			goto exit;
		}
		key = strTime;
	}

	recno = std->io_Actual;
	std->io_Actual = 0;
	base->dbContactReq = std; // store in base for callback
	rows = std->io_Length / sizeof(struct MeshContactInfo);
	if (forward){
		ret = MDBNext(MESHCORE_CONTACT_DB, CONTACT_IDX, key, recno, rows);
	}else{
		ret = MDBPrev(MESHCORE_CONTACT_DB, CONTACT_IDX, key, recno, rows);
	}
	if (MDB_ISSTOP_RET(ret)){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbContactReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

static BYTE cmdSearchMessages(struct LibDevBase *base, struct IOStdReq *std)
{
	struct Meshcore *root;
	char strIDX[11];
	UWORD len ;
	int ret, rows ;
	ULONG channelID;
	char *dbname = MESHCORE_MESSAGEGENERAL_DB;
	struct MeshcoreChannel *chan = NULL;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro

	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	len = serialUnsignedToStr(strIDX, 11, std->io_Offset);
	if (len == 0){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	channelID = (ULONG)std->io_Unit;
	if (channelID != 0xFFFFFFFF){
		if ((chan=getChannel(root, (UBYTE)channelID))){
			dbname = chan->messageStoreName;
		}
	}
	std->io_Actual = 0;
	base->dbMessageReq = std; // store in base for callback
	rows = std->io_Length / sizeof(struct MeshContactInfo);
	if (MDB_ISSTOP_RET(ret = MDBSearch(dbname,MESSAGE_IDX,strIDX, rows))){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbMessageReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

static BYTE cmdSetChannel(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshcoreChannel *chan = (struct MeshcoreChannel *)std->io_Data;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshcoreChannel)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	if (createRadioChannel(base->mesh, chan->name, chan->secret) != ok){
		std->io_Error = IOERR_OPENFAIL;
	}
exit:
	return std->io_Error;
}

static BYTE cmdContactInRadio(struct LibDevBase *base, struct IOStdReq *std)
{
	if (std->io_Length != 32){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	if (meshcoreGetContact(base->mesh, (UBYTE*)std->io_Data) != ok){
		std->io_Error = IOERR_OPENFAIL;
	}
	
exit:
	return std->io_Error;
}

static BYTE cmdAdvert(struct LibDevBase *base, struct IOStdReq *std)
{
	BOOL flood = (UBYTE)std->io_Data;
	
	std->io_Error = 0;
	
	if (std->io_Length != sizeof(BOOL)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	if (meshcoreAdvert(base->mesh, flood) != ok){
		std->io_Error = IOERR_OPENFAIL;
	}
exit:
	return std->io_Error;
}

static BYTE cmdDeleteChannel(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshcoreChannel *chan;
	UBYTE idx = (UBYTE)std->io_Data;
	
	std->io_Error = 0;
	
	if (std->io_Length != 1){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	if ((chan=getChannel(base->mesh, idx))){
		deleteRadioChannel(base->mesh, idx);
	}else{
		std->io_Error = IOERR_OPENFAIL;
	}
exit:
	return std->io_Error;
}

static BYTE cmdGetSerialInfo(struct LibDevBase *base, struct IOStdReq *std)
{
	struct MeshcoreConnectParam *param ;
	
	std->io_Error = 0;
	
	if (std->io_Length < sizeof(struct MeshcoreConnectParam)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}
	
	param = (struct MeshcoreConnectParam *)std->io_Data;
	
	strcpy(param->deviceName, base->deviceName);
	param->unit = base->unitID ;
	param->baud = base->serialBaud;

	std->io_Actual = sizeof(struct MeshcoreConnectParam);
	
exit:
	return std->io_Error;
}

static BYTE cmdNextMessages(struct LibDevBase *base, struct IOStdReq *std, BOOL forward)
{
	struct Meshcore *root;
	char strIDX[11], *key=NULL;
	UWORD len ;
	int ret, rows ;
	ULONG recno ;
	ULONG channelID;
	char *dbname = MESHCORE_MESSAGEGENERAL_DB;
	struct MeshcoreChannel *chan = NULL;
	
	std->io_Error = 0;
	
	root = base->mesh; // root for MiniDBBase macro

	if (std->io_Length < sizeof(struct MeshContactInfo)){
		std->io_Error = IOERR_BADLENGTH;
		goto exit;
	}

	// Set key if offset ID isn't zero, otherwise MDBNext provides first record
	if (std->io_Offset > 0){
		len = serialUnsignedToStr(strIDX, 11, std->io_Offset);
		if (len == 0){
			std->io_Error = IOERR_BADLENGTH;
			goto exit;
		}
		key = strIDX;
	}
	
	channelID = (ULONG)std->io_Unit;
	if (channelID != 0xFFFFFFFF){
		if ((chan=getChannel(root, (UBYTE)channelID))){
			dbname = chan->messageStoreName;
		}
	}

	recno = std->io_Actual ;
	std->io_Actual = 0;
	base->dbMessageReq = std; // store in base for callback
	rows = std->io_Length / sizeof(struct MeshContactInfo);
	if (forward){
		ret = MDBNext(dbname,MESSAGE_IDX,key, recno, rows);
	}else{
		ret = MDBPrev(dbname,MESSAGE_IDX,key, recno, rows);
	}
	if (MDB_ISSTOP_RET(ret)){
		std->io_Error = IOERR_OPENFAIL;
	}
	base->dbMessageReq = NULL; // Clear the request pointer
	
exit:
	return std->io_Error;
}

__SAVE_DS__ void cmdHandler(void)
{
	struct LibDevBase *base ;
	struct EventInfo info;
	struct Library *DOSBase = NULL;
    struct Process *proc;
	struct IOExtSer *sio = NULL ;
	struct IOStdReq *std = NULL ;
    struct InitProcessMessage *msg;
	BOOL bTerminate = FALSE, bSetupOK = FALSE;
	ULONG sigs = 0, drivermask = 0, termmask = 0, waitmasks = 0, serialmask = 0;
	const int bufferLen = MESHCORE_MAX_FRAME;
	enum meshcore_return meshRet = ok;
#ifdef _DEBUG
	BPTR dbgFile = NULL;
#endif

    proc = (struct Process *)FindTask((char *)NULL);
	
	// Wait for the startup message to synchronise and update base
    while((msg = (struct InitProcessMessage *)GetMsg(&proc->pr_MsgPort)) == NULL) {
        WaitPort(&proc->pr_MsgPort);
	}
	
	base = (struct LibDevBase*)msg->devbase;
	
	if (!(base->dosbase = (struct Library*)OpenLibrary("dos.library", 36))){
		goto confirmstartup;
	}
	DOSBase = base->dosbase;
	
#ifdef _DEBUG
	//dbgFile = Open("serialdebug.bin", MODE_READWRITE);
	if (dbgFile){
		Seek(dbgFile,0,OFFSET_END);
	}
#endif
	
	if (!(base->timer = openTimer())){
		goto confirmstartup;
	}

	base->sigTerm = AllocSignal(-1);
	if (base->sigTerm < 0){
		goto confirmstartup; // reply to startup code with no devPort to kill everything
	}
	termmask = 1 << base->sigTerm ;
	
	base->buffer = AllocVec(bufferLen, MEMF_PUBLIC);
	if (!base->buffer){
		goto confirmstartup;
	}

	if (!initMeshcore(base)){
		goto confirmstartup;
	}
	
	if (!(base->serport = CreateMsgPort())){
		goto confirmstartup;
	}
	
	if (!(base->serior = (struct IOExtSer *) CreateIORequest(base->serport, sizeof(struct IOExtSer)))){
		goto confirmstartup;
	}
	serialmask = 1 << base->serport->mp_SigBit;
	
	base->ser_write_ior = AllocVec(sizeof(struct IOExtSer), MEMF_PUBLIC | MEMF_CLEAR);
	if (!base->ser_write_ior){
		goto confirmstartup;
	}
		
	// Setup message port to handle new messages
	if (!(base->drvPort = CreateMsgPort())){
		goto confirmstartup;
	}
	drivermask = 1 << base->drvPort->mp_SigBit;
	
	bSetupOK = TRUE;

confirmstartup:
	ReplyMsg((struct Message *)msg); // sync with creation process
	if (!bSetupOK){
		goto terminate;
	}

	waitmasks = drivermask | termmask | serialmask;
	while(!bTerminate){
		sigs = timerWaitTO(base->timer, base->idle_sec, base->idle_microsec, waitmasks);
		if (sigs & termmask){
			bTerminate = TRUE ;
			continue;
		}
		meshRet = ok;
		
		if (sigs & drivermask){
			while(std = (struct IOStdReq*)GetMsg(base->drvPort)){
				std->io_Flags &= ~IOF_QUICK;
				std->io_Error = 0;
				switch(std->io_Command){
					case CMD_CONNECT:
						if (std->io_Length == sizeof(struct MeshcoreConnectParam)){
							if (!openSerialDriver(base, ((struct MeshcoreConnectParam*)std->io_Data)->deviceName, ((struct MeshcoreConnectParam*)std->io_Data)->unit, ((struct MeshcoreConnectParam*)std->io_Data)->baud)){
								std->io_Error = IOERR_OPENFAIL;
							}else{
								if (isMeshcoreStopError(meshcoreConnect(base->mesh, TRUE))){
									closeSerialDevice(base);
									std->io_Error = IOERR_OPENFAIL;
								}
							}
						}else{
							std->io_Error = IOERR_BADLENGTH;
						}
						break;
					case CMD_DISCONNECT:
						if (base->initialised){
							closeSerialDevice(base);
						}
						break;
					case CMD_SEARCHCONTACT:
						cmdSearchContacts(base, std);
						break;
					case CMD_GETCHANNEL:
						break;
					case CMD_SEARCHMESSAGE:
						cmdSearchMessages(base,std);
						break;
					case CMD_PREVCONTACT:
						cmdNextContacts(base,std, FALSE);
						break;
					case CMD_NEXTCONTACT:
						cmdNextContacts(base,std, TRUE);
						break;
					case CMD_PREVMESSAGE:
						cmdNextMessages(base,std, FALSE);
						break;
					case CMD_NEXTMESSAGE:
						cmdNextMessages(base,std, TRUE);
						break;
					case CMD_GETCONTACT:
						cmdGetContact(base, std);
						break;
					case CMD_GETMESSAGE:
						cmdGetMessage(base, std);
						break;
					case CMD_SENDCHANNELMESSAGE:
						cmdSendChannelMessage(base, std);
						break;
					case CMD_SENDDIRECTMESSAGE:
						cmdSendDirectMessage(base, std);
						break;
					case CMD_GETSERIALINFO:
						cmdGetSerialInfo(base, std);
						break;
					case CMD_SETCHANNEL:
						cmdSetChannel(base, std);
						break;
					case CMD_DELETECHANNEL:
						cmdDeleteChannel(base, std);
						break;
					case CMD_ADVERT:
						cmdAdvert(base, std);
						break;
					case CMD_CONTACTINRADIO:
						cmdContactInRadio(base, std);
						break;
					case CMD_GETCONTACTBYPK:
						cmdGetContactByPK(base, std);
						break;
					case CMD_ADDCONTACT:
						cmdAddContact(base, std);
						break;
					case CMD_REMOVECONTACT:
						cmdRemoveContact(base, std);
						break;
					case CMD_UPDATEIDENTITY:
						cmdUpdateIdentity(base, std);
						break;
					case CMD_UPDATERADIOPARAMS:
						cmdUpdateRadioParams(base, std);
						break;
					case CMD_UPDATECONTACTCONFIG:
						cmdUpdateContactConfig(base, std);
						break;
					case CMD_UPDATEHASHSIZE:
						cmdUpdateHashSize(base,std);
						break;
					case CMD_SETFLOODSCOPE:
						cmdSetFloodScope(base, std);
						break;
					default:
						std->io_Error = IOERR_NOCMD;
				}
				
				ReplyMsg(&std->io_Message);
			}
		}
		
		if (sigs & serialmask){
			// Alternate with query and read requests
			while(sio = (struct IOExtSer*)GetMsg(base->serport)){
				if (sio->IOSer.io_Command == SDCMD_QUERY){
					base->lastSerialError = sio->IOSer.io_Error;
					base->next_read_length = 1;
					if (base->lastSerialError == 0){
						SERDRV_read_config(base);
						base->next_read_length = sio->IOSer.io_Actual;
						sio->IOSer.io_Command = CMD_READ;
						if (base->next_read_length > 0){
							sio->IOSer.io_Length = (base->next_read_length > bufferLen)?bufferLen:base->next_read_length;
						}else{
							base->next_read_length = 1;
							sio->IOSer.io_Length = 1;
						}
						sio->IOSer.io_Data = base->buffer ;
						SendIO((struct IORequest *)sio);
					}else{
						D(bug(base->mesh, "cmdHandler: serial error %d\n", base->lastSerialError));
						initEvent(&info, meshradio_disconnect, io_error);
						meshEvent(base, base->mesh, &info);
					}
				}else if (sio->IOSer.io_Command == CMD_READ){
					base->lastSerialError = sio->IOSer.io_Error;
					if(base->lastSerialError == 0){
						ObtainSemaphore(&base->sem);
#ifdef _DEBUG
						if (dbgFile){ 
							Write(dbgFile, sio->IOSer.io_Data, sio->IOSer.io_Actual);
						}
#endif
						meshRet = meshcoreFromRadio(base->mesh, sio->IOSer.io_Data, sio->IOSer.io_Actual);
						ReleaseSemaphore(&base->sem);
						// Check remaining buffer and request further data
						sio->IOSer.io_Command = SDCMD_QUERY;
						SendIO((struct IORequest *)sio);
					}else{
						D(bug(base->mesh, "cmdHandler: serial error %d\n", base->lastSerialError));
						initEvent(&info, meshradio_disconnect, io_error);
						meshEvent(base, base->mesh, &info);
					}
				}
			}
		}
		if(sigs == 0 || meshRet == okmore){ // v1.2 process responses from meshcoreFromRadio to process faster
			if (base->initialised){
				meshcoreTick(base->mesh);
			}
		}
	}
	
terminate:
	D(bug(base->mesh, "Exiting driver command handler\n")) ;
	
#ifdef _DEBUG
	if (dbgFile){
		Close(dbgFile);
	}
#endif
	
	if (base->initialised){
		// serial driver open
		if (!CheckIO((struct IORequest *)base->serior)){
			AbortIO((struct IORequest *)base->serior);
			WaitIO((struct IORequest *)base->serior);
		}
		closeSerialDevice(base);
	}
	if (base->serior){
		DeleteIORequest((struct IORequest *)base->serior);
		base->serior = NULL ;
	}
	if (base->serport){
		DeleteMsgPort(base->serport);
		base->serport = NULL ;
	}
	
	if (base->ser_write_ior){
		FreeVec(base->ser_write_ior);
		base->ser_write_ior = NULL ;
	}
	
	if (base->sigTerm >= 0){
		FreeSignal(base->sigTerm) ;
		base->sigTerm = -1;
	}
	if (base->drvPort){
		DeleteMsgPort(base->drvPort);
		base->drvPort = NULL ;
	}
	if (base->timer){
		timerCloseTimer(base->timer);
		base->timer = NULL;
	}
	if (base->buffer){
		FreeVec(base->buffer);
		base->buffer = NULL;
	}
	if (base->dosbase){
		CloseLibrary((struct Library*)base->dosbase);
		base->dosbase = NULL;
	}
	
	freeMeshcore(base);
	
	Forbid();
	base->drvProc = NULL ;
	
	return ;
}

__SAVE_DS__ struct LibDevBase* __ASM__ libdev_library_open(__REG__(a6, struct LibDevBase *)base)
{
	
	return base;
}

__SAVE_DS__  void __ASM__ libdev_library_close(__REG__(a6, struct LibDevBase *) base)
{
	
}

__SAVE_DS__ struct LibDevBase* __ASM__ libdev_initalise(__REG__(a6, struct LibDevBase *)base)
{	
	NewList(&base->usrHandles);
	InitSemaphore(&base->libsem);

	return base;
}

__SAVE_DS__ void __ASM__ libdev_cleanup(__REG__(a6, struct LibDevBase *)base)
{
	if (base->drvProc){
		Signal((struct Task*)base->drvProc, 1 << base->sigTerm);
	}
}

///////////////////////////////////////////////////////////////
//
// Start of library functions
//
//
//

__INLINE__ BYTE sendAndWait(struct LibDevBase *base, struct IOStdReq *std)
{
	PutMsg(base->drvPort, (struct Message *)std);
	return WaitIO((struct IORequest*)std);
}

__SAVE_DS__ APTR __ASM__ AllocateHandle (__REG__(a6, struct LibDevBase *)base)
{
	BOOL completedOK = FALSE ;
	struct UserMeshcore *usr = NULL;
	struct EventInfo info;
	
	if (!base->mesh){
		if (!startProcess(base)){
			return NULL;
		}
	}
	
	if (!(usr=AllocVec(sizeof(struct UserMeshcore), MEMF_PUBLIC | MEMF_CLEAR))){
		goto end;
	}
	usr->usrSignal = -1;
	
	if (!(usr->std = AllocVec(sizeof(struct IOStdReq), MEMF_PUBLIC | MEMF_CLEAR))){
		goto end;
	}

	if (!(usr->std->io_Message.mn_ReplyPort = CreateMsgPort())){
		goto end;
	}

	usr->std->io_Message.mn_Length = sizeof(struct IOStdReq) ;
	usr->std->io_Message.mn_Node.ln_Type = NT_MESSAGE;
	usr->std->io_Command = 0;
	usr->eventMask = 0xFFFFFFFF;
	if ((usr->usrSignal = AllocSignal(-1)) == -1){
		goto end;
	}
	usr->usrTask = FindTask(NULL);
	
	AddTail(&base->usrHandles, (struct Node*)usr);
	if (base->mesh->startupComplete){
		initEvent(&info, meshradio_startup, ok);
		// Signal that start up has completed
		meshEvent(base, base->mesh, &info);
	}
	completedOK = TRUE ;
	
end:
	if (!completedOK && usr){
		if (usr->usrSignal >= 0){
			FreeSignal(usr->usrSignal);
			usr->usrSignal = -1;
		}
		if (usr->std){
			if (usr->std->io_Message.mn_ReplyPort ){
				DeleteMsgPort(usr->std->io_Message.mn_ReplyPort);
			}
			FreeVec(usr->std);
			usr->std = NULL ;
		}
		FreeVec(usr);
		usr = NULL;
	}
	return usr;
}

__SAVE_DS__ VOID __ASM__ FreeHandle (__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	ObtainSemaphore(&base->libsem);
	if (usr){
		Remove((struct Node*)usr);
		if (IsListEmpty(&base->usrHandles)){
			// If this is the last handle open then close 
			// connection to radio.
			usr->std->io_Command = CMD_DISCONNECT;
			usr->std->io_Length = 0;
			ReleaseSemaphore(&base->libsem); // Release to unlock the processing on events
			sendAndWait(base, usr->std) ;
			ObtainSemaphore(&base->libsem); // lock again and complete
		}
		FreeSignal(usr->usrSignal);
		usr->usrSignal = -1;
		usr->usrTask = NULL;
		DeleteMsgPort(usr->std->io_Message.mn_ReplyPort);
		FreeVec(usr->std);
		usr->std = NULL ;
		FreeVec(usr);
	}
	ReleaseSemaphore(&base->libsem);
}

__SAVE_DS__ BOOL __ASM__ OpenSerial(__REG__(a3, APTR) handle, __REG__(a0, char*) deviceName, __REG__(d0, ULONG) unit, __REG__(d1, ULONG) baud, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	strcpy(usr->param.deviceName, deviceName);
	usr->param.unit = unit;
	usr->param.baud = baud;
	usr->std->io_Command = CMD_CONNECT;
	usr->std->io_Data = (APTR)&usr->param;
	usr->std->io_Length = sizeof(struct MeshcoreConnectParam);
	if (sendAndWait(base, usr->std) == 0){
		return TRUE ;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ CloseSerial(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_DISCONNECT;
	usr->std->io_Length = 0;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE ;
	}
	return FALSE;
}

// Connected to serial and data parsing
__SAVE_DS__ BOOL __ASM__ Connected(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	BOOL ret = base->initialised;
	
	if (ret){
		if (base->lastSerialError != 0){
			ret = FALSE;
		}

		if (base->status_bits & (1 << 10)){
			ret = FALSE ;
		}
		
		if (base->mesh->state == mesh_disconnected){
			ret = FALSE;
		}
	}
	
	return ret;
}

__SAVE_DS__ BOOL __ASM__ MuteEvent(__REG__(a3, APTR) handle, __REG__(d0, ULONG) event, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	if (usr){
		usr->eventMask &= ~(1 << event);
		return TRUE;
	}
	
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ HearEvent(__REG__(a3, APTR) handle, __REG__(d0, BYTE) event, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	if (usr){
		usr->eventMask |= 1 << event;
		return TRUE;
	}
	
	return FALSE;
}

__SAVE_DS__ ULONG __ASM__ GetEvents(__REG__(a3, APTR) handle, __REG__(d0, BOOL) clear, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	ULONG events = 0, i;
	
	if (usr){
		events = usr->events & usr->eventMask ;
		if (clear){
			for(i=0; i<MAX_EVENTS;i++){
				if (events & (1 << i)){
					memset(&usr->eventInfo[i],0,sizeof(struct EventInfo));
				}
			}
			usr->events = 0;
		}
	}
	
	return events;
}

__SAVE_DS__ ULONG __ASM__ GetEventInfo(__REG__(a3, APTR) handle, __REG__(d0, BYTE) event, __REG__(a1, struct EventInfo*) info, __REG__(d1, BOOL) clear, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	ULONG events = 0;
	
	if (usr){
		events = usr->events;
		if (event <= MAX_EVENTS){
			*info = usr->eventInfo[event];
			if (clear){
				usr->events &= ~(1 << event);
				memset(&usr->eventInfo[event],0,sizeof(struct EventInfo));
			}
		}else{
			// Error, cannot populate this info as out of range
			memset(info,0,sizeof(struct EventInfo));
		}
	}
	
	return events;
}

__SAVE_DS__ UWORD __ASM__ NewContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(a1, struct MeshContactInfo*) info, __REG__(d1, UWORD) contacts, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_SEARCHCONTACT;
	usr->std->io_Length = sizeof(struct MeshContactInfo) * contacts;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = time;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshContactInfo));
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ NewMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d2, UWORD) messages, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_SEARCHMESSAGE;
	usr->std->io_Length = sizeof(struct MeshMessageInfo) * messages;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = id;
	usr->std->io_Data = info;
	if (channelID < 0){
		channelID = 0xFFFFFFFF;
	}
	usr->std->io_Unit = (struct Unit*)channelID;
	
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshMessageInfo) );
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ NextContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(d1, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(d2, UWORD) contacts, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_NEXTCONTACT;
	usr->std->io_Length = sizeof(struct MeshContactInfo) * contacts;
	usr->std->io_Actual = recno;
	usr->std->io_Offset = time;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshContactInfo));
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ NextMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(d2, ULONG) recno, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d3, UWORD) messages, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_NEXTMESSAGE;
	usr->std->io_Length = sizeof(struct MeshMessageInfo) * messages;
	usr->std->io_Actual = recno;
	usr->std->io_Offset = id;
	usr->std->io_Data = info;
	if (channelID < 0){
		channelID = 0xFFFFFFFF;
	}
	usr->std->io_Unit = (struct Unit*)channelID;
	
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshMessageInfo));
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ GetContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_GETCONTACT;
	usr->std->io_Length = sizeof(struct MeshContactInfo);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = recno;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return 1;
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ GetMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) recno, __REG__(d1, ULONG) channelid, __REG__(a1, struct MeshMessageInfo*) info, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_GETMESSAGE;
	usr->std->io_Length = sizeof(struct MeshMessageInfo);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = recno;
	usr->std->io_Unit = (struct Unit*)channelid;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return 1;
	}
	return 0;
}

__SAVE_DS__ BYTE __ASM__ GetSignal(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	if (usr){
		return usr->usrSignal;
	}
	return -1;
}

__SAVE_DS__ struct MeshChannel* __ASM__ GetChannel(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) id, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshcoreChannel *chan;
	struct MeshChannel *ret = NULL;
	
	if (usr){
		// Critical section around shared linked list in meshcore
		ObtainSemaphore(&base->libsem);
		
		if ((chan=getChannel(base->mesh, id))){
			usr->tmpChannelInf.channel_idx = chan->channel_idx;
			memcpy(usr->tmpChannelInf.name, chan->name,32);
			memcpy(usr->tmpChannelInf.secret, chan->secret,16);
			ret = &usr->tmpChannelInf;
		}
		ReleaseSemaphore(&base->libsem);
	}
	return ret;
}

__SAVE_DS__ BOOL __ASM__ MessageToChannel(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) channelID, __REG__(a1, char*) message, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_SENDCHANNELMESSAGE;
	usr->std->io_Length = strlen(message);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Unit = (struct Unit *)channelID;
	usr->std->io_Data = message;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ struct MeshcoreDevice* __ASM__ GetDeviceInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshcoreDevice *ret = NULL;
	
	if (usr){
		// Critical section around shared data
		ObtainSemaphore(&base->libsem);
		
		usr->deviceinf = base->mesh->devicecfg;
		ret = &usr->deviceinf ;
		ReleaseSemaphore(&base->libsem);
	}
	return ret;
}

__SAVE_DS__ struct MeshcoreRadio* __ASM__ GetRadioInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshcoreRadio *ret = NULL;
	
	if (usr){
		// Critical section around data from meshcore
		ObtainSemaphore(&base->libsem);
		
		usr->radioinf = base->mesh->radiocfg;
		ret = &usr->radioinf ;
		ReleaseSemaphore(&base->libsem);
	}
	return ret;
}

__SAVE_DS__ struct MeshcoreConnectParam* __ASM__ GetSerialInfo(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_GETSERIALINFO;
	usr->std->io_Length = sizeof(struct MeshcoreConnectParam);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &usr->param;
	if (sendAndWait(base, usr->std) == 0){
		return &usr->param;
	}
	return NULL;
}

__SAVE_DS__ BOOL __ASM__ SetRadioHashChannel(__REG__(a3, APTR) handle, __REG__(a1, char*) hashchan, __REG__(a6, struct LibDevBase *)base)
{
	struct MeshcoreChannel chaninf;
	ULONG hash[8];
	
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	memset(&chaninf, 0, sizeof(struct MeshcoreChannel));
	strcpy(chaninf.name, hashchan);
	sha256(hashchan, strlen(hashchan), hash);
	memcpy(chaninf.secret, hash, 16);
	
	usr->std->io_Command = CMD_SETCHANNEL;
	usr->std->io_Length = sizeof(struct MeshcoreChannel);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &chaninf;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ SetRadioChannel(__REG__(a3, APTR) handle, __REG__(a1, char*) name, __REG__(a2, UBYTE*) pk, __REG__(a6, struct LibDevBase *)base)
{
	struct MeshcoreChannel chaninf;
	
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	memset(&chaninf, 0, sizeof(struct MeshcoreChannel));
	strcpy(chaninf.name, name);
	memcpy(chaninf.secret, pk, 16);
	
	usr->std->io_Command = CMD_SETCHANNEL;
	usr->std->io_Length = sizeof(struct MeshcoreChannel);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &chaninf;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ DeleteRadioChannel(__REG__(a3, APTR) handle, __REG__(d1, UBYTE) idx, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;

	usr->std->io_Command = CMD_DELETECHANNEL;
	usr->std->io_Length = 1;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = (void*)idx;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ SendAdvert(__REG__(a3, APTR) handle, __REG__(d1, BOOL) flood, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;

	if (!base->mesh->startupComplete){
		return FALSE;
	}
	usr->std->io_Command = CMD_ADVERT;
	usr->std->io_Length = sizeof(BOOL);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = (void*)flood;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ MessageToDirect(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pkprefix, __REG__(a1, char*) message, __REG__(a6, struct LibDevBase *)base)
{
	struct MeshDirectMessage msg;
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	msg.message = message;
	msg.pkprefix = pkprefix;
	
	usr->std->io_Command = CMD_SENDDIRECTMESSAGE;
	usr->std->io_Length = sizeof(struct MeshDirectMessage);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Unit = NULL;
	usr->std->io_Data = &msg;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ ContactInRadio(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pk, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	usr->std->io_Command = CMD_CONTACTINRADIO;
	usr->std->io_Length = 32;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Unit = NULL;
	usr->std->io_Data = pk;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ GetContactInfoByPK(__REG__(a3, APTR) handle, __REG__(a0, UBYTE*) pk, __REG__(a1, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	memcpy(info->pk, pk, 32);
	usr->std->io_Command = CMD_GETCONTACTBYPK;
	usr->std->io_Length = sizeof(struct MeshContactInfo);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ AddContactToRadio(__REG__(a3, APTR) handle, __REG__(a0, struct MeshContactInfo*) info, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	usr->std->io_Command = CMD_ADDCONTACT;
	usr->std->io_Length = sizeof(struct MeshContactInfo);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ RemoveContactFromRadio(__REG__(a3, APTR) handle, __REG__(a0, char*) pk, __REG__(d0, BOOL) onlyFromRadio, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	usr->std->io_Command = CMD_REMOVECONTACT;
	usr->std->io_Length = 32;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = onlyFromRadio?0:1;
	usr->std->io_Data = pk;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ UpdateIdentity(__REG__(a3, APTR) handle, __REG__(a0, char*) name, __REG__(d1, BOOL) locationInAdvert, __REG__(d2, LONG) lat, __REG__(d3, LONG) lon, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshRadioIdentity id;
	
	id.name = name;
	id.locationInAdvert = locationInAdvert;
	id.lon = lon;
	id.lat = lat;
	
	usr->std->io_Command = CMD_UPDATEIDENTITY;
	usr->std->io_Length = sizeof(struct MeshRadioIdentity);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &id;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ SetRadioParams(__REG__(a3, APTR) handle, __REG__(d0, ULONG) freq, __REG__(d1, ULONG) bw, __REG__(d2, UBYTE) sf, __REG__(d3, UBYTE) cr, __REG__(d4, BOOL) repeat, __REG__(d5, UBYTE) power, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshRadioParams params;
	
	params.freq = freq;
	params.bw = bw;
	params.sf = sf;
	params.cr = cr;
	params.power = power;
	params.repeat = repeat;
	
	usr->std->io_Command = CMD_UPDATERADIOPARAMS;
	usr->std->io_Length = sizeof(struct MeshRadioParams);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &params;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ UpdateContactConfig(__REG__(a3, APTR) handle, __REG__(d0, BOOL) autoadd, __REG__(d1, UBYTE) configBits, __REG__(d2, BYTE) maxhops, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshContactConfig config;
	
	config.autoadd = autoadd;
	config.bits = configBits;
	config.maxhops = maxhops;
	
	usr->std->io_Command = CMD_UPDATECONTACTCONFIG;
	usr->std->io_Length = sizeof(struct MeshContactConfig);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &config;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ struct MeshcoreAutoAdd* __ASM__ GetAutoAddConfig(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshcoreAutoAdd *ret = NULL;
	
	if (usr){
		// Critical section around data from meshcore
		ObtainSemaphore(&base->libsem);
		
		usr->autoaddcfg = base->mesh->autoaddcfg;
		ret = &usr->autoaddcfg ;
		ReleaseSemaphore(&base->libsem);
	}
	return ret;
}

__SAVE_DS__ BOOL __ASM__ UpdateHashMode(__REG__(a3, APTR) handle, __REG__(d0, UBYTE) hashsize, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	
	usr->std->io_Command = CMD_UPDATEHASHSIZE;
	usr->std->io_Length = 0;
	usr->std->io_Actual = 0;
	usr->std->io_Offset = hashsize;
	usr->std->io_Data = NULL;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ BOOL __ASM__ SetFloodScope(__REG__(a3, APTR) handle, __REG__(a0, char*) name, __REG__(a1, UBYTE*) key, __REG__(d2, BYTE) maxhops, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshFloodScope config;
	ULONG hash[8]; // create region hash from name, otherwise use key parameter
	char hashname[32]; // region name with hash prefix
	
	config.name = name;
	if (key){
		config.key = key;
	}else{
		hashname[0] = '#';
		strncpy(&hashname[1], name, 30);
		sha256(hashname, strlen(hashname), hash);
		config.key = (UBYTE*)&hash;
	}
	
	usr->std->io_Command = CMD_SETFLOODSCOPE;
	usr->std->io_Length = sizeof(struct MeshFloodScope);
	usr->std->io_Actual = 0;
	usr->std->io_Offset = 0;
	usr->std->io_Data = &config;
	if (sendAndWait(base, usr->std) == 0){
		return TRUE;
	}
	return FALSE;
}

__SAVE_DS__ struct MeshcoreFloodScope* __ASM__ GetFloodScope(__REG__(a3, APTR) handle, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	struct MeshcoreFloodScope *ret = NULL;
	
	if (usr){
		// Critical section around data from meshcore
		ObtainSemaphore(&base->libsem);
		
		usr->floodscope = base->mesh->floodcfg;
		ret = &usr->floodscope ;
		ReleaseSemaphore(&base->libsem);
	}
	return ret;
}

__SAVE_DS__ UWORD __ASM__ PrevContactInfo(__REG__(a3, APTR) handle, __REG__(d0, ULONG) time, __REG__(d1, ULONG) recno, __REG__(a1, struct MeshContactInfo*) info, __REG__(d2, UWORD) contacts, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_PREVCONTACT;
	usr->std->io_Length = sizeof(struct MeshContactInfo) * contacts;
	usr->std->io_Actual = recno;
	usr->std->io_Offset = time;
	usr->std->io_Data = info;
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshContactInfo));
	}
	return 0;
}

__SAVE_DS__ UWORD __ASM__ PrevMessageInfo(__REG__(a3, APTR) handle, __REG__(d0, LONG) channelID, __REG__(d1, ULONG) id, __REG__(d2, ULONG) recno, __REG__(a1, struct MeshMessageInfo*) info, __REG__(d3, UWORD) messages, __REG__(a6, struct LibDevBase *)base)
{
	struct UserMeshcore *usr = (struct UserMeshcore*)handle;
	usr->std->io_Command = CMD_PREVMESSAGE;
	usr->std->io_Length = sizeof(struct MeshMessageInfo) * messages;
	usr->std->io_Actual = recno;
	usr->std->io_Offset = id;
	usr->std->io_Data = info;
	if (channelID < 0){
		channelID = 0xFFFFFFFF;
	}
	usr->std->io_Unit = (struct Unit*)channelID;
	
	if (sendAndWait(base, usr->std) == 0){
		return (UWORD)(usr->std->io_Actual / sizeof(struct MeshMessageInfo));
	}
	return 0;
}