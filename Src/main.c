 /*
 * Product:     Amiga Meshcore library
 * File:        main.c
 * Description: test harness for meshcore library functions
 * Changes:     v1.0 Amiga Meshcore library for Amiga OS 3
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
 
#include <proto/timer.h>
#include <devices/timer.h>
#include <exec/io.h>
#include <exec/types.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <stdio.h>
//#include <dos.h>
#include <string.h>
#include "meshcore.h"
#include "meshcore_defines.h"

#define LONG_BYTE_SWAP(L) (((L >> 24) & 0x000000FF) | ((L >> 8) & 0x0000FF00) | ((L << 8) & 0x00FF0000) | ((L << 24) & 0xFF000000))

#define MAXBUFFER 20

struct Device* TimerBase = NULL;

enum meshcore_return writeRadio(void *context, UBYTE *frame, UWORD length)
{
	UWORD i=0;
	char c ;
	
	if (frame[0] == '<' && length == 3){
		printf("New frame: ");
	}else{
		printf("messageID %d:", frame[0]);
		for (i=1;i<length;i++){
			c = ' ';
			if (frame[i] >=32 && frame[i] <=126){
				c = frame[i];
			}
			if (((i-1) % 16) == 0){
				printf("\n");
			}
			printf("0x%02X (%c) ", frame[i], c);
		}
		printf("\n");
	}
	return ok;
}

ULONG epochTime(void *context)
{
	struct timeval t;
	
	GetSysTime(&t);
    return t.tv_secs + AMIGA_EPOCH_OFFSET_SECS;
}

int startupTest(struct Meshcore *mesh)
{
	UWORD dataSize = 0,i;
	ULONG ulVal = 0;
	
	UBYTE ok_resp[] = {'>',1,0,0};
/*
	code:              byte      // 5
	type:               byte      // ADV_TYPE_* (§9)
	tx_power_dbm:       byte      // current TX power, dBm
	max_tx_power:       byte      // max TX power radio supports
	public_key:         bytes(32)
	adv_lat:            int32     // latitude * 1e6
	adv_lon:            int32     // longitude * 1e6
	multi_acks:         byte      // 0 = no extra ACKs, 1 = send extra ACK
	advert_loc_policy:  byte      // 0 = don't share, 1 = share
	telemetry_modes:    byte      // bitfield: bits 0-1 base mode, bits 2-3 location mode (0=DENY,1=apply contact.flags,2=ALLOW ALL)
	manual_add_contacts: byte     // 0 or 1
	radio_freq:         uint32    // freq * 1000
	radio_bw:           uint32    // bandwidth(kHz) * 1000
	radio_sf:           byte      // spreading factor
	radio_cr:           byte      // coding rate
	name:               varchar   // remainder of frame, device name (no forced null terminator)
*/
	UBYTE self_info_msg[] = {'>',0,0,
							5, 1, 20, 20, 
							1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32, 
							0,0,0,0, 0,0,0,0, 
							1,1,0xFF,0,
							9,0,
							8,0,
							8,8,
							'E','S','P','3','2'};
/*
	code:                  byte        // 13
	firmware_ver:          byte
	// --- fields below present only if firmware_ver >= 3 ---
	max_contacts_div_2:    byte        // actual max contacts = value * 2
	max_channels:          byte
	ble_pin:               uint32
	firmware_build_date:   chars(12)   // ASCII/UTF-8, null-padded, e.g. "19 Feb 2025"
	manufacturer_model:    chars(40)   // null-padded
	semantic_version:      chars(20)  // null-padded
	// --- fields below present only on newer firmware, check length ---
	client_repeat_pref:    byte        // firmware v9+
	path_hash_mode:        byte        // firmware v10+
*/
	UBYTE device_info_msg[85] = {'>', 0, 0, 13, 3, 100, 30, 0x0C,0x0C};
	
/*
	code:          byte       // 3
	public_key:    bytes(32)
	type:          byte       // ADV_TYPE_*
	flags:         byte
	out_path_len:  signed-byte
	out_path:      bytes(64)
	adv_name:      chars(32)  // null-terminated
	last_advert:   uint32
	adv_lat:       int32      // latitude * 1e6
	adv_lon:       int32      // longitude * 1e6
	lastmod:       uint32
*/
	UBYTE contact_start_resp[] = {'>',5,0, RESP_CODE_CONTACTS_START,1,0,0,0};
	UBYTE contact_end_resp[] = {'>',5,0, RESP_CODE_END_OF_CONTACTS,4,3,2,1};
	UBYTE contact_resp[148+3] = {'>',0,0,RESP_CODE_CONTACT};
	UBYTE contact_resp_pk[32] = {0xDE,0xAD,0x00,0x00,0xBE,0xEF,0x00,0x00,
									0xDE,0xAD,0x00,0x00,0xBE,0xEF,0x00,0x00,
									0xDE,0xAD,0x00,0x00,0xBE,0xEF,0x00,0x00,
									0xDE,0xAD,0x00,0x00,0xBE,0xEF,0x00,0x00};
						
/*
	code:          byte       // 18
	channel_idx:   byte
	name:          chars(32)  // null-terminated
	secret:        bytes(16)  // the channel's 16-byte secret is returned in full
*/
	UBYTE resp_code_channel_info[] = {'>',50,0, RESP_CODE_CHANNEL_INFO ,1,
		'A',' ','c','h','a','n','n','e','l','\0',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',
		1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
	
/*
	code:              byte      // 7
	pubkey_prefix:     bytes(6)  // first 6 bytes of sender's public key
	path_len:          byte      // 0xFF = sent direct, else hop count for flood-mode
	txt_type:          byte      // TXT_TYPE_*
	sender_timestamp:  uint32
	signature (if txt_type==2): bytes(4)
	text:              varchar   // remainder of frame
*/
	UBYTE resp_code_contact_msg_recv[] = {'>',17,0, RESP_CODE_CONTACT_MSG_RECV,
	0x01,0x02,0x03,0x04,0x05,0x06,2,TXT_TYPE_PLAIN,0xD0,0x0F,0xA8,0x6A,'t','e','s','t'};
	UBYTE resp_code_contact_msg_recv_type2[] = {'>',21,0, RESP_CODE_CONTACT_MSG_RECV,
	0x01,0x02,0x03,0x04,0x05,0x06,2,TXT_TYPE_SIGNED_PLAIN,0xD0,0x0F,0xA8,0x6A,0xC0,0xDE,0xC0,0xDE,'s','i','g','n'};
/*
	code:              byte       // 16
	snr:               signed-byte  // SNR * 4
	reserved:          bytes(2)     // zero
	pubkey_prefix:     bytes(6)
	path_len:          byte
	txt_type:          byte
	sender_timestamp:  uint32
	signature (if txt_type==2): bytes(4)
	text:              varchar
*/
	UBYTE resp_code_contact_msg_recv_v3[] = {'>',22,0, RESP_CODE_CONTACT_MSG_RECV_V3,
	(UBYTE)-111,0,0,0xA1,0xA2,0xA3,0xB4,0xB5,0xB6,2,TXT_TYPE_PLAIN,0xD0,0x0F,0xA8,0x6A,'t','e','s','t','v','3'};
	UBYTE respcodecontactmsgrecvv3type2[] = {'>',26,0, RESP_CODE_CONTACT_MSG_RECV_V3,
	(UBYTE)-120,0,0,0xA1,0xA2,0xA3,0xB4,0xB5,0xB6,2,TXT_TYPE_SIGNED_PLAIN,0xD0,0x0F,0xA8,0x6A,0xC0,0xDE,0xC0,0xDE,'s','i','g','n','v','3'};
	
/*
	code:              byte     // 8
	channel_idx:       byte     // 0 = "public"
	path_len:          byte     // 0xFF = direct, else hop count
	txt_type:          byte
	sender_timestamp:  uint32
	text:              varchar
*/
	UBYTE resp_code_channel_msg_recv[] = {'>',16,0, RESP_CODE_CHANNEL_MSG_RECV,
	0,4,TXT_TYPE_PLAIN,0xD0,0x0F,0xA8,0x6A,'c','h','a','n','n','e','l','\0'};
/*
	code:              byte
	snr:               signed-byte  // SNR * 4
	reserved:          bytes(2)
	channel_idx:       byte
	path_len:          byte
	txt_type:          byte
	sender_timestamp:  uint32
	text:              varchar
*/
	UBYTE resp_code_channel_msg_recv_v3[] = {'>',18,0, RESP_CODE_CHANNEL_MSG_RECV_V3 ,
	19,0,0,0,0xFF,TXT_TYPE_PLAIN,0xD0,0x0F,0xA8,0x6A,'c','h','a','n','v','3','\0'};
/*
	code:          byte      // 27 / 0x1B
	snr:           signed-byte  // SNR * 4 — divide by 4.0 for dB
	reserved:      bytes(2)     // clients MUST ignore
	channel_idx:   byte         // 0-7
	path_len:      byte         // see note below on inverted send/receive semantics
	data_type:     uint16       // little-endian
	data_len:      byte
	payload:       bytes(data_len)
*/
	UBYTE resp_code_channel_data_recv[] = {'>',13,0, RESP_CODE_CHANNEL_DATA_RECV,
	44,0,0,1,0xFF,0xFF,0x01,4,1,2,3,4};

	UBYTE resp_code_no_more_messages[] = {'>',1,0, RESP_CODE_NO_MORE_MESSAGES};
	
	

	dataSize = sizeof(self_info_msg)-3;
	self_info_msg[1] = dataSize & 0x00FF;
	self_info_msg[2] = (dataSize >> 8) & 0x00FF;
	
	// Device INFO
	dataSize = sizeof(device_info_msg)-3;
	device_info_msg[1] = dataSize & 0x00FF;
	device_info_msg[2] = (dataSize >> 8) & 0x00FF;
	memcpy(&device_info_msg[8+3], "01 Jan 2026", 12);
	memcpy(&device_info_msg[20+3], "Test Model", 11);
	memcpy(&device_info_msg[60+3], "Semantic Model", 15);
	device_info_msg[80+3] = 1;
	device_info_msg[81+3] = 2;
	
	// Dummy contact
	dataSize = sizeof(contact_resp)-3;
	contact_resp[1] = dataSize & 0x00FF;
	contact_resp[2] = (dataSize >> 8) & 0x00FF;
	memcpy(&contact_resp[1+3], contact_resp_pk, 32);
	contact_resp[33+3] = 1;
	contact_resp[34+3] = 2;
	contact_resp[35+3] = 2;
	memset(&contact_resp[36+3],0,64);
	memcpy(&contact_resp[36+3], "22:A0", 6);
	memset(&contact_resp[100+3],0,32);
	memcpy(&contact_resp[100+3], "Hangovers", 10);
	ulVal = 7000321;
	memcpy(&contact_resp[132+3], &ulVal, 4);
	ulVal = (ULONG)-1003499;
	memcpy(&contact_resp[136+3], &ulVal, 4);
	ulVal = (ULONG)3801103;
	memcpy(&contact_resp[140+3], &ulVal, 4);
	ulVal = (ULONG)epochTime(NULL);
	ulVal = LONG_BYTE_SWAP(ulVal);
	memcpy(&contact_resp[144+3], &ulVal, 4);

	meshcoreConnect(mesh, TRUE);
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // load start message
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, self_info_msg, sizeof(self_info_msg)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // load query message
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // tick - waiting 
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, device_info_msg, sizeof(device_info_msg)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // load time setting
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, ok_resp, sizeof(ok_resp)))){goto terminate;}
	
	// Contacts
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // request contacts
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, contact_start_resp, sizeof(contact_start_resp)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // tick - waiting for contacts
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, contact_resp, sizeof(contact_resp)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, contact_resp, sizeof(contact_resp)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // tick - waiting for contacts
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, contact_end_resp, sizeof(contact_end_resp)))){goto terminate;}
	
	// Channels
	for(i=0;i<8;i++){
		resp_code_channel_info[4] = (UBYTE)i;
		if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // request channel 0
		if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_channel_info, sizeof(resp_code_channel_info)))){goto terminate;}
	}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_contact_msg_recv, sizeof(resp_code_contact_msg_recv)))){goto terminate;}
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_contact_msg_recv_type2, sizeof(resp_code_contact_msg_recv_type2)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_contact_msg_recv_v3, sizeof(resp_code_contact_msg_recv_v3)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, respcodecontactmsgrecvv3type2, sizeof(respcodecontactmsgrecvv3type2)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_channel_msg_recv, sizeof(resp_code_channel_msg_recv)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_channel_msg_recv_v3, sizeof(resp_code_channel_msg_recv_v3)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_channel_data_recv, sizeof(resp_code_channel_data_recv)))){goto terminate;}	
	if(!isMeshcoreOK(meshcoreTick(mesh))){goto terminate;} // CMD_SYNC_NEXT_MESSAGE
	if(!isMeshcoreOK(meshcoreFromRadio(mesh, resp_code_no_more_messages, sizeof(resp_code_no_more_messages)))){goto terminate;}	

	

terminate:
	return 0;
}

int loop(struct Meshcore *mesh, struct IORequest *tmr)
{
	ULONG sig = 1 << tmr->io_Message.mn_ReplyPort->mp_SigBit;
	ULONG sigs = 0;
	BOOL bExit = FALSE ;
	
	((struct timerequest*)tmr)->tr_time.tv_secs = 1;
	((struct timerequest*)tmr)->tr_time.tv_micro = 0;
	while(!bExit){
		// Stop old timers
		if (!CheckIO(tmr) && tmr->io_Command == TR_ADDREQUEST){
			AbortIO(tmr);
			WaitIO(tmr);
		}
		tmr->io_Command = TR_ADDREQUEST;	
		SendIO(tmr);
		
		sigs = Wait(SIGBREAKF_CTRL_C | sig);
		if ((sigs & sig) == 0){
			if (!CheckIO(tmr)){
				AbortIO(tmr);
			}
		}
		WaitIO(tmr);

		SetSignal(0, sig);
		
		if (sigs & sig){
			if (isMeshcoreStopError(meshcoreTick(mesh))){
				bExit = TRUE ;
			}
		}
	}
	return 0;
}

int main(int argc, char **argv)
{
	enum meshcore_return ret;
	struct MeshcoreInterface iface;
	struct Meshcore *mesh = NULL;
	struct IORequest *io = NULL ;
	struct MsgPort *p = NULL;
	BOOL initMesh = FALSE;
	
	if (!(p=CreateMsgPort())){
		printf("Cannot create message port\n");
		goto exit;
	}
	
	if (!(io=CreateIORequest(p, sizeof(struct timerequest)))){
		printf("Failed to create IO request\n");
		goto exit;
	}
	
	if (!(mesh=AllocVec(sizeof(struct Meshcore), MEMF_CLEAR | MEMF_ANY))){
		printf("Failed to allocate memory for Meshcore\n");
		goto exit;
	}
	
	memset(&iface, 0, sizeof(struct MeshcoreInterface));
	iface.context = NULL;
	iface.fnToRadio = writeRadio;
	iface.fnEpochTime = epochTime;
	
	if (OpenDevice("timer.device", 0, io, 0) != 0){
		printf("Failed to open timer.device\n");
		goto exit;
	}
	TimerBase = io->io_Device;
	
	if ((ret=meshcoreInit(mesh, companion_serial, &iface)) != ok){
		printf("Couldn't initialise Meshcore\n");
		goto exit;
	}
	initMesh = TRUE ;
	
	startupTest(mesh);
	
exit:
	if (initMesh){
		meshcoreFree(mesh);
	}
	if (mesh){
		FreeVec(mesh);
	}
	if (TimerBase){
		CloseDevice(io);
	}
	if (io){
		DeleteIORequest(io);
	}
	if (p){
		DeleteMsgPort(p);
	}
	return 0;
}