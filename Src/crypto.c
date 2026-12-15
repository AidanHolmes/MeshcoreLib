 /*
 * Product:     Amiga Meshcore library
 * File:        crypto.c
 * Description: Cryptography module code
 * Changes:     v1.0 code for Amiga OS 3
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

#include "crypto.h"
#include <string.h>
#include <stdlib.h>

// ASM function
void SHA256Acc(const void* buffer, ULONG* hash, ULONG count);


void sha256(UBYTE *buffer, ULONG len, ULONG *hash)
{
	const ULONG chunks = 64;
	UBYTE lastBuf[64*2] ;
	ULONG remaining, blocks;
	UBYTE *p;
	hash[0] = 0x6a09e667;  hash[1] = 0xbb67ae85;
	hash[2] = 0x3c6ef372;  hash[3] = 0xa54ff53a;
	hash[4] = 0x510e527f;  hash[5] = 0x9b05688c;
	hash[6] = 0x1f83d9ab;  hash[7] = 0x5be0cd19;
	
	blocks = len/chunks;
	if (blocks > 0){
		SHA256Acc(buffer, hash, blocks);
	}
	remaining = len % chunks;
	
	memset(lastBuf, 0, 64*2);
	memcpy(lastBuf, buffer + (blocks*chunks), remaining);
	
	p = lastBuf; // point to 2 block buffer 
	lastBuf[remaining] = 0x80; // write bit ending
	if ((chunks - remaining) < 8){ // if not enough space for len then move to next block
		p = lastBuf + chunks;
	}
	p[62] = len >> 29; // write len
	p[63] = len << 3;

	// final hash round
	SHA256Acc(lastBuf, hash, (p>lastBuf)?2:1);
}
