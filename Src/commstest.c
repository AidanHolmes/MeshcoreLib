 /*
 * Product:     Amiga Meshcore library
 * File:        commstest.c
 * Description: startup code test with a companion radio
 * Changes:     v1.0 CommsTest code for Amiga OS 3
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

#include <proto/timer.h>
#include <devices/timer.h>
#include <exec/io.h>
#include <exec/types.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>
#include <exec/devices.h>
#include <devices/serial.h>
#include "meshcore_defines.h"

#define LONG_BYTE_SWAP(L) (((L >> 24) & 0x000000FF) | ((L >> 8) & 0x0000FF00) | ((L << 8) & 0x00FF0000) | ((L << 24) & 0xFF000000))

#define MAXBUFFER 20

struct Device* TimerBase = NULL;

BOOL sendStartCmd(struct IOExtSer *serior)
{
	UBYTE startCmd[] = {'<', 0x0D, 0x00, CMD_APP_START, 0, 0,0,0,0,0,0,'A','m','i','g','a'}; // TO DO - allow config of client name
	BYTE err;
	serior->IOSer.io_Length = sizeof(startCmd) ;
	serior->IOSer.io_Data = (APTR)startCmd;
	serior->IOSer.io_Command = CMD_WRITE ;
	err = DoIO((struct IORequest *)serior); // Needs to be DoIO to avoid write overlaps
	if (err > 0){
		return FALSE;
	}
	return TRUE ;
}

void reportFrame(UBYTE *buffer, UWORD len)
{
	if (len == 0){
		printf("No data returned, error\n");
		return;
	}
	printf("Frame ID %u\n", buffer[0]);
	if (len < 58){
		printf("Unexpected frame length %u, expecting 58 or more\n", len);
		return;
	}
	
	if (buffer[0] == 5){
		printf("RESP_CODE_SELF_INFO received:\n");
		printf(" type = %u\n", buffer[1]);
		buffer[len] = '\0';
		printf(" name = %s\n", &buffer[58]);
	}
}

ULONG waitTO(struct IORequest *tmr, UWORD secs, ULONG othersigs)
{
	ULONG sig = 1 << tmr->io_Message.mn_ReplyPort->mp_SigBit;
	ULONG sigs;
	
	((struct timerequest*)tmr)->tr_time.tv_secs = secs;
	((struct timerequest*)tmr)->tr_time.tv_micro = 0;
	
	// Stop old timers
	if (!CheckIO(tmr) && tmr->io_Command == TR_ADDREQUEST){
		AbortIO(tmr);
		WaitIO(tmr);
	}
	tmr->io_Command = TR_ADDREQUEST;	
	SendIO(tmr);
	
	sigs = Wait(sig | othersigs);
	if ((sigs & sig) == 0){
		if (!CheckIO(tmr)){
			AbortIO(tmr);
		}
	}
	WaitIO(tmr);

	SetSignal(0, sig);
	return (sigs & (~sig));
}

int startupTest(struct IORequest *tmr)
{
	ULONG sigs = 0, serialsig = 0;
	UWORD len;
	BOOL iorUsed = FALSE ;
	struct MsgPort *serport = NULL;
	struct IOExtSer *serior = NULL;
	UBYTE buffer[1024];
	
	tmr->io_Command = 0;
	
	serport = CreateMsgPort();
	if (!serport){
		printf("Cannot create serial message port\n");
		goto exit;
	}
	
	if (!(serior = (struct IOExtSer *) CreateIORequest(serport, sizeof(struct IOExtSer)))){
		printf("Cannot open IO request for serial comms\n");
		goto exit;
	}
	
	serialsig = 1 << serport->mp_SigBit;
	
	if (OpenDevice("serial.device",0,(struct IORequest*)serior,0) != 0){
		printf("Cannot open serial.device for comms\n");
		goto exit;
	}
	
	serior->io_SerFlags |= SERF_XDISABLED;
	serior->io_Baud = 9600;
	serior->IOSer.io_Command = SDCMD_SETPARAMS;
	if (DoIO((struct IORequest*)serior) != 0){
		printf("Failed to set baud and params for serial\n");
		goto exit;
	}
	iorUsed = TRUE;
	
	if (!sendStartCmd(serior)){
		printf("Couldn't send start cmd to device - serial failure\n");
		goto exit;
	}
	
	serior->IOSer.io_Command = CMD_READ;
	serior->IOSer.io_Length = 3;
	serior->IOSer.io_Data = buffer ;
	SendIO((struct IORequest *)serior);	
	
	sigs = waitTO(tmr, 5, serialsig);
	if (sigs ==0){
		// Time out from timer, no data received
		printf("Serial read frame header timed out\n");
		goto exit;
	}
	
	len = (buffer[2] << 8) | buffer[1];
	printf("Radio responded with frame of length %u. Reading frame...\n", len);
	
	serior->IOSer.io_Command = CMD_READ;
	serior->IOSer.io_Length = len;
	serior->IOSer.io_Data = buffer ;
	SendIO((struct IORequest *)serior);	

	sigs = waitTO(tmr, 5, serialsig);
	if (sigs ==0){
		// Time out from timer, no data received
		printf("Serial read failed to read frame\n");
		goto exit;
	}
	
	reportFrame(buffer, len);
	
exit:
	if (iorUsed){
		if (!CheckIO((struct IORequest *)serior)){ 
			AbortIO((struct IORequest *)serior);
			WaitIO((struct IORequest *)serior);
		}
	}
	
	if (serport){
		DeleteMsgPort(serport);
	}
	if (serior){
		CloseDevice((struct IORequest *)serior);
		DeleteIORequest((struct IORequest *)serior);
	}
	return 0;
}

int main(int argc, char **argv)
{
	struct IORequest *io = NULL ;
	struct MsgPort *p = NULL;
	
	if (!(p=CreateMsgPort())){
		printf("Cannot create message port\n");
		goto exit;
	}
	
	if (!(io=CreateIORequest(p, sizeof(struct timerequest)))){
		printf("Failed to create IO request\n");
		goto exit;
	}
	
	if (OpenDevice("timer.device", 0, io, 0) != 0){
		printf("Failed to open timer.device\n");
		goto exit;
	}
	TimerBase = io->io_Device;
	
	startupTest(io);
	
exit:
	if (TimerBase){
		if (io->io_Command == TR_ADDREQUEST){
			if (!CheckIO((struct IORequest *)io)){ 
				AbortIO((struct IORequest *)io);
				WaitIO((struct IORequest *)io);
			}
		}
		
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