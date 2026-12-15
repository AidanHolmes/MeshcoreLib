 /*
 * Product:     Amiga Meshcore library
 * File:        channel.c
 * Description: meshcore channel library functions
 * Changes:     v1.0 Amiga Meshcore library for Amiga OS 3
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
 
#include "channel.h"
#include "serialise.h"
#include "command.h"
#include "events.h"
#include "meshcore_defines.h"
#include <minidb/libtypes.h>
#include <string.h>

#define MiniDBBase root->libminiDB

BOOL openChannelMessages(struct Meshcore *root, UBYTE idx)
{
	struct MeshcoreChannel *chan = NULL;
	char *p;
	
	if (!(chan = getChannel(root, idx))){
		return FALSE; // no existing channel to check against
	}
	
	strcpy(chan->messageStoreName, MESHCORE_MESSAGE_DB);
	if (chan->name[0]){
		strcat(chan->messageStoreName, chan->name);
		// Sanitise filename 
		for(p=chan->messageStoreName+sizeof(MESHCORE_MESSAGE_DB)-1; *p; p++){
			switch(*p){
				case ':':
				case '/':
				case '#':
				case '?':
					// sorry these are not legal in amiga land
					*p = '_';
					break;
				default:
					break;
			}
		}
	}else{
		// we have no channel name, use the ID
		serialByteToHex(chan->messageStoreName+sizeof(MESHCORE_MESSAGE_DB), &idx, 1);
	}
	
	D(bug(root, "openChannelMessages: attempting to open or create db %s\n", chan->messageStoreName));
	// Create or open existing DB
	if (MDBCreateDB(chan->messageStoreName, MESHCORE_MESSAGE_DB_SPEC)){
		return TRUE ;
	}
	return FALSE;
}

struct MeshcoreChannel* getChannel(struct Meshcore *root, UBYTE idx)
{
	struct MeshcoreChannel *chan = NULL;
	if (root->channels){ // already have a head channel, search end of list
		// If index already exists then return this instead of creating a new node
		for(chan=root->channels; chan; chan=chan->next){
			if (chan->channel_idx == idx){
				return chan; // already exists
			}
		}
	}
	return NULL;
}

struct MeshcoreChannel* addChannel(struct Meshcore *root, UBYTE idx)
{
	struct MeshcoreChannel *new = NULL, *chan = NULL;
	
	if ((chan = getChannel(root, idx))){
		return chan; // already exists, just return this node
	}
	
	if ((new = AllocVec(sizeof(struct MeshcoreChannel), MEMF_ANY | MEMF_CLEAR))){
		if (!root->channels){
			root->channels = new;
			root->channels->prev = new; // tail is the head
		}else{
			chan = root->channels->prev; // go to the last node 
			chan->next = new;
			new->prev = chan;
			root->channels->prev = new ; // loop back the root to end of linked list
		}
		new->channel_idx = idx;
	}	
	return new ;
}

void deleteChannel(struct Meshcore *root, UBYTE idx)
{
	struct MeshcoreChannel *chan = NULL;
	if (root->channels){ // if no head then nothing in list
		for(chan=root->channels; chan; chan=chan->next){
			if (chan->channel_idx == idx){
				if (chan->next){
					chan->next->prev = chan->prev;
				}
				if (chan->prev && chan != root->channels){ // don't link if root
					chan->prev->next = chan->next;
				}
				if (chan == root->channels){
					root->channels = chan->next;
					root->channels->prev = chan->prev ;
				}
				
				FreeVec(chan);
				break;
			}
		}
	}
}

void freeAllChannels(struct Meshcore *root)
{
	struct MeshcoreChannel *chan ,*nxt;

	chan = root->channels;
	while(chan){
		nxt = chan->next;
		if (chan->messageStoreName[0]){
			MDBCloseDB(chan->messageStoreName);
		}
		FreeVec(chan);
		chan = nxt;
	}
	root->channels = NULL;
}

enum meshcore_return doRadioChannelAdded(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	UWORD i;
	struct MeshcoreChannel *chan;
	struct EventInfo info ;
	enum meshcore_return ret = ok;
	
	if (response == RESP_CODE_OK){
		
		for (i=34; i<50;i++){
			if (cmd->frame[i] != 0){
				break;
			}
		}
		if (i >= 50){
			// no pk set. Delete this channel
			deleteChannel(root, cmd->frame[1]);
		}else{
			if (!(chan=addChannel(root, cmd->frame[1]))){
				ret = memory_error;
			}else{
				strncpy(chan->name, &cmd->frame[2], 32);
				memcpy(chan->secret, &cmd->frame[34], 16);
				if (!openChannelMessages(root, cmd->frame[1])){
					ret = db_error;
				}
			}
		}
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_channel, ret);
			info.channelID = cmd->frame[1];
			info.key = cmd->frame[1];
			memcpy(info.pk, chan->secret, 16);
			info.pklen = 16;
			D(bug(root, "doRadioChannelAdded: eventing channel %d (flag 0x%08X)\n", meshradio_channel, 1 << meshradio_channel));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	return ok;
}

enum meshcore_return deleteRadioChannel(struct Meshcore *root, UBYTE idx)
{
	UBYTE channelDelCmd[50] = {CMD_SET_CHANNEL};
	struct MeshCommand *command;
	channelDelCmd[1] = idx;
	memset(&channelDelCmd[2], 0, 48);
	
	// Queue new request to delete/blank channel
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, channelDelCmd, sizeof(channelDelCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doRadioChannelAdded);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	return ok;
}

enum meshcore_return createRadioChannel(struct Meshcore *root, char *name, UBYTE *pk)
{
	UBYTE channelSetCmd[50] = {CMD_SET_CHANNEL};
	struct MeshcoreChannel *chan;
	struct MeshCommand *command;
	UBYTE i;
	
	if (!root->startupComplete){
		return app_disconnected;
	}
	
	// Find empty slot
	for(i=0; i < root->devicecfg.max_channels; i++){
		for(chan = root->channels; chan; chan=chan->next){
			if (i == chan->channel_idx){
				break;
			}
		}
		if (!chan){
			// no match against this index. Send request to create
			channelSetCmd[1] = i;
			break;
		}
	}
	if (i >= root->devicecfg.max_channels){
		return queue_full_warn;
	}
	
	memset(&channelSetCmd[2], 0, 48);
	strncpy(&channelSetCmd[2], name, 31);
	memcpy(&channelSetCmd[34], pk, 16);
	
	// Queue new request to set channel
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, channelSetCmd, sizeof(channelSetCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doRadioChannelAdded);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	return ok;
}