/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        serialtest.c
 * Description: test code for serialise module
 * Changes:     v1.0 initial version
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

#include "serialise.h"
#include "meshlibtypes.h"
#include <stdio.h>
#include <string.h>

void testcontact(void)
{
	//id:i6|pk:c64|type:n3|flags:c2|path:c64|name:c32|lastadvert:n10|lat:n10|lon:n10|lastmod:n10

	char fmtContact[] = "Il:X32:Ib:X1:c64:c32:Il:Il:Il:Il";
	char tstStr[] = "5|7BAC69745306FB12E138E484BD9BD97DD970FE802D53B81FF49B75C943B36AEC|2|00||M9LPZ Base Repeater|790833869|52503569|-9201826|790833907|";
	struct MeshContactInfo info;
	memset(&info, 0, sizeof(struct MeshContactInfo ));
	deserialiseData((unsigned char*)&info, fmtContact, tstStr, '|');
	
}

void testmessage(void)
{
	//id:i6|snr:n4|prefixpk:c12|channel:n3|pathlen:n3|path:c64|type:n2|sendertime:n10|signature:c8|text:c255

	char fmtMessage[] = "Il:Ib:X6:Ib:Ib:#:Ib:Il:X4:c255";
	char tstStr[] = "1|54||1|64||0|791031380||Wthrp: Seeing if this gets received on my other radio|";
	struct MeshMessageInfo info;
	memset(&info, 0, sizeof(struct MeshMessageInfo ));
	deserialiseData((unsigned char*)&info, fmtMessage, tstStr, '|');
	
}

void serialcontact(void)
{
	char fmt[] = "x32:ub3:xb:p1:c64:c32:ul10:dl10:dl10:ul10";
	char filecontact[200] ;
	char dbformat[300];
	int ret ;
	UWORD len, framelen ;
	FILE *f;
	
	f=fopen("longeaton.contact", "rb");
	if (!f){
		return;
	}
	fseek(f, 0, SEEK_END);
	len = ftell(f);
	fseek(f,0,SEEK_SET);
	if (len > 200){
		len = 200;
	}
	len = fread(filecontact, len, 1, f);
	if (len > 0){
		framelen = (filecontact[2] << 8) | filecontact[1];
	
		// Add initial index as this isn't in the frame data
		dbformat[0] = '0';
		dbformat[1] = '|';
		serialiseData(&dbformat[2], 300-2, fmt, &filecontact[4], framelen);
	}
}

int main(int argc, char **argv)
{
	testcontact();
	testmessage();
	serialcontact();
	
	return 0;
}