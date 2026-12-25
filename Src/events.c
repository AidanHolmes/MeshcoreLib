 /*
 * Product:     Amiga Meshcore library
 * File:        events.c
 * Description: Meshcore event handling function module
 * Changes:     v1.0 code for Amiga OS 3
 *              v1.1 doSendDirectFailed command handler added
 *                   Fix: Estimated timeout incorrectly read from RESP_CODE_SENT
 *              v1.2 faster channel sync by returning okmore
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

#include "events.h"
#include "command.h"
#include "serialise.h"
#include "channel.h"
#include "meshcore_defines.h"
#include <proto/exec.h>
#include "compatibility.h"
#include <string.h>

#define WORD_BYTE_SWAP(W) (((W >> 8) & 0x00FF) | ((W << 8) & 0xFF00))
#define LONG_BYTE_SWAP(L) (((L >> 24) & 0x000000FF) | ((L >> 8) & 0x0000FF00) | ((L << 8) & 0x00FF0000) | ((L << 24) & 0xFF000000))
#define MiniDBBase root->libminiDB


void initEvent(struct EventInfo *info, enum meshcore_event event, enum meshcore_return code)
{
	memset(info, 0, sizeof(struct EventInfo));
	info->eventID = event;
	info->status = code;
	info->channelID = 0xFFFFFFFF;
}

enum meshcore_return doContactProcessingStart(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	// Can ignore this as there's no benefit knowing the following number of
	// contacts to process
	D(bug(root, "doContactProcessingStart"));
	return ok;
}

enum meshcore_return doContactProcessingEnd(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	if (response == RESP_CODE_END_OF_CONTACTS){
		// Save last contact time from the radio message.
		root->latestContactTime = readNumber(&root->frame[1], 4, TRUE);
	}
	return ok;
}

enum meshcore_return doContactProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	char pkKey[67];
	// TO DO: define static const char string here
	char fmt[] = "x32:ub3:xb:ub3:c64:c32:ul10:dl10:dl10:ul10";
	char fmt_key[] = "x32";
	int ret ;
	UWORD len ;
	struct EventInfo info;
	
	// Note that this can be called from PUSH_CODE_NEW_ADVERT or CMD_GET_CONTACTS drain
	
	if (root->frameLength < 148){
		return unsupported_error;
	}
	
	// Add initial index as this isn't in the frame data
	root->tmpDBcontact[0] = '0';
	root->tmpDBcontact[1] = '|';
	serialiseData(&root->tmpDBcontact[2], root->tmpDBcontactLen-2, fmt, &root->frame[1], root->frameLength-1);
	
	//D(bug(root, "doContactProcessing: writing %s\n", root->tmpDBcontact));
	if (MDB_ISSTOP_RET(ret=MDBAdd(MESHCORE_CONTACT_DB,root->tmpDBcontact))){
		D(bug(root, "doContactProcessing: database stop error %d\n", ret));
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_contact, db_error);
			info.pklen = 32;
			memcpy(info.pk, &root->frame[1], 32);
			root->interface.fnEvent(root->interface.context, root, &info);
		}
		return db_error;
	}
	
	if (ret == MDB_RETURN_DUP){
		// Extract just the public key index value
		len = serialiseData(pkKey, 67, fmt_key, &root->frame[1], root->frameLength-1);
		if (len > 0){
			pkKey[len-1] = '\0'; // replace | separator with end of string terminator
			//D(bug(root, "doContactProcessing: key %s already exists\n", pkKey));
			root->tmpDBcontact[0] = '#'; // don't update ID key
			//D(bug(root, "doContactProcessing: updating %s\n", root->tmpDBcontact));
			MDBUpdate(MESHCORE_CONTACT_DB,2,pkKey,"#",root->tmpDBcontact);
		}
	}
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_contact, ok);
		info.key = root->frame[144] | (root->frame[145] << 8) | (root->frame[146] << 16) | (root->frame[147] << 24);
		info.pklen = 32;
		memcpy(info.pk, &root->frame[1], 32);
		D(bug(root, "doContactProcessing: eventing contact %d (flag 0x%08X), key %u\n", meshradio_contact, 1 << meshradio_contact, info.key));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	
	return ok;
}

enum meshcore_return doContactInfo(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	enum meshcore_return code = ok;
	struct EventInfo info;
	
	// On success this will be a normal contact frame, otherwise can error with ERR_CODE_NOT_FOUND
	// Handle both here and event to users
	if (response == RESP_CODE_CONTACT){
		if ((code = doContactProcessing(root, cmd, response)) == ok){
			if (root->interface.fnEvent){
				initEvent(&info, meshradio_contactexists, ok);
				info.key = root->frame[144] | (root->frame[145] << 8) | (root->frame[146] << 16) | (root->frame[147] << 24);
				info.pklen = 32;
				memcpy(info.pk, &root->frame[1], 32);
				D(bug(root, "doContactInfo: eventing contact in radio %d (flag 0x%08X), key %u\n", meshradio_contactexists, 1 << meshradio_contactexists, 0));
				root->interface.fnEvent(root->interface.context, root, &info);
			}
		}
		
	}else if (response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_NOT_FOUND){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_contactexists,cmd_invalidid);
					info.pklen = 32;
					memcpy(info.pk, &cmd->frame[1], 32);
					D(bug(root, "doContactInfo: eventing contact not in radio %d (flag 0x%08X), key %u\n", meshradio_contactexists, 1 << meshradio_contactexists, 0));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}
	}
	return code;
}

enum meshcore_return doChannelProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct MeshcoreChannel *chan;
	struct EventInfo info;
	UWORD i;
#ifdef _DEBUG
	char szPk[33];
#endif
	// Channels held in array within Meshcore struct. Index in channel struct should match index in array if valid
	// otherwise channel should be assumed to be inactive/unused
	if (root->frameLength < 50){
		return unsupported_error;
	}
	
	if (root->frame[1] >= root->devicecfg.max_channels){
		return unsupported_error;
	}
	
	// Check if this channel is empty
	if (root->frame[2] == '\0'){
		for (i=34; i<50;i++){
			if (root->frame[i] != 0){
				break;
			}
		}
		if (i >= 50){
			return okmore;
		}
	}
	
	if (!(chan=addChannel(root, root->frame[1]))){
		return memory_error;
	}
	memcpy(chan->name, &root->frame[2], 32);
	memcpy(chan->secret, &root->frame[34], 16);
	
	if (!openChannelMessages(root, root->frame[1])){
		D(bug(root, "doChannelProcessing: cannot open message DB for %s, ID %u\n", chan->name[0]?chan->name:"<No Name", chan->channel_idx));
	}
	
#ifdef _DEBUG
	if (serialByteToHex(szPk, chan->secret, 16) == 0){
		szPk[0] = '\0';
	}
	D(bug(root, "doChannelProcessing: updating channel %u, name %s, pk %s\n", chan->channel_idx, chan->name, szPk));
#endif

	if (root->interface.fnEvent){
		initEvent(&info, meshradio_channel, ok);
		info.key = chan->channel_idx;
		info.channelID = chan->channel_idx;
		info.pklen = 16;
		memcpy(info.pk, chan->secret, 16);
		D(bug(root, "doChannelProcessing: eventing channel %d (flag 0x%08X), key %u\n", meshradio_channel, 1 << meshradio_channel, chan->channel_idx));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	
	return okmore;
}

enum meshcore_return doDataProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	int ret;
	struct EventInfo info;
	ULONG index =0;
	// id:i6|snr:n4|channel:n3|pathlen:n3|path:c64|datatype:c2|datalen:n3|data:c510|_udx:1|_idx:3|
	char fmt[] = "db:p2:ub:ub:#:xs:ub:=v247";
	
	// Add initial index as this isn't in the frame data
	root->tmpDBdata[0] = '0';
	root->tmpDBdata[1] = '|';
	
	serialiseData(&root->tmpDBdata[2], root->tmpDBdataLen-2, fmt, &root->frame[1], root->frameLength-1);
	
	D(bug(root, "doDataProcessing: adding data record %s\n", root->tmpDBdata));
	if (MDB_ISSTOP_RET(ret=MDBAdd(MESHCORE_MESSAGEDATA_DB,root->tmpDBdata))){
		D(bug(root, "doDataProcessing: database stop error %d\n", ret));
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_messagereceive, db_error);
			root->interface.fnEvent(root->interface.context, root, &info);
		}
		return db_error;
	}
	index = MDBCurrAutoInc(MESHCORE_MESSAGEDATA_DB);
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_messagereceive, ok);
		info.key = index;
		D(bug(root, "doDataProcessing: eventing data %d, (flag 0x%08X), key %u\n", meshradio_messagereceive, 1 << meshradio_messagereceive,index));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	
	// Clone original message command to replicate initial transitions
	cloneCommand(root, NULL, cmd);
	
	return okmore;
}

enum meshcore_return doMessageProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	int ret ;
	struct EventInfo info;
	ULONG incindex = 0;
	char *pk = NULL;
	ULONG channelID = 0xFFFFFFFF;
	//id:i6|snr:d4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|status:c2|text:c255|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|
	char fmt_contactmsg[] =         "#0:x6:#:ub:#:xb:u10:#:#:#02:cv";
	char fmt_contactmsg_type2[] =   "#0:x6:#:ub:#:xb:u10:x4:#:#02:cv";
	char fmt_contactmsgv3[] =       "db:p2:x6:#:ub:#:xb:u10:#:#:#02:cv";
	char fmt_contactmsgv3_type2[] = "db:p2:x6:#:ub:#:xb:u10:x4:#:#02:cv";
	char fmt_channelmsg[] =         "#0:#:ub:ub:#:xb:u10:#:#:#02:cv";
	char fmt_channelmsgv3[] =       "db:p2:#:ub:ub:#:xb:u10:#:#:#02:cv";
	char *fmt = NULL;
	char *dbname = MESHCORE_MESSAGEGENERAL_DB;
	struct MeshcoreChannel *chan = NULL;
	
	// Add initial index as this isn't in the frame data
	root->tmpDBmessage[0] = '0';
	root->tmpDBmessage[1] = '|';
	
	D(bug(root, "doMessageProcessing: received message type %u, length %u\n", root->frame[8], root->frameLength));
	
	switch (response){
		case RESP_CODE_CONTACT_MSG_RECV:
			if (root->frame[8] == TXT_TYPE_SIGNED_PLAIN){
				fmt = fmt_contactmsg_type2;
				if (root->frameLength < 17){
					return unsupported_error;
				}
			}else{
				if (root->frameLength < 13){
					return unsupported_error;
				}
				fmt = fmt_contactmsg;
			}
			pk = &root->frame[1];
			break;
		case RESP_CODE_CHANNEL_MSG_RECV:
			if (root->frameLength < 8){
				return unsupported_error;
			}
			fmt = fmt_channelmsg;
			channelID = (ULONG)root->frame[1];
			break;
		case RESP_CODE_CONTACT_MSG_RECV_V3:
			if (root->frame[11] == TXT_TYPE_SIGNED_PLAIN){
				if (root->frameLength < 20){
					return unsupported_error;
				}
				fmt = fmt_contactmsgv3_type2;
			}else{
				if (root->frameLength < 16){
					return unsupported_error;
				}
				fmt = fmt_contactmsgv3;
			}
			pk = &root->frame[4];
			break;
		case RESP_CODE_CHANNEL_MSG_RECV_V3:
			if (root->frameLength < 11){
				return unsupported_error;
			}
			fmt = fmt_channelmsgv3;
			channelID = (ULONG)root->frame[4];
			break;
		default:
			return unsupported_error;
	}
	
	if (channelID != 0xFFFFFFFF){
		if ((chan=getChannel(root, (UBYTE)channelID))){
			dbname = chan->messageStoreName;
		}
	}
	
	serialiseData(&root->tmpDBmessage[2], root->tmpDBmessageLen-2, fmt, &root->frame[1], root->frameLength-1);
	
	D(bug(root, "doMessageProcessing: adding message record %s\n", root->tmpDBmessage));
	if (MDB_ISSTOP_RET(ret=MDBAdd(dbname,root->tmpDBmessage))){
		D(bug(root, "doMessageProcessing: database stop error %d\n", ret));
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_messagereceive, db_error);
			root->interface.fnEvent(root->interface.context, root, &info);
		}
		return db_error;
	}
	
	incindex = MDBCurrAutoInc(dbname);
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_messagereceive, ok);
		info.key = incindex;
		info.channelID = channelID ;
		if (pk){
			memcpy(info.pk, pk, 6);
			info.pklen = 6;
		}
		D(bug(root, "doMessageProcessing: eventing message %d (flag 0x%08X), key %u\n", meshradio_messagereceive, 1 << meshradio_messagereceive, incindex));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
		
	// Clone original message command to replicate initial transitions
	cloneCommand(root, NULL, cmd);
	
	return okmore;
}

enum meshcore_return doExitStartup(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	root->startupComplete = TRUE;
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_startup, ok);
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	D(bug(root, "doExitStartup: complete\n"));
	
	return ok;
}

enum meshcore_return doError(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	UBYTE errorCode = 0;
	struct EventInfo info;
	enum meshcore_return code = radio_unspecified_error;
	
	if (response != RESP_CODE_ERR){
		return ok; // no handler for other message responses
	}
	
	if (root->frameLength >= 2){
		errorCode = root->frame[1];
		switch(errorCode){
			case ERR_CODE_NOT_FOUND:
				code = cmd_invalidid;
				break;
			case ERR_CODE_UNSUPPORTED_CMD:
				code = unsupported_error;
				break;
			case ERR_CODE_TABLE_FULL:
				code = radio_store_full;
				break;
			case ERR_CODE_BAD_STATE:
				code = internal_error;
				break;
			case ERR_CODE_FILE_IO_ERROR:
				code = resource_error;
				break;
			case ERR_CODE_ILLEGAL_ARG:
				code = syntax_error;
				break;
			default:
				break;
		}
	}
	
	D(bug(root, "doError: error from radio %u, mapped to 0x%04X\n", errorCode, code));

	if (root->interface.fnEvent){
		initEvent(&info, meshradio_error, code);
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	
	return code; // pass on code to upstream error handler which may invoke a disconnect or other states
}

static enum meshcore_return saveMessageToDirect(struct Meshcore *root, struct MeshCommand *cmd)
{
	//id:i6|snr:n4|prefixpk:a12|channel:n3|pathlen:n3|path:a64|type:n2|sendertime:n10|signature:a8|topk:a12|status:a2|text:a255|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|
	struct EventInfo info;
	char tmpstr[17];
	int ret =0;
	char *topk = &cmd->frame[7];
	char *message = &cmd->frame[13]; // direct messages on different frame offset from channel ones

	// ID, SNR
	strcpy(root->tmpDBmessage, "0|0|");
	// PrefixPK using our own PK
	if (serialByteToHex(tmpstr, root->radiocfg.public_key, 6) > 0){
		strcat(root->tmpDBmessage, tmpstr);
	}
	strcat(root->tmpDBmessage, "||0||0|"); // no channel, path len, path. Set text type
	// Sender time - use time now
	if (root->interface.fnEpochTime && serialUnsignedToStr(tmpstr, 16, root->interface.fnEpochTime(root->interface.context)) > 0){
		strcat(root->tmpDBmessage, tmpstr);
	}else{
		strcat(root->tmpDBmessage, "0");
	}
	
	// No signature
	strcat(root->tmpDBmessage, "||");
	
	// To PK
	if (serialByteToHex(tmpstr, topk, 6) > 0){
		strcat(root->tmpDBmessage, tmpstr);
	}
	
	strcat(root->tmpDBmessage, "|00|"); // set status to none/pending
	
	// Text
	strcat(root->tmpDBmessage, message);
	
	D(bug(root, "saveMessageToDirect: adding sent message record %s\n", root->tmpDBmessage));
	if (MDB_ISSTOP_RET(ret=MDBAdd(MESHCORE_MESSAGEGENERAL_DB,root->tmpDBmessage))){
		D(bug(root, "saveMessageToDirect: database stop error %d\n", ret));
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_messagereceive, db_error);
			root->interface.fnEvent(root->interface.context, root, &info);
		}
		return db_error;
	}
	
	cmd->dbid = MDBCurrAutoInc(MESHCORE_MESSAGEGENERAL_DB);
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_messagereceive, ok);
		info.key = cmd->dbid;
		info.pklen = 6;
		memcpy(info.pk, topk, 6);
		D(bug(root, "saveMessageToDirect: eventing message %d (flag 0x%08X), key %u\n", meshradio_messagereceive, 1 << meshradio_messagereceive, cmd->dbid));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	return ok;
}

static enum meshcore_return saveMessageToChannel(struct Meshcore *root, struct MeshCommand *cmd)
{
	//id:i6|snr:d4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|text:c255|status:c10|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|
	struct MeshcoreChannel *chan = NULL;
	struct EventInfo info;
	char tmpstr[17];
	ULONG incindex = 0;
	int ret =0;
	UBYTE channelID = cmd->frame[2];
	char *message = &cmd->frame[7];
	
	// Save sent message to DB
	if ((chan=getChannel(root, channelID))){
	
		// ID, SNR
		strcpy(root->tmpDBmessage, "0|0|");
		
		// PrefixPK
		if (serialByteToHex(tmpstr, root->radiocfg.public_key, 6) > 0){
			strcat(root->tmpDBmessage, tmpstr);
		}
		strcat(root->tmpDBmessage, "|");
		
		// Channel ID
		if (serialUnsignedToStr(tmpstr, 16, channelID) > 0){
			strcat(root->tmpDBmessage, tmpstr);
		}
		
		// Path len, path, type (TXT)
		strcat(root->tmpDBmessage, "|0||0|");
		
		// Sender time
		if (root->interface.fnEpochTime && serialUnsignedToStr(tmpstr, 16, root->interface.fnEpochTime(root->interface.context)) > 0){
			strcat(root->tmpDBmessage, tmpstr);
		}else{
			strcat(root->tmpDBmessage, "0");
		}
		
		// No signature, no topk and status set to 'sent'
		strcat(root->tmpDBmessage, "|||01|");
		
		// Text
		strcat(root->tmpDBmessage, message);
		
		D(bug(root, "saveMessageToChannel: adding sent message record %s\n", root->tmpDBmessage));
		if (MDB_ISSTOP_RET(ret=MDBAdd(chan->messageStoreName,root->tmpDBmessage))){
			D(bug(root, "saveMessageToChannel: database stop error %d\n", ret));
			if (root->interface.fnEvent){
				initEvent(&info, meshradio_messagereceive, db_error);
				root->interface.fnEvent(root->interface.context, root, &info);
			}
			return db_error;
		}
		
		incindex = MDBCurrAutoInc(chan->messageStoreName);
		
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_messagereceive, ok);
			info.key = incindex;
			info.channelID = channelID ;
			D(bug(root, "saveMessageToChannel: eventing message %d (flag 0x%08X), key %u\n", meshradio_messagereceive, 1 << meshradio_messagereceive, incindex));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
		return ok;
	}
	return oknull;
}

enum meshcore_return doPacketSent(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	ULONG timeout; // suggested timeout in ms
	struct MeshCommand *acmd;
	enum meshcore_return ret = ok;
	
	if (response == RESP_CODE_SENT){
		// Attempt to save and if successful then create an async cmd for final confirmation
		if (isMeshcoreOK(ret=saveMessageToDirect(root, cmd))){
			// Move to ACK async queue
			if (!(acmd = (struct MeshCommand*)MESH_Add_New_Item(&root->qasynccmd,FALSE))){
				return oknull; // queue likely full, just ignore and ack will fail (minor)
			}
			
			// Copy the command contents san the Node structure.
			// Always use this copy routine to avoid mistakes copying the Node.
			copyCommand(acmd, cmd);
			
			acmd->mesgType = root->frame[1]; // remember if flood or direct
			memcpy(acmd->acktag, &root->frame[2], 4); // Set ACK tag
			memcpy(&timeout, &root->frame[6], 4);
			acmd->timeout = LONG_BYTE_SWAP(timeout); // use suggested timeout
			acmd->timeout /= 1000; // convert to seconds
			
			resetTransitions(acmd); // don't need old transitions
			
			D(bug(root, "doPacketSent: recevied RESP_CODE_SENT, using suggested timeout 0x%08X\n", acmd->timeout));
		}
	}
	
	return ret;
}

enum meshcore_return fnScanAllChannelsCmd(struct Meshcore *root, struct MeshCommand *cmd)
{
	struct MeshCommand *command;
	enum meshcore_return ret;
	
	// To save queue space and not set 0-max channel scans, this function can be used
	// which creates a new channel command (from this current command) until all channels scanned
	if (cmd->frame[1] < (root->devicecfg.max_channels -1)){
		ret = cloneCommandAt(root, &command, cmd, FALSE); // position command at head of queue
		if (!isMeshcoreOK(ret)){
			return ret ;
		}

		command->frame[1] += 1; // increment channel
	}
}


enum meshcore_return doChannelTxtMessageSent(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	if (response == RESP_CODE_OK){
		// save to DB
		return saveMessageToChannel(root, cmd);
	}
	return ok;
}

enum meshcore_return doContactRemove(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_contactexists,cmd_invalidid);
			info.pklen = 32;
			memcpy(info.pk, &cmd->frame[1], 32);
			D(bug(root, "doContactRemove: eventing contact not in radio %d (flag 0x%08X), key %u\n", meshradio_contactexists, 1 << meshradio_contactexists, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

enum meshcore_return doContactAddUpdate(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_contactexists, ok);
			memcpy(info.pk, &cmd->frame[1], 32);
			info.pklen = 32 ;
			D(bug(root, "doContactAddUpdate: eventing message %d (flag 0x%08X), key %u\n", meshradio_contactexists, 1 << meshradio_contactexists, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if (response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_TABLE_FULL){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_contactexists,cmd_invalidid);
					info.pklen = 32;
					memcpy(info.pk, &cmd->frame[1], 32);
					D(bug(root, "doContactAddUpdate: eventing contact not in radio %d (flag 0x%08X), key %u\n", meshradio_contactexists, 1 << meshradio_contactexists, 0));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

enum meshcore_return doSendDirectFailed(struct Meshcore *root, struct MeshCommand *acmd)
{
	struct EventInfo info;
	char strnum[12];
	
	// "id:i6|snr:n4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|topk:c12|status:c2|text:c255|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|"
	// Set to failed
	strcpy(root->tmpDBmessage, "#|#|#|#|#|#|#|#|#|#|03|#|");
	if (acmd->dbid > 0){
		if (serialUnsignedToStr(strnum, 11, acmd->dbid) >0){
			MDBUpdate(MESHCORE_MESSAGEGENERAL_DB,1,strnum,"#",root->tmpDBmessage);
		}
	}
	
	D(bug(root, "doSendDirectFailed: remove async command 0x%02X from queue\n", acmd->frame[0]));

	if (root->interface.fnEvent){
		initEvent(&info, meshradio_ack, cmd_timeout);
		info.key = acmd->dbid;
		if (MeshCommandCode(acmd) == CMD_SEND_TXT_MSG){
			info.pklen = 6;
			memcpy(info.pk, &acmd->frame[7], 6); // to PK prefix
		}
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	

	return ok;
}

/////////////////////////////////////////////////
//
// Async command handlers
//
//
enum meshcore_return onPushNewAdvert(struct Meshcore *root)
{
	return doContactProcessing(root, NULL, MeshCommandCode(root));
}

enum meshcore_return onPushCodeAdvert(struct Meshcore *root)
{
	struct MeshCommand *command;
	ULONG contacttime ;
	UBYTE contactsCmd[] = {CMD_GET_CONTACTS,0,0,0,0};
	
	// Use last contact time received from RESP_CODE_END_OF_CONTACTS
	contacttime = LONG_BYTE_SWAP(root->latestContactTime);
	memcpy(contactsCmd+1, &contacttime, sizeof(ULONG));
	
	// Queue new request to pull fresh contacts from radio
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, contactsCmd, sizeof(contactsCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_CONTACTS_START, mesh_idle, TRUE, doContactProcessingStart);
	addTransition(command, RESP_CODE_CONTACT, mesh_idle, TRUE, doContactProcessing);
	addTransition(command, RESP_CODE_END_OF_CONTACTS, mesh_idle, FALSE, doContactProcessingEnd);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	D(bug(root, "onPushCodeAdvert: created CMD_GET_CONTACTS in response to advert/update\n"));
	return ok;
}

enum meshcore_return onPathUpdated(struct Meshcore *root)
{
	// same action as onPushCodeAdvert
	return onPushCodeAdvert(root);
}

enum meshcore_return onSendConfirmed(struct Meshcore *root)
{
	struct MeshCommand *acmd;
	struct EventInfo info;
	char strnum[12];
	// Which pending async message does this relate to? 
	
	D(bug(root, "onSendConfirmed: recevied\n"));
	// Handle asynchronous commands waiting for a response
	acmd = NULL;
	while (acmd=(struct MeshCommand*)MESH_Queue_Next(&root->qasynccmd,NULL)){
		D(bug(root, "onSendConfirmed: searching async command list for ACK 0x%08X\n", *((ULONG*)acmd->acktag)));
		if (memcmp(&root->frame[1], acmd->acktag, 4) == 0){
			// "id:i6|snr:n4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|topk:c12|status:c2|text:c255|_udx:1|_idx:3|_idx:7|_idx:8|_idx:9|"
			// Set to delivered
			strcpy(root->tmpDBmessage, "#|#|#|#|#|#|#|#|#|#|01|#|");
			if (acmd->dbid > 0){
				if (serialUnsignedToStr(strnum, 11, acmd->dbid) >0){
					MDBUpdate(MESHCORE_MESSAGEGENERAL_DB,1,strnum,"#",root->tmpDBmessage);
				}
			}
			if (root->interface.fnEvent){
				initEvent(&info, meshradio_ack, ok);
				info.key = acmd->dbid;
				if (MeshCommandCode(acmd) == CMD_SEND_TXT_MSG){
					info.pklen = 6;
					memcpy(info.pk, &acmd->frame[7], 6); // to PK prefix
				}
				root->interface.fnEvent(root->interface.context, root, &info);
			}
			D(bug(root, "onSendConfirmed: remove async command 0x%02X from queue\n", MeshCommandCode(acmd)));
			MESH_Remove_Item(&root->qasynccmd, (struct Node*)acmd);
			return ok;
		}
	}
	
	return oknull;
}

enum meshcore_return onMessageWaiting(struct Meshcore *root)
{
	struct MeshCommand *command;
	UBYTE syncmessageCmd[] = {CMD_SYNC_NEXT_MESSAGE};
	
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	initCommand(command, syncmessageCmd, sizeof(syncmessageCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_NO_MORE_MESSAGES, mesh_idle, FALSE, NULL);
	addTransition(command, RESP_CODE_CONTACT_MSG_RECV, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CONTACT_MSG_RECV_V3, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_MSG_RECV, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_MSG_RECV_V3, mesh_idle, FALSE, doMessageProcessing);
	addTransition(command, RESP_CODE_CHANNEL_DATA_RECV, mesh_idle, FALSE, doDataProcessing);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	D(bug(root, "onMessageWaiting: created CMD_SYNC_NEXT_MESSAGE in response to message waiting\n"));
	
	return ok;
}
