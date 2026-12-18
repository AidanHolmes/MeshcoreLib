/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        serialise.c
 * Description: database coversion to/from meshcore lib data structures
 * Changes:     v1.0 initial version
 *              v1.1 defect processing # literals fixed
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

static char chartonum(char dec)
{
	char out = 0;
	if (dec >= '0' && dec <= '9'){
		out = dec - '0';
	}
	return out;
}

static unsigned short parseLen(char **str)
{
	unsigned short num = 0;
	
	while (**str != ':' && **str != '\0'){
		num *= 10;
		num += (unsigned short)chartonum(**str);
		(*str) += 1;
	}
	
	return num;
}

// Return chars read from src. dstLen includes space for terminator
static unsigned short copyStrPad(char *dst, char *src, unsigned char pad, unsigned short dstLen, char dbFieldTerminator)
{
	char *p, *d;
	unsigned short copiedLen,i;
	
	// Copy up to terminator or dstLen minus room for terminator
	for(copiedLen=0,p=src,d=dst; *p && copiedLen < (dstLen-1) && *p != dbFieldTerminator; copiedLen++,p++){
		*d++ = *p;
	}
	
	// What's left to pad? copiedLen equals count of chars copied
	dstLen -= copiedLen;
	for (i = 1; i < dstLen;i++){ // start at 1 to ensure we leave room for terminator
		*d++ = pad;
	}
	*d = '\0';
	
	return copiedLen;
}


static unsigned short copyStr(char *dst, char *src, unsigned short len)
{
	unsigned short i;
	if (len == 0) return 0;
	
	// Sanitise string for use with database. 
	// TO DO: think about UTF8 encoding
	for(i=0;*src && i < len;i++){
		switch (*src){
			case '|':
			case '\r':
			case '\n':
			case 0x7F:
				*dst++ = '?';
				src++;
				break;
			default:
				if (*src < 20 || (*src >=128 && *src <=159)){
					*dst++ = '?';
					src++;
				}else{
					*dst++ = *src++;
				}
		}
	}
	*dst = '\0';
	return (unsigned short)(i);
}

unsigned long readNumber(unsigned char *ptr, unsigned char bytelen, unsigned char islittleendian)
{
	unsigned short i;
	unsigned long val = 0;
	if (bytelen > 0){
		for (i=0;i<bytelen;i++){
			if (islittleendian){
				val |= (ptr[i] << (i * 8)); // little-endian
			}else{
				val |= (ptr[i] << ((bytelen-i-1) * 8)); // big-endian
			}
		}
	}
	return val;
}

unsigned short deserialiseData(unsigned char *data, char *format, char *serialIn, char dbFieldTerminator)
{
	char type, *f=format, *p=0, *d=data, *litstart, *litend;
	unsigned char reversebytes=0;
	unsigned short numbytes = 0, i;
	
	for(p=serialIn; *p && *f; ){
		numbytes = 0;
		reversebytes = 0;
		type = *f++;
		litstart = litend = f;
		switch (*f){
			case 'l':
				numbytes = 4;
				break;
			case 's':
				numbytes = 2;
				break;
			case 'b':
				numbytes = 1;
				break;
			default:
				if(*f >= '0' && *f <= '9'){
					numbytes = parseLen(&f);
				}else{
					// what is this? A literal?
					while(*f != ':' && *f != '\0'){
						f++;
					}
					litend = f-1;
					if (litend > litstart) litend = litstart;
				}
				break;
		}
		switch(type){
			case 'x': // hexstring little endian (reverse bytes)
				reversebytes = 1;
			case 'X': // hexstring big-endian bytes
				p += serialHexToByte(d, p, numbytes, reversebytes, dbFieldTerminator);
				d += numbytes;
				break;
			case 'i': // little-endian
				reversebytes = 1;
			case 'I': // big-endian
				p += serialStrToNumber(d, p, numbytes, reversebytes, dbFieldTerminator);
				d += numbytes;
				break;
			case 'c': // string
				p += copyStrPad(d, p, 0, numbytes, dbFieldTerminator);
				d += numbytes;
				break;
			case '=': // base64
				p+= serialBase64ToBytes(d, p, 0, numbytes, dbFieldTerminator);
				d += numbytes;
				break;
			case 'p': // byte padding (zeros)
				for(i=0;i<numbytes;i++){
					*d++ = 0;
				}
				break;
			case '#': // skip this field
				for (;*p != '\0' && *p != dbFieldTerminator;p++);
				break;
			default:
				goto cleanup;
		}
		for (;*f && *f != ':';f++); // eat remaining info in format field
		if (*f == ':'){
			*f++; // move to next identifier
		}
		if (type != 'p'){
			for (;*p && *p != dbFieldTerminator;p++); // eat remaining data in field
			if (*p == dbFieldTerminator) p++; // jump field terminator to start of new data field
		}
	}
	
cleanup:
	return (unsigned short)(d-data);
}

unsigned short serialiseData(char *serialOut, unsigned short serialLen, char *format, unsigned char *data, unsigned short len)
{
	unsigned short i, num, defnum, outi, numbytes, endianflag;
	unsigned char *f=format, type, numtype, *litstart, *litend;
	unsigned long val ;
	
	for (i=0, outi=0; i<(len) && outi < (serialLen-1);){ // -1 to allow for terminator
		num = 0;
		defnum = 0; // default lengths based on type
		val = 0;
		type = *f++;
		numtype = 0;
		numbytes = 4; // default to long type if unspecified
		litstart = f;
		endianflag = 1;
		if (*f >= 'a' && *f <= 'z'){ // do we have another type specifier?
			numtype = *f++;
			switch (numtype){ // read number type specifier
				case 'l': // long 32 bit type
					numbytes = 4;
					if (type == 'x') defnum = numbytes;
					else if (type == 'u') defnum = 11; // including terminator
					else defnum = 12; // including any sign and terminator
					break;
				case 's': // short 16 bit type
					numbytes = 2;
					if (type == 'x') defnum = numbytes;
					else if (type == 'u') defnum = 7; // including terminator
					else defnum = 8; // including any sign and terminator
					break;
				case 'b': // 8 bit byte type 
					numbytes = 1;
					if (type == 'x') defnum = numbytes;
					else if (type == 'u') defnum = 4; // including terminator
					else defnum = 5; // including any sign and terminator
					break;
				case 'v': // Variable final parameter (up to end of data). Applies to string, hex and padding
					defnum = numbytes = len - i;
					break;					
				default:
					// unknown
					goto cleanup;
			}
		}
		
		while (*f != ':' && *f != '\0'){
			num *= 10;
			num += (unsigned short)chartonum(*f++);
		}
		litend = f-1; // exclude terminator or : ending
		//if (litend < litstart) litend = litstart; // check litend doesn't start before litstart
		
		*f++; // Move to next set of identifiers. May be over the terminator but f isn't read again below
		
		// if no length specified then use default num or the smallest of num and defnum
		if (num == 0 || (defnum > 0 && defnum < num)){
			num = defnum;
		}			
		

		switch(type){
			case 'D':
				endianflag = 0;
			case 'd': // signed string
				val = readNumber(&data[i], numbytes, endianflag);
				i+=numbytes;
				outi += serialSignedToStr(&serialOut[outi], num+1, (long)val);
				break;
			case 'U':
				endianflag = 0;
			case 'u': // unsigned num
				val = readNumber(&data[i], numbytes, endianflag);
				i+=numbytes;
				outi += serialUnsignedToStr(&serialOut[outi], num+1, val);
				break;
			case 'X':
				endianflag = 0;
			case 'x': // hex string
				if (numtype != 0){
					val = readNumber(&data[i], numbytes, endianflag);
					i+=numbytes;
					outi += serialByteToHex(&serialOut[outi], ((unsigned char*)&val)+(4-numbytes), numbytes);
				}else{
					outi += serialByteToHex(&serialOut[outi], &data[i], num);
					i+=num;
				}
				break;
			case '=': // base64 encoding. Smallest string is 6 bytes output 4 + '=='
				outi += serialByteToBase64(&serialOut[outi], &data[i], num); // reverse of above to work out bytes
				i+=num;
				break;
			case 'c': // char string
				outi += copyStr(&serialOut[outi], &data[i], num);
				i += num;
				break;
			case 'p': // padding - skip bytes from data buffer
				i += num;
				break;
			case '#': // represents a literal entry to add to db field. Acts to skip field and add default data (or blank)
				if (litend >= litstart){
					outi += copyStr(&serialOut[outi], litstart, (litend-litstart)+1);
				}
				break;
			default:
				// unknown
				goto cleanup;
		}

		if (outi+1 >= (serialLen-2)){
			// issue with potential buffer overflow
			serialOut[serialLen-2] = '|';
			serialOut[serialLen-1] = '\0';
			return (unsigned short)(serialLen-(unsigned short)1); // exit as safely as we can
		}
		if (type != 'p'){
			serialOut[outi++] = '|'; // append field separator
			serialOut[outi] = '\0';
		}
	}

cleanup:
	serialOut[outi] = '\0';
	return outi;
}

unsigned short serialHexToByte(unsigned char *data, char *hex, unsigned short datalen, unsigned char reverse, char dbFieldTerminator)
{
	unsigned short i, copied, nibble;
	char *h;
	unsigned char out;
	i = reverse==0?0:datalen;
	for (h = hex; *h && *h != dbFieldTerminator; ){
		if ((reverse != 0 && i == 0) || (reverse == 0 && i >= datalen)){
			break;
		}
		for(out = 0,nibble =0; nibble < 2 && *h; nibble++, h++){
			out <<= 4;
			if (*h >= '0' && *h <= '9'){
				out |= *h - '0';
			}else if(*h >= 'A' && *h <= 'F'){
				out |= (*h - 'A') + 10;
			}else if(*h >= 'a' && *h <= 'f'){
				out |= (*h - 'a') + 10;
			}
			//else{
				// invalid hex
			//}
		}
		if (reverse){
			data[--i] = out;
		}else{
			data[i++] = out;
		}
	}
	copied = h-hex;
	
	if (reverse == 0){
		for(; i < datalen;i++){
			data[i] = 0; // pad with zero
		}
	}else{
		for(; i != 0; i--){
			data[i-1] = 0;// pad with zero
		}
	}
	return copied;
}

unsigned short serialByteToHex(char *hex, unsigned char *data, unsigned short len)
{
	unsigned short i;
	char out;
	unsigned char nibble;
	for (i=0;i<len*2;i++){		
		nibble = (data[i/2] >> (4*((i+1)&0x01))) & 0x0F;
		if (nibble < 10){
			out = '0' + nibble;
		}else{
			out = 'A' + (nibble-10);
		}
		hex[i]=out;
	}
	hex[i] = '\0';
	return i;
}

unsigned short serialBase64ToBytes(unsigned char *data, char *base64, unsigned char pad, unsigned short len, char dbFieldTerminator)
{
	unsigned short i, j=0, shift=0 ;
	unsigned long tmp=0;
	unsigned char end = 0;
	
	for (i=0; base64[i]; i++){
		if (base64[i] >= 'A' && base64[i] <= 'Z'){
			tmp |= base64[i] - 'A';
		}else if(base64[i] >= 'a' && base64[i] <= 'z'){
			tmp |= (base64[i] - 'a')+25;
		}else if (base64[i] >= '0' && base64[i] <= '9'){
			tmp |= (base64[i] - '0')+51 ;
		}else if (base64[i] == '+'){
			tmp |= 61;
		}else if (base64[i] == '/'){
			tmp |= 62;
		}
		
		if (base64[i] != '='){
			tmp <<= 6;
			++shift;
		}
		
		if (base64[i] == '\0' || base64[i] == dbFieldTerminator){
			end = 1; // unexpected but process remaining data and exit;
		}
		
		if ((i+1)%4 == 0 || end){
			for (; shift !=0; shift--){
				data[j++] = (unsigned char)(tmp & 0x0000003F);
				tmp >>= 6;
			}
			tmp = 0;
			shift = 0;
		}
		
		if (end) break;
	}
		
	for (; j < len-j; j++){
		data[j] = pad;
	}

	return i;
}

unsigned short serialByteToBase64(char *base64, unsigned char *data, unsigned short len)
{
	static const char encoding[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	unsigned short i, maxlen,outi=0, j, shift=0;
	unsigned long tmp=0;
	
	maxlen = ((len +2) / 3) * 3;
	for (i=0;i<maxlen;i++){
		if(i<len){
			// move bytes from data buffer
			tmp |= data[i] << ((i%3) * 8);
			shift++;
		}
		
		if ((i+1)%3 == 0){  // 3 bytes processed into tmp which creates 4 output bytes
			if (shift == 3){
				shift = 4;
			}else{
				shift +=1;
			}
			for(j=0;j<shift;j++){ // 4 bytes encoded out
				base64[outi++] = encoding[tmp & 0x0000003F];
				tmp >>= 6;
			}
			for(j=0; j < 4-shift;j++){
				base64[outi++] = '=';
			}
			tmp = 0;
			shift=0;
		}
	}
	
exit:
	base64[outi] = '\0';
	
	return outi;
}

unsigned short serialSignedToStr(char *str, unsigned short strlen, long val)
{
	unsigned short i=0,numlen=0;
	unsigned long calval ;

	if (strlen >= 3){
		if (val < 0){
			*str++ = '-';
		}
		return serialUnsignedToStr(str,strlen-1,val);
	}
	return 0;
}

unsigned short serialStrToNumber(unsigned char *data, char *str, unsigned short numbytes, unsigned char lend, char dbFieldTerminator)
{
	char *p=str;
	unsigned long num = 0;
	unsigned char i=1, isneg = 0; // 1 based number index into data
	if (!lend){
		i = numbytes;
	}
	// Read the number from database field format
	if (*p == '-' && p == str){ // if first char is minus sign
		isneg = 1;
		p++;
	}
	while (*p != dbFieldTerminator && *p != '\0'){
		num *= 10;
		num += (unsigned short)chartonum(*p++);
	}
	
	if (isneg){
		num = (unsigned long)(0 - (long)num); // convert to 2s compliment bytes
	}
	
	while (1){
		data[i-1] = (unsigned char)(num & 0x000000FF);
		num = num >> 8;
		if (lend){ // load least significant byte to most significant byte in data
			++i; // work forwards through data
			if (i > numbytes){
				break; // exit loop
			}
		}else{ // load least significant byte to least significant byte in data
			--i; // work backwards through data
			if (i == 0){
				break; // exit loop
			}
		}
	}
	
	return (unsigned short)(p-str); // return bytes read from str
}

unsigned short serialUnsignedToStr(char *str, unsigned short strlen, unsigned long val)
{
	unsigned short i=0,numlen=0;
	unsigned long calval ;
	
	if (strlen >= 2){
		str[i] = '0';
		str[i+1] = '\0';

		calval = val;
		for(numlen=0;calval > 0; numlen++){
			calval /= 10;
		}
		if (numlen == 0) return 1;
		if (strlen-1 < numlen) numlen = strlen-1;
		for(i=numlen;i != 0;i--){
			str[i-1] = (val%10) + '0';
			val /= 10;
		}

		str[numlen] = '\0';
		return numlen;
	}
	return 0;
}