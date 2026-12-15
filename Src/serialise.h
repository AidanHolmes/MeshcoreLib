/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        serialise.h
 * Description: database coversion to/from meshcore lib data structures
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
 
#ifndef __SERIALISE_H_
#define __SERIALISE_H_

// return lengths exclude terminators
unsigned short serialSignedToStr(char *str, unsigned short strlen, long val);
unsigned short serialUnsignedToStr(char *str, unsigned short strlen, unsigned long val);
unsigned short serialByteToHex(char *hex, unsigned char *data, unsigned short len);
unsigned short serialByteToBase64(char *base64, unsigned char *data, unsigned short len);

// Return lengths are chars processed from database string. Specify the DB string field terminator - usually '|'
// Output written to data stream. Bytes written should be fixed and predictable
unsigned short serialHexToByte(unsigned char *data, char *hex, unsigned short datalen, unsigned char reverse, char dbFieldTerminator);
unsigned short serialBase64ToBytes(unsigned char *data, char *base64, unsigned char pad, unsigned short len, char dbFieldTerminator);
unsigned short serialStrToNumber(unsigned char *data, char *str, unsigned short numbytes, unsigned char lend, char dbFieldTerminator);

// Returns number from byte stream as either big or little endian. Return is in big-endian Ulong
unsigned long readNumber(unsigned char *ptr, unsigned char bytelen, unsigned char islittleendian);

// specify output string (must be able to hold max length of format specifier), formatter string and data source.
// Returns number of bytes written to serialOut.
/*
 * format string consists of multiple type, subtype and length specifiers separated by a colon
 *   e.g. "xb:u10:c32" encodes a string output with hex byte value, unsigned 10 char number and 32 char string
 *   formats:
 *     u - unsigned number (little endian - reversed), and either a string length or b, l, s specifier
 *     U - unsigned number (big endian - unchanged), and either a string length or b, l, s specifier
 *     d - signed number (little endian - reversed), and either a string length or b, l, s specifier
 *     D - signed number (big endian - unchanged), and either a string length or b, l, s specifier
 *     x - hex string (little endian and reversed) with either a string length or b, l, s specifier. A length is number of bytes.
 *     X - hex string (big endian and unchanged) with either a string length or b, l, s specifier. A length is number of bytes.
 *     = - base64 string with a mandatory length specifier. String must be at least 6 chars long. A length is number of bytes.
 *     c - literal char string copy. Mandatory length required. Replaces some string values with '?' if unknown or | \n \r
 *     p - pad instruction to skip the length value of bytes from input data.
 *     # - add literal string value following the # char to the database entry, or nothing if no chars follow
 *
 *   sub types:
 *     b - byte value
 *     s - short 16 bit value
 *     l - long 32 bit value
 *     v - read remaining data in data buffer. Don't use with u or d types
 *   unsigned and signed numbers default to long 32 bit values if no sub type given.
 *   sub types can also have a length specified, in which case the lowest of the type or the length is used in output.
 *   this is especially useful to ensure v is constrained by a max length that can be used to stop buffer overflow
*/
unsigned short serialiseData(char *serialOut, unsigned short serialLen, char *format, unsigned char *data, unsigned short len);

/*
 * format string consists of multiple type, subtype and length specifiers separated by a colon
 *   e.g. "X16:ib:c130" encodes a string output with hex byte value, unsigned 10 char number and 32 char string
 *   formats:
 *     i - signed or unsigned number, and b, l, s specifier
 *     I - signed or unsigned number as above but network byte order (big-endian)
 *     x - hex string with either a string length or b, l, s specifier. A length is number of bytes to output. Remaining bytes will be padded zero.
 *     X - hex string as above but network byte order (big-endian)
 *     = - base64 string with a mandatory length specifier. A length is number of bytes to convert.
 *     c - literal char string copy. Mandatory length required. Pads with nulls if string shorter than length provided
 *     p - pad instruction to set zeros in output data. Useful for structure alignment or skipping attributes
 *     # - skip data field and move onto next field. Useful for output data not applicable to data structure
 *
 *   sub types:
 *     b - byte value
 *     s - short 16 bit value
 *     l - long 32 bit value
 *
 *   All length specifiers are required and the code will pad output to this length
*/
unsigned short deserialiseData(unsigned char *data, char *format, char *serialIn, char dbFieldTerminator);

#endif