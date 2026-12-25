 /*
 * Product:     Amiga Meshcore library
 * File:        meshcore.c
 * Description: meshcore library functions
 * Changes:     v1.0 Amiga Meshcore library for Amiga OS 3
 *              v1.1 Configuration fixes with more functions and dedicated radiocfg module
 *                   Async queue would loop forever as it wasn't progressing to next command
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

#include <proto/exec.h>
#include "meshcore.h"
#include "compatibility.h"
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "meshcore_defines.h"
#include "events.h"
#include "command.h"
#include "channel.h"
#include "serialise.h"
#include "radiocfg.h"

#ifdef _DEBUG
	#include <stdarg.h>
	#include <stdio.h>
#endif

#ifndef FNSIZE
#define FNSIZE 108	/* maximum file node size      - DOS limit */
#endif

#ifndef FMSIZE
#define FMSIZE 256	/* maximum file name size      - DOS limit */
#endif

#ifndef FESIZE
#define FESIZE 32	/* maximum file extension size - arbitrary */
#endif

#define MiniDBBase root->libminiDB

#define MESHULONG(x,o) ((x[o+3] << 24) | (x[o+2] << 16) | (x[o+1] << 8) | x[o])

#define WORD_BYTE_SWAP(W) (((W >> 8) & 0x00FF) | ((W << 8) & 0xFF00))
#define LONG_BYTE_SWAP(L) (((L >> 24) & 0x000000FF) | ((L >> 8) & 0x0000FF00) | ((L << 8) & 0x00FF0000) | ((L << 24) & 0xFF000000))

#ifdef _DEBUG
void bug(struct Meshcore *root, char *format, ...)
{
	struct Library *DOSBase = root->dosbase;
	char dbg_buff[1024];
	va_list args;
    va_start(args, format);
	
	vsprintf(dbg_buff, format, args);
	dbg_buff[1023] = '\0';
	
	FPuts(root->fdbg, dbg_buff);
}
#endif

static void meshcoreRadioDisconnect(struct Meshcore *root, enum meshcore_return code)
{
	struct EventInfo info;
	
	root->state = mesh_disconnected;
	root->startupComplete = FALSE ;
	
	// Flush command queue
	MESH_Reset_Queue(&root->qcmd);
	
	// Flush async queue
	MESH_Reset_Queue(&root->qasynccmd);
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_disconnect, code);
		root->interface.fnEvent(root->interface.context, root, &info);
	}
}

static void handleError(struct Meshcore *root, enum meshcore_return code)
{

	if (!isMeshcoreOK(code)){

		root->lastErr = code;
		root->lastErrTime = root->lastEpochTime;
		root->lastErrState = root->state ;
		D(bug(root, "handleError: code %d\n", code));

		if (isMeshcoreStopError(code) || (!root->startupComplete && code == cmd_timeout)){
			meshcoreRadioDisconnect(root, code);
		}
	}
}

static void meshcoreSetParserState(struct Meshcore *root, enum meshcore_parser_state new)
{
	switch(new){
		case framesync:
			break;
		case framelength:
			root->frameLength = 0;
			root->byteCount = 0;
			break;
		case framedata:
			root->frameIndex = 0;
			break;
		default:
			break;
	}
	root->parserState = new;
}

static enum meshcore_return meshcoreSend(struct Meshcore *root, UBYTE *frame, UWORD length)
{
	UBYTE serialFrameLimiter[] = {'<', 0x00, 0x00};
	if (root->interface.fnToRadio){
		D(bug(root, "meshcoreSend: sending frame 0x%02X length %u\n", frame[0], length));
		if (root->type == companion_serial || root->type == companion_ip){
			serialFrameLimiter[1] = (UBYTE)(length & 0x00FF);
			serialFrameLimiter[2] = (UBYTE)((length & 0xFF00) >> 8);
			root->interface.fnToRadio(root->interface.context, serialFrameLimiter, 3);
		}
		return root->interface.fnToRadio(root->interface.context, frame, length);
	}
	return oknull;
}

static enum meshcore_return idleProcessing(struct Meshcore *root)
{
	struct MeshCommand *cmd;
	enum meshcore_return ret = ok;
	
	// If no command active then pull one from queue
	if (!root->activeCmd){
		//D(bug(root, "idleProcessing: Looking for work. DB mem in use %u\n", MDBGetMemUse(NULL)));
		// Check queue
		if ((cmd=(struct MeshCommand*)MESH_Queue_Next(&root->qcmd,NULL))){
			root->state = cmd->entryState;
			root->activeCmd = cmd;
			cmd->startedTime = root->lastEpochTime ;
			if (cmd->fnInit){
				cmd->fnInit(root, cmd);
			}
			D(bug(root, "idleProcessing: New command 0x%02X from queue at time 0x%08X\n", MeshCommandCode(cmd), cmd->startedTime));
			ret = meshcoreSend(root, cmd->frame, cmd->length);
		}
	}else{ // Current active command, check timeout
		cmd = root->activeCmd;
		if (root->lastEpochTime > cmd->startedTime + cmd->timeout){
			if (cmd->retries == 0){
				D(bug(root, "idleProcessing: Command 0x%02X timed out. Created time 0x%08X\n", MeshCommandCode(cmd), cmd->startedTime));
				if (cmd->fnFail){
					cmd->fnFail(root, cmd);
				}
				root->activeCmd = NULL;
				MESH_Remove_Item(&root->qcmd, (struct Node*)cmd);
				handleError(root, cmd_timeout);
			}else{
				--cmd->retries;
				cmd->startedTime = root->lastEpochTime ;
				// Retry command
				D(bug(root, "idleProcessing: Retry command 0x%02X time 0x%08X\n", cmd->frame[0], cmd->startedTime));
				ret = meshcoreSend(root, cmd->frame, cmd->length);
			}
		}
	}
	
	// Handle asynchronous commands waiting for a response
	cmd = NULL;
	//D(bug(root, "idleProcessing: current time %u sec\n", root->lastEpochTime));
	while (cmd=(struct MeshCommand*)MESH_Queue_Next(&root->qasynccmd,(struct Node*)cmd)){
		//D(bug(root, "idleProcessing: Async command 0x%02X waiting in queue from %u sec, timeout at %u sec\n", MeshCommandCode(cmd), cmd->startedTime, cmd->timeout));
		if (root->lastEpochTime > cmd->startedTime + cmd->timeout){
			if (cmd->retries == 0){
				D(bug(root, "idleProcessing: Async command 0x%02X time out. Created time 0x%08X\n", MeshCommandCode(cmd), cmd->startedTime));
				if (cmd->fnFail){
					cmd->fnFail(root, cmd);
				}
				MESH_Remove_Item(&root->qasynccmd, (struct Node*)cmd);
			}else{
				--cmd->retries;
				cmd->startedTime = root->lastEpochTime ;
				// Retry command
				D(bug(root, "idleProcessing: Async command 0x%02X retry. Created time 0x%08X\n", MeshCommandCode(cmd), cmd->startedTime));
				ret = meshcoreSend(root, cmd->frame, cmd->length);
			}
		}
	}		

	return ret;
}

// Received data from parser
static enum meshcore_return meshcoreReceive(struct Meshcore *root)
{
	enum meshcore_return ret = ok;
	UWORD i=0;
	UBYTE commandID;
	// Check if we have data, otherwise return
	// and note null data
	if (root->frameLength == 0){
		return oknull;
	}
	
	D(bug(root, "meshcoreReceive: Data 0x%02X received from radio, length %u\n", MeshCommandCode(root), root->frameLength));
	
	// does this packet relate to ongoing command? 
	// check received packet for expected responses and change state.
	if (root->activeCmd){
		for(;i < root->activeCmd->transitionCount && i < MESHCORE_MAX_TRANSITIONS;i++){
			if(root->activeCmd->transitions[i].responseCode == MeshCommandCode(root)){
				
				D(bug(root, "meshcoreReceive: Transition identified - "));
				// Update global state to reflect response code
				root->state = root->activeCmd->transitions[i].newState;

				// Is there a transition function to run?
				if (root->activeCmd->transitions[i].fnDoCmd){
					ret = root->activeCmd->transitions[i].fnDoCmd(root, root->activeCmd, root->activeCmd->transitions[i].responseCode);
					if (!isMeshcoreOK(ret)){
						handleError(root, ret);
					}
				}

				// Should the command remain in the queue or complete and remove.
				if (root->activeCmd->transitions[i].persist){
					D(bug(root, "persistant\n"));
					root->activeCmd->startedTime = root->lastEpochTime; // bump time to prevent timeout
				}else{
					// Remove command, this is now complete
					D(bug(root, "complete\n"));
					MESH_Remove_Item(&root->qcmd, (struct Node*)root->activeCmd);
					root->activeCmd = NULL;
				}
				break;
			}
		}
	}
	
	if (root->startupComplete){
		// Handle all of the push commands here:
		commandID = MeshCommandCode(root);
		// Using the first and last push command codes (they are sequential from 0x80 = PUSH_CODE_ADVERT up to PUSH_CODE_CONTACTS_FULL)
		if (commandID >= PUSH_CODE_ADVERT && commandID <= PUSH_CODE_CONTACTS_FULL){
			D(bug(root, "meshcoreReceive: 0x%02X code is a push command\n", commandID));
			// Moved function array table to use this switch case instead due to
			// SAS/C optimiser just forgetting this code entirely (may be due to table existing globally)
			switch(commandID){
				case PUSH_CODE_ADVERT: onPushCodeAdvert(root);break;
				case PUSH_CODE_PATH_UPDATED: onPathUpdated(root);break;
				case PUSH_CODE_SEND_CONFIRMED: onSendConfirmed(root);break;
				case PUSH_CODE_MSG_WAITING: onMessageWaiting(root);break;
				case PUSH_CODE_NEW_ADVERT: onPushNewAdvert(root);break;
				default: break;
			}
		}
	}
	
	return ret;
}

// Callback function for use with miniDB library
__SAVE_DS__ void libMDBfn(char *dbname, char type, ULONG id, char *data, LONG code, void *ctx)
{
	struct Meshcore *root = ctx;
}

static enum meshcore_return loadStartSequence(struct Meshcore *root)
{
	struct MeshCommand *command;
	enum meshcore_return ret = ok;
	UBYTE startCmd[] = {CMD_APP_START, 0, 0,0,0,0,0,0,'A','m','i','g','a'}; // TO DO - allow config of client name
	UBYTE queryCmd[] = {CMD_DEVICE_QUERY, MESHCORE_APP_SUPPORTED_VERSION}; // 
	UBYTE timeCmd[] = {CMD_SET_DEVICE_TIME, 0,0,0,0}; // 
	UBYTE contactsCmd[] = {CMD_GET_CONTACTS};
	UBYTE channelCmd[] = {CMD_GET_CHANNEL, 0};
	UBYTE syncmessageCmd[] = {CMD_SYNC_NEXT_MESSAGE};

	D(bug(root, "loadStartSequence: loading startup\n"));
	//////////////////////////////////////
	//
	// CMD_APP_START
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, startCmd, sizeof(startCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_SELF_INFO, mesh_idle, FALSE, doSelfInfoProcessing);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	//////////////////////////////////////
	//
	// CMD_DEVICE_QUERY
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, queryCmd, sizeof(queryCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_DEVICE_INFO, mesh_idle, FALSE, doDeviceInfoProcessing);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	//////////////////////////////////////
	//
	// CMD_SET_DEVICE_TIME
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, timeCmd, sizeof(timeCmd), root->lastEpochTime);
	command->fnInit = fnDeviceTimeCmd;
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, NULL);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	/////////////////////////////////////
	//
	// CMD_GET_AUTOADD_CONFIG 
	//
	if ((ret=meshcoreGetAutoAddConfig(root)) != ok){
		return ret;
	}
	
	/////////////////////////////////////
	//
	// CMD_GET_DEFAULT_FLOOD_SCOPE  
	//
	if ((ret=meshcoreGetFloodScope(root)) != ok){
		return ret;
	}
	
	//////////////////////////////////////
	//
	// CMD_GET_CONTACTS
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, contactsCmd, sizeof(contactsCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_CONTACTS_START, mesh_idle, TRUE, doContactProcessingStart);
	addTransition(command, RESP_CODE_CONTACT, mesh_idle, TRUE, doContactProcessing);
	addTransition(command, RESP_CODE_END_OF_CONTACTS, mesh_idle, FALSE, doContactProcessingEnd);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	//////////////////////////////////////
	//
	// CMD_GET_CHANNEL 0
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, channelCmd, sizeof(channelCmd), root->lastEpochTime);
	command->fnInit = fnScanAllChannelsCmd; // small cheat to scan all channels
	addTransition(command, RESP_CODE_CHANNEL_INFO, mesh_idle, FALSE, doChannelProcessing);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	//////////////////////////////////////
	//
	// CMD_SYNC_NEXT_MESSAGE
	//
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, syncmessageCmd, sizeof(syncmessageCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_NO_MORE_MESSAGES, mesh_idle, FALSE, doExitStartup);
	addTransition(command, RESP_CODE_CONTACT_MSG_RECV, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CONTACT_MSG_RECV_V3, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_MSG_RECV, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_MSG_RECV_V3, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_DATA_RECV, mesh_idle, FALSE, doDataProcessing);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

static BOOL createENV(struct Meshcore *root)
{
	char buf[FMSIZE], *p;
	BPTR lock ;
	BOOL terminate = FALSE;
	struct Library *DOSBase = root->dosbase;
	
	if (!root->dosbase){
		return FALSE ;
	}
	
	strncpy(buf, MESHCORE_DB_ROOT, FMSIZE-1);

	for (p=buf; !terminate; p++){
		switch (*p){
			case '\0':
				terminate = TRUE ;
			case '/':
				*p = '\0';
				if ((lock=CreateDir(buf))){
					UnLock(lock);
				}else{
					if (IoErr() != ERROR_OBJECT_EXISTS){
						return FALSE;
					}
				}
				if (!terminate){
					*p = '/';
				}
				break;
			default:
				break;
				
		}
	}
	return TRUE ;
}

///////////////////////////////////
// Public functions
//

enum meshcore_return meshcoreInit(struct Meshcore *root, enum meshcore_type type, struct MeshcoreInterface *intfns)
{
	enum meshcore_return ret = ok;
	struct ExecBase *SysBase = 0;
#ifdef _DEBUG
	struct Library *DOSBase = NULL;
#endif
	
	memset(root, 0, sizeof(struct Meshcore));
	root->state = mesh_disconnected;
	root->parserState = framesync;
	root->type = type;
	if (intfns){
		root->interface = *intfns;
	}
	
	if (!(root->dosbase=OpenLibrary("dos.library", 36))){
		ret = resource_error;
		goto exit;
	}
	
	// Can call here as we just need the DOSBase allocating
	if (!createENV(root)){
		ret = io_error;
		goto exit;
	}
	
	SysBase = *(struct ExecBase **)4;
	
	root->libminiDB=OpenLibrary("minidb.library",0);
	if (!root->libminiDB){
		ret = resource_error;
		goto exit;
	}
#ifdef _DEBUG
	DOSBase = root->dosbase;

	root->fdbg = Open("VNC:10/10/620/200/MeshLib (Meshing)/AUTO/CLOSE/WAIT", MODE_NEWFILE);
#endif
	
	// Open DBs to check they work
	if (!MDBCreateDB(MESHCORE_CONTACT_DB, MESHCORE_CONTACT_DB_SPEC)){
		ret = db_error;
		goto exit;
	}
	if (!MDBCreateDB(MESHCORE_MESSAGEGENERAL_DB, MESHCORE_MESSAGE_DB_SPEC)){
		ret = db_error;
		goto exit;
	}
	if (!MDBCreateDB(MESHCORE_MESSAGEDATA_DB, MESHCORE_DATA_DB_SPEC)){ 
		ret = db_error;
		goto exit;
	}
	
	root->tmpDBcontactLen = MDBGetRecordSize(MESHCORE_CONTACT_DB);
	if (!(root->tmpDBcontact=(char*)AllocVec(root->tmpDBcontactLen, MEMF_ANY | MEMF_CLEAR))){
		ret = memory_error;
		goto exit;
	}
	
	root->tmpDBmessageLen = MDBGetRecordSize(MESHCORE_MESSAGEGENERAL_DB);
	if (!(root->tmpDBmessage=(char*)AllocVec(root->tmpDBmessageLen, MEMF_ANY | MEMF_CLEAR))){
		ret = memory_error;
		goto exit;
	}
	
	root->tmpDBdataLen = MDBGetRecordSize(MESHCORE_MESSAGEDATA_DB);
	if (!(root->tmpDBdata=(char*)AllocVec(root->tmpDBdataLen, MEMF_ANY | MEMF_CLEAR))){
		ret = memory_error;
		goto exit;
	}
	
	// Allocate memory for queue
	if (!MESH_Initialise_Pool_Queue(&root->qpool, sizeof(struct MeshCommand), MESHCORE_CMD_QUEUE_LEN)){
		ret = memory_error;
		goto exit;
	}
	// Set 1/2 of the pool mem to this command queue
	MESH_Initialise_Queue(&root->qpool, &root->qcmd, MESHCORE_CMD_QUEUE_LEN/2);
	
	//Set remaining 1/2 of the pool mem for the aync message queue
	MESH_Initialise_Queue(&root->qpool, &root->qasynccmd, MESHCORE_CMD_QUEUE_LEN/2);

exit:
	if(ret != ok){
		meshcoreFree(root);
	}
	return ret;
}

enum meshcore_return meshcoreConnect(struct Meshcore *root, BOOL force)
{
	enum meshcore_return ret = ok;
	
	if (root->state == mesh_disconnected || force){
		
		// Flush command queue
		MESH_Reset_Queue(&root->qcmd);
		
		// Flush async queue
		MESH_Reset_Queue(&root->qasynccmd);
		
		root->startupComplete = FALSE;
		
		if (root->interface.fnEpochTime){
			root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
		}

		ret = loadStartSequence(root);
		if (!isMeshcoreOK(ret)){
			return ret;
		}
		root->state = mesh_idle;
	}
	return ret;
}

void meshcoreDisconnect(struct Meshcore *root)
{
	meshcoreRadioDisconnect(root, ok);
}

enum meshcore_return meshcoreGetContact(struct Meshcore *root, UBYTE *pk)
{
	struct MeshCommand *command;
	ULONG deliverytime ;
	UBYTE advertCmd[33] = {CMD_GET_CONTACT_BY_KEY,0};
	
	// Get the time from the system
	if (root->interface.fnEpochTime){
		root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
	}
	
	// Queue new request to send advert
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	memcpy(&advertCmd[1], pk, 32);
	
	initCommand(command, advertCmd, sizeof(advertCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_CONTACT, mesh_idle, FALSE, doContactInfo);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doContactInfo);
	
	return ok;
}

enum meshcore_return meshcoreAdvert(struct Meshcore *root, BOOL flood)
{
	struct MeshCommand *command;
	ULONG deliverytime ;
	UBYTE advertCmd[2] = {CMD_SEND_SELF_ADVERT,0};
	if (flood){
		advertCmd[1] = 1;
	}
	
	// Get the time from the system
	if (root->interface.fnEpochTime){
		root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
	}
	
	// Queue new request to send advert
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, advertCmd, sizeof(advertCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, NULL);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

enum meshcore_return meshcoreSendText(struct Meshcore *root, UBYTE *pk, char *message)
{
	struct MeshCommand *command;
	ULONG deliverytime ;
	UWORD messLen;
	UBYTE messageCmd[MESHCORE_MAX_MESSAGE_LEN+14] = {CMD_SEND_TXT_MSG,TXT_TYPE_PLAIN,3}; // 3 retries
	
	if(root->state == mesh_disconnected){
		return app_disconnected;
	}
	// Get length of text and truncate to allowed length (this is destructive of original message)
	messLen = strlen(message);
	if (messLen > MESHCORE_MAX_MESSAGE_LEN-1){
		message[MESHCORE_MAX_MESSAGE_LEN-1] = '\0';
		messLen = MESHCORE_MAX_MESSAGE_LEN-1;
	}
	
	// Get the time from the system
	if (root->interface.fnEpochTime){
		root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
	}
	deliverytime = LONG_BYTE_SWAP(root->lastEpochTime);
	memcpy(messageCmd+3, &deliverytime, sizeof(ULONG));
	
	// Copy PK prefix
	memcpy(messageCmd+7, pk, 6);
	
	// Copy message with final terminator
	memcpy(messageCmd+13, message, messLen+1);
	
	// Queue new request to pull fresh contacts from radio
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, messageCmd, sizeof(messageCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doPacketSent); // Not sure if this is needed
	addTransition(command, RESP_CODE_SENT, mesh_idle, FALSE, doPacketSent);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	command->fnFail = doSendDirectFailed;
	
	return ok;
	
}

enum meshcore_return meshcoreSendChannelText(struct Meshcore *root, UBYTE channelID, char *message)
{
	struct MeshCommand *command;
	ULONG deliverytime ;
	UWORD messLen;
	UBYTE messageCmd[MESHCORE_MAX_MESSAGE_LEN+8] = {CMD_SEND_CHANNEL_TXT_MSG,TXT_TYPE_PLAIN,0,0,0,0,0};
	
	if(root->state == mesh_disconnected){
		return app_disconnected;
	}
	// Get length of text and truncate to allowed length (this is destructive of original message)
	messLen = strlen(message);
	if (messLen > MESHCORE_MAX_MESSAGE_LEN-1){
		message[MESHCORE_MAX_MESSAGE_LEN-1] = '\0';
		messLen = MESHCORE_MAX_MESSAGE_LEN-1;
	}
	
	// Get the time from the system
	if (root->interface.fnEpochTime){
		root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
	}
	
	messageCmd[2] = channelID;
	
	deliverytime = LONG_BYTE_SWAP(root->lastEpochTime);
	memcpy(messageCmd+3, &deliverytime, sizeof(ULONG));
	
	// Copy message with final terminator
	memcpy(messageCmd+7, message, messLen+1);
	
	// Queue new request to pull fresh contacts from radio
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, messageCmd, sizeof(messageCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doChannelTxtMessageSent);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	return ok;
}

enum meshcore_return meshcoreRemoveContact(struct Meshcore *root, UBYTE *pk, BOOL deleteAll)
{
	struct MeshCommand *command;
	char hex[66];
	struct EventInfo info;
	UBYTE cmd[33] = {CMD_REMOVE_CONTACT}; 
	int ret ;
	
	if (deleteAll){
		if (serialByteToHex(hex, pk, 32) > 0){
			if (MDB_ISSTOP_RET(ret=MDBDelete(MESHCORE_CONTACT_DB,2,hex))){
				D(bug(root, "meshcoreRemoveContact: database stop error %d\n", ret));
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_contact, db_error);
					info.pklen = 32;
					memcpy(info.pk, pk, 32);
					root->interface.fnEvent(root->interface.context, root, &info);
				}
				return db_error;
			}
		}
		
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_contact, okdeleted);
			info.key = 0; // don't know what the last mod time will be
			info.pklen = 32;
			memcpy(info.pk, pk, 32);
			D(bug(root, "meshcoreRemoveContact: eventing contact %d (flag 0x%08X), key %u\n", meshradio_contact, 1 << meshradio_contact, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}

	memcpy(&cmd[1], pk, 32);
	
	// Queue new request to pull fresh contacts from radio
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, cmd, sizeof(cmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doContactRemove);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
		
}

enum meshcore_return meshcoreAddUpdateContact(struct Meshcore *root, struct MeshContactInfo *contact, BOOL toRadio)
{
	struct MeshCommand *command;
	char hex[66];
	struct EventInfo info;
	UBYTE cmd[144] = {CMD_ADD_UPDATE_CONTACT}; // don't include lastmod
	UBYTE *data;
	ULONG bswap;
	int ret;
	BOOL update = FALSE ;
	// Convert MeshContactInfo to DB string with zero index id for new insert
	// Specifiers are big endian as the data originates from the DB or from client app.
	char fmt[] = "#0:p4:x32:Ub3:Xb:Ub3:p1:c64:c32:Ul10:Dl10:Dl10:Ul10"; 
	
	data = (UBYTE*)contact;
	data += sizeof(struct MeshObjInfo);
	serialiseData(root->tmpDBcontact, root->tmpDBcontactLen, fmt, data, sizeof(struct MeshContactInfo)-sizeof(struct MeshObjInfo));

	// Don't add if contact is already provided with a DB ID in struct
	if (contact->id == 0){
		if (MDB_ISSTOP_RET(ret=MDBAdd(MESHCORE_CONTACT_DB,root->tmpDBcontact))){
			D(bug(root, "meshcoreAddUpdateContact: database stop error %d\n", ret));
			if (root->interface.fnEvent){
				initEvent(&info, meshradio_contact, db_error);
				info.pklen = 32;
				memcpy(info.pk, contact->pk, 32);
				root->interface.fnEvent(root->interface.context, root, &info);
			}
			return db_error;
		}
		if (ret == MDB_RETURN_OK){
			contact->hdr.recno = MDBCurrAutoInc(MESHCORE_CONTACT_DB);
			contact->hdr.type = 'a';
			contact->hdr.code = 0;
		}else if (ret == MDB_RETURN_DUP){
			update = TRUE ;
		}
	}else{
		update = TRUE ;
	}
	
	if (update){
		// Extract just the public key index value
		if (serialByteToHex(hex, contact->pk, 32) > 0){
			root->tmpDBcontact[0] = '#'; // don't update ID key
			if (MDB_ISSTOP_RET(MDBUpdate(MESHCORE_CONTACT_DB,2,hex,"#",root->tmpDBcontact))){
				D(bug(root, "meshcoreAddUpdateContact: database stop error %d\n", ret));
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_contact, db_error);
					info.pklen = 32;
					memcpy(info.pk, contact->pk, 32);
					root->interface.fnEvent(root->interface.context, root, &info);
				}
				return db_error;
			}
		}
	}
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_contact, ok);
		info.key = 0; // don't know what the last mod time will be
		info.pklen = 32;
		memcpy(info.pk, contact->pk, 32);
		D(bug(root, "meshcoreAddUpdateContact: eventing contact %d (flag 0x%08X), key %u\n", meshradio_contact, 1 << meshradio_contact, info.key));
		root->interface.fnEvent(root->interface.context, root, &info);
	}

	if (toRadio){
		memcpy(&cmd[1], contact->pk, 32);
		cmd[33] = contact->type ;
		cmd[34] = contact->flags;
		cmd[35] = contact->pathlen;
		memcpy(&cmd[36], contact->path, 64);
		memcpy(&cmd[100], contact->name, 32);
		bswap = LONG_BYTE_SWAP(contact->lastadvert);
		memcpy(&cmd[132], &bswap, 4);
		bswap = LONG_BYTE_SWAP(contact->lat);
		memcpy(&cmd[136], &bswap, 4);
		bswap = LONG_BYTE_SWAP(contact->lon);
		memcpy(&cmd[140], &bswap, 4);
		
		// Queue new request to pull fresh contacts from radio
		if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
			return queue_full_warn;
		}
		
		initCommand(command, cmd, sizeof(cmd), root->lastEpochTime);
		addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doContactAddUpdate);
		addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doContactAddUpdate);
		
	}
	
	return ok;
}

enum meshcore_return meshcoreTick(struct Meshcore *root)
{
	BOOL goAgain = TRUE ;
	enum meshcore_return lastErr = ok;
	
	while(goAgain){ // TO DO: do we need to have this goAgain loop option?
		if (root->interface.fnEpochTime){
			root->lastEpochTime = root->interface.fnEpochTime(root->interface.context);
		}
		goAgain = FALSE;
		switch(root->state){
			case mesh_disconnected: return lastErr;
			case mesh_idle: lastErr = idleProcessing(root); break;
			default:
				//unknown
				root->state = mesh_disconnected; // restart
		}
		
		if (!isMeshcoreOK(lastErr)){
			handleError(root, lastErr);
			goAgain = FALSE;
		}
		
		if (isMeshcoreOK(lastErr) && root->state != mesh_disconnected){
			root->state = mesh_idle; // return to mesh_idle after state has been addressed
			
			if (lastErr == okmore){
				goAgain = TRUE;
			}
		}
	}
	return lastErr;
}

void meshcoreFree(struct Meshcore *root)
{
	struct Library *DOSBase = NULL;
	MESH_Free_Queue(&root->qcmd);
	MESH_Free_Queue(&root->qasynccmd);
	MESH_Free_Pool_Queue(&root->qpool);

#ifdef _DEBUG
	if (root->dosbase){
		DOSBase = root->dosbase;
		if (root->fdbg){
			Close(root->fdbg);
			root->fdbg = NULL;
		}
	}
#endif
	if (root->dosbase){
		CloseLibrary(root->dosbase);
		root->dosbase = NULL;
	}
	
	freeAllChannels(root);
	
	if (root->tmpDBcontact){ 
		FreeVec(root->tmpDBcontact);
		root->tmpDBcontact = NULL;
	}
	if (root->tmpDBmessage){ 
		FreeVec(root->tmpDBmessage);
		root->tmpDBmessage = NULL;
	}
	if (root->tmpDBdata){ 
		FreeVec(root->tmpDBdata);
		root->tmpDBdata = NULL;
	}
	if (root->libminiDB){
		MDBCloseDB(MESHCORE_CONTACT_DB); // TO DO: close Public here and all other channel message stores
		MDBCloseDB(MESHCORE_MESSAGEGENERAL_DB);
		CloseLibrary(root->libminiDB);
	}
}

BOOL isMeshcoreStopError(enum meshcore_return ret)
{
	return (BOOL)((ret & 0x8000)?TRUE:FALSE);
}

BOOL isMeshcoreWarnError(enum meshcore_return ret)
{
	return (BOOL)((ret & 0x4000)?TRUE:FALSE);
}

BOOL isMeshcoreOK(enum meshcore_return ret)
{
	return (BOOL)((ret & 0xF000)==0?TRUE:FALSE);
}

enum meshcore_return meshcoreFromRadio(struct Meshcore *root, UBYTE *fragment, UWORD length)
{
	UWORD i = 0;
	UBYTE c;
	enum meshcore_return ret = ok ;
	
	if (root->type == companion_ble){
		// Assume entire fragment is the frame as we have no other controls
		if (length > MESHCORE_MAX_FRAME){
			return unsupported_error;
		}
		memcpy(root->frame, fragment, length);
		root->frameLength = length;
		ret = meshcoreReceive(root);
	}else{
		for (i=0; i<length; i++){
			c = fragment[i];
			switch(root->parserState){
				case framesync:
					if (c == '>'){
						meshcoreSetParserState(root, framelength);
					}
					break;
				case framelength:
					root->frameLength |= (((UWORD)c) << (root->byteCount*8));
					root->byteCount++;
					if (root->byteCount >= 2){
						meshcoreSetParserState(root, framedata);
					}
					break;
				case framedata:
					if (root->frameIndex < root->frameLength){
						// Ignore frames which are too long to process
						// Technically this is an error, but swallow these bytes and try to continue.
						if (root->frameLength <= MESHCORE_MAX_FRAME){
							root->frame[root->frameIndex] = c;
						}
					}
					root->frameIndex++ ;
					if (root->frameIndex >= root->frameLength){
						// Notify that we received a new frame, but only
						// if the frame fits in our buffer
						if (root->frameLength > 0 && root->frameLength <= MESHCORE_MAX_FRAME){
							ret = meshcoreReceive(root);
						}
						
						meshcoreSetParserState(root, framesync);
					}
					break;
				default: // Shouldn't happen
					D(bug(root, "meshcoreFromRadio: unknown state %d\n", root->parserState));
					return internal_error;
					break;
			}
		}
	}
	return ret;
}