 /*
 * Product:     Amiga Meshcore library
 * File:        crypto.h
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

#ifndef __CRYPTO_H
#define __CRYPTO_H
#include <exec/types.h>

// SHA256 from buffer. Result in hash
// hash must be ULONG[8]
void sha256(UBYTE *buffer, ULONG len, ULONG *hash);


#endif