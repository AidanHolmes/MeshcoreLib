 /*
 * Product:     Amiga Meshcore library
 * File:        channel.h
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

#ifndef __MESHCORE_CHANNEL_H___
#define __MESHCORE_CHANNEL_H___

#include "meshcore.h"

// Operations on linked list of channels
struct MeshcoreChannel* addChannel(struct Meshcore *root, UBYTE idx);
struct MeshcoreChannel* getChannel(struct Meshcore *root, UBYTE idx);
void deleteChannel(struct Meshcore *root, UBYTE idx);
void freeAllChannels(struct Meshcore *root);

// DB operation
BOOL openChannelMessages(struct Meshcore *root, UBYTE idx);

// Messaging to radio operation
enum meshcore_return createRadioChannel(struct Meshcore *root, char *name, UBYTE *pk);
enum meshcore_return deleteRadioChannel(struct Meshcore *root, UBYTE idx);
#endif