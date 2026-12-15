 /*
 * Product:     Amiga Meshcore library
 * File:        testlib.c
 * Description: Test code to load meshcore.library
 * Changes:     v1.0 Amiga Meshcore test app for Amiga OS 3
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

#include <meshcore/libtypes.h>
#include <proto/meshcore.h>
#include "timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <dos/dos.h>

struct Library *MeshcoreBase = NULL ;

void printAllContacts(APTR handle)
{
	struct MeshContactInfo contact;

	contact.lastmod = 0;
	contact.hdr.recno = 0;

	printf("Printing all contacts\n");
	while (NextContactInfo(handle, contact.lastmod, contact.hdr.recno, &contact, 1) > 0){
		printf("Contact %u: %s - lastmod %u\n", contact.hdr.recno, contact.name, contact.lastmod);
	}
}


int main(int argc, char **argv)
{
	
	APTR handle = NULL ;
	struct IORequest *tmr = NULL;
	BYTE sigbit;
	ULONG sigmask = 0, sigs = 0, unit = 0, sigmesh = 0, events;
	BOOL serialOpen = FALSE ;
	struct EventInfo info;
	struct MeshContactInfo contact;
	struct MeshMessageInfo message;
	
	if (argc == 0){
		// Run from workbench
		return 0;
	}
	
	if (argc <= 1){
		printf("Arguments: %s <serial device> <unit>\n", argv[0]);
		return 0;
	}
	
	if (argc == 3){
		unit = atoi(argv[2]);
	}
	
	if (!(MeshcoreBase = OpenLibrary("meshcore.library", 0))){
		printf("Cannot open Meshcore library\n");
		return 20;
	}
	
	if (!(handle = AllocateHandle())){
		printf("Couldn't alloc handle\n") ;
		goto exit;
	}
	
	if (!(tmr = openTimer())){
		printf("Failed to open timer resource\n");
		goto exit;
	}
	
	if (!OpenSerial(handle, argv[1], unit, 9600)){
		printf("Cannot open serial device %s unit %u\n", argv[1], unit);
		goto exit;
	}
	
	if ((sigbit=GetSignal(handle)) < 0){
		printf("Cannot get signal\n");
		goto exit;
	}
	sigmesh = 1 << sigbit;
	
	serialOpen = TRUE ;
	
	printAllContacts(handle);
	printAllContacts(handle);
	
	printf("Listening for events. Press CTRL-C to exit\n");
	sigmask = SIGBREAKF_CTRL_C | sigmesh;
	for ( ; ; ){
		sigs = timerWaitTO(tmr, 1,0,sigmask);

		if (sigs & SIGBREAKF_CTRL_C){
			break;
		}
		if (sigs & sigmesh){
			
			// Sig received
			if (Connected(handle)){
				events = GetEvents(handle, FALSE); // don't clear events, let GetEventInfo clear individually
				printf("Events: 0x%08X\n", events);
				if (events & (1 << meshradio_contact)){
					GetEventInfo(handle, meshradio_contact, &info, TRUE);
					printf("Contact event received\n");
					if (info.eventID == meshradio_contact && info.status == ok){
						printf("Requesting NewContactInfo for key %u\n", info.key);
						if (NewContactInfo(handle, info.key, &contact, 1) > 0){
							do{
								printf("New/updated contact info for %s received\n", contact.name);
								printf("Requesting NextContactInfo with key %u and recno %u\n", contact.lastmod, contact.hdr.recno);
							}while(NextContactInfo(handle, contact.lastmod, contact.hdr.recno, &contact, 1) > 0);
						}
					}
				}
				
				if (events & (1 << meshradio_messagereceive)){
					GetEventInfo(handle, meshradio_messagereceive, &info, TRUE);
					printf("Message event received\n");
					if (info.eventID == meshradio_messagereceive && info.status == ok){
						printf("Requesting NewMessageInfo for key %u\n", info.key);
						if (NewMessageInfo(handle, info.channelID, info.key, &message, 1) > 0){
							do{
								printf("Message: channel %u, %s\n", message.channel, message.text);
								printf("Requesting NextMessageInfo with key %u and recno %u\n", message.id, message.hdr.recno);
							}while(NextMessageInfo(handle, info.channelID, message.id, message.hdr.recno, &message, 1) > 0);
						}
					}
				}
				
				if (events & (1 << meshradio_error)){
					GetEventInfo(handle, meshradio_error, &info, TRUE);
					printf("Error event received\n");
					if (info.eventID == meshradio_error){
						printf("Error: return status code %d\n", info.status);
					}
				}
			}

		}
		if (!sigs){
			//printf("Start of tick\n");
			if (!Connected(handle)){
				printf("Not connected\n");
				// lost connection, retry
				if (!OpenSerial(handle, argv[1], unit, 9600)){
					serialOpen = FALSE;
					printf("Cannot retry an open of serial device %s unit %u\n", argv[1], unit);
					goto exit;
				}
			}
		}
	}
	
exit:

	if (serialOpen){
		CloseSerial(handle);
	}
	if (handle){
		FreeHandle(handle);
	}
	if (tmr){
		timerCloseTimer(tmr);
	}
	CloseLibrary(MeshcoreBase);
	return 0;
}