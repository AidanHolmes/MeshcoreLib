/*
 * Product:     Amiga Meshcore library
 * File:        meshcore.h
 * Description: meshcore library functions
 * Changes:     v1.0 Amiga Meshcore library for Amiga OS 3
 *              v1.1 Configuration fixes with more functions and dedicated radiocfg module
 *              v1.2 Command failed functionality added for timeouts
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

#ifndef __MESHCORE_PARSER_H
#define __MESHCORE_PARSER_H

#include <proto/exec.h>
#include <exec/types.h>
#include "queue.h"
#include <minidb/libtypes.h>
#include "meshlibtypes.h"
#include <proto/minidb.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include <dos/dostags.h>

#define MESHCORE_DEF_RETRIES			1
#define MESHCORE_MAX_TRANSITIONS		8
#ifdef _DEBUG
	#define MESHCORE_DEFAULT_CMD_TIMEOUT	86400
#else
	#define MESHCORE_DEFAULT_CMD_TIMEOUT	15
#endif

#define MESHCORE_MAX_MESSAGE_LEN		160 // was 133 in other specs
#define MESHCORE_CMD_QUEUE_LEN			20
#ifndef MESHCORE_APP_SUPPORTED_VERSION
	#define MESHCORE_APP_SUPPORTED_VERSION 	14
#endif
#define AMIGA_EPOCH_OFFSET_SECS  		252460800UL

#define MESHCORE_DB_ROOT			"ENVARC:meshcore/"
#define MESHCORE_CONTACT_DB			MESHCORE_DB_ROOT "contacts"
#define MESHCORE_MESSAGE_DB			MESHCORE_DB_ROOT "msg_"
#define MESHCORE_MESSAGEGENERAL_DB	MESHCORE_DB_ROOT "messages"
#define MESHCORE_MESSAGEDATA_DB		MESHCORE_DB_ROOT "data"
#define MESHCORE_MESSAGE_DB_SPEC	"id:i6|snr:n4|prefixpk:a12|channel:n3|pathlen:n3|path:a64|type:n2|sendertime:n10|signature:a8|topk:a12|status:a2|text:a255|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|"
#define MESHCORE_CONTACT_DB_SPEC	"id:i6|pk:a64|type:n3|flags:a2|pathlen:n3|path:a64|name:a32|lastadvert:n10|lat:n10|lon:n10|lastmod:n10|_udx:1|_udx:2|_idx:8|_idx:11|"
#define MESHCORE_DATA_DB_SPEC		"id:i6|snr:n4|channel:n3|pathlen:n3|path:a64|datatype:c2|datalen:n3|data:a510|_udx:1|_idx:3|"

enum meshcore_state {mesh_disconnected, mesh_cmd, mesh_idle};
enum meshcore_parser_state {framesync,framelength,framedata,framefault=99};
enum meshcore_type {companion_serial, companion_ble, companion_ip};

struct Meshcore;

typedef enum meshcore_return (*t_fnToRadio)(void *context, UBYTE *frame, UWORD length) ;
typedef ULONG (*t_fnEpochTime)(void *context) ;
typedef enum meshcore_return (*t_fnCmdInit)(struct Meshcore *root, struct MeshCommand *cmd);
typedef enum meshcore_return (*t_fnCmdFail)(struct Meshcore *root, struct MeshCommand *cmd);
typedef enum meshcore_return (*t_fnDoCmd)(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
typedef void (*t_fnEvent)(void *context, struct Meshcore *root, struct EventInfo *info);

struct MeshcoreInterface
{
	void 			*context;
	t_fnToRadio 	fnToRadio;
	t_fnEpochTime	fnEpochTime; // return epoch in UNIX time (1970)
	t_fnEvent 		fnEvent; // Receive events
};

struct MeshCommandTransition
{
	UBYTE responseCode;
	enum meshcore_state newState;
	BOOL persist;
	t_fnDoCmd fnDoCmd;
};

#define MeshCommandCode(x) (x->frame[0])
struct MeshCommand
{
	struct Node n;
	ULONG createdTime;
	ULONG startedTime;
	ULONG timeout;
	UWORD length;
	UWORD retries;
	UBYTE frame[MESHCORE_MAX_FRAME];
	ULONG dbid ; // record numbers for updates back to messages or contacts
	UBYTE acktag[4]; // RESP_CODE_SENT ack/tag
	UBYTE mesgType; // record RESP_CODE_SENT type - 1 = flood, 0 = direct
	enum meshcore_state entryState;
	t_fnCmdInit fnInit;
	t_fnCmdFail fnFail;
	UWORD transitionCount;
	struct MeshCommandTransition transitions[MESHCORE_MAX_TRANSITIONS];
};

struct MeshcoreChannel;
struct MeshcoreChannel
{
	struct MeshcoreChannel *next;
	struct MeshcoreChannel *prev;
	UBYTE channel_idx;//   byte
	char name[32];//          chars(32)  // null-terminated
	UBYTE secret[16];//        bytes(16)  // the channel's 16-byte secret is returned in full
	char messageStoreName[sizeof(MESHCORE_MESSAGE_DB) + 32]; // size of path and chan name
};

struct Meshcore
{
	struct Library *libminiDB;
	char *tmpDBcontact;
	LONG tmpDBcontactLen;
	char *tmpDBmessage;
	LONG tmpDBmessageLen;
	char *tmpDBdata;
	LONG tmpDBdataLen;
	enum meshcore_state state;
	enum meshcore_parser_state parserState;
	enum meshcore_type type;
	struct MeshCommand *activeCmd;
	enum meshcore_return lastErr;
	ULONG lastErrTime;
	enum meshcore_state lastErrState;
	UBYTE frame[MESHCORE_MAX_FRAME];
	UWORD frameIndex;
	UWORD frameLength;
	UBYTE byteCount;
	struct MeshcoreInterface interface;
	struct MESH_Queue_Pool qpool;
	struct MESH_Queue qcmd;
	struct MESH_Queue qasynccmd;
	ULONG lastEpochTime;
	struct MeshcoreRadio radiocfg;
	struct MeshcoreDevice devicecfg;
	struct MeshcoreAutoAdd autoaddcfg;
	struct MeshcoreFloodScope floodcfg;
	struct MeshcoreChannel *channels;
	BOOL startupComplete;
	ULONG latestContactTime;
	struct Library *dosbase;
#ifdef _DEBUG
	BPTR fdbg ;
#endif
};

#ifdef _DEBUG
	#define D(x)	x
	extern void bug(struct Meshcore *root, char *format, ...);
#else
	#define D(x)
#endif

enum meshcore_return meshcoreInit(struct Meshcore *root, enum meshcore_type type, struct MeshcoreInterface *intfns);
void meshcoreFree(struct Meshcore *root);

enum meshcore_return meshcoreConnect(struct Meshcore *root, BOOL force);
void meshcoreDisconnect(struct Meshcore *root);
enum meshcore_return meshcoreTick(struct Meshcore *root);
BOOL isMeshcoreStopError(enum meshcore_return ret);
BOOL isMeshcoreWarnError(enum meshcore_return ret);
BOOL isMeshcoreOK(enum meshcore_return ret);
enum meshcore_return meshcoreFromRadio(struct Meshcore *root, UBYTE *fragment, UWORD length);
enum meshcore_return meshcoreSendText(struct Meshcore *root, UBYTE *pk, char *message);
enum meshcore_return meshcoreSendChannelText(struct Meshcore *root, UBYTE channelID, char *message);
enum meshcore_return meshcoreAdvert(struct Meshcore *root, BOOL flood);
enum meshcore_return meshcoreGetContact(struct Meshcore *root, UBYTE *pk);
enum meshcore_return meshcoreAddUpdateContact(struct Meshcore *root, struct MeshContactInfo *contact, BOOL toRadio);
enum meshcore_return meshcoreRemoveContact(struct Meshcore *root, UBYTE *pk, BOOL deleteAll);

#endif