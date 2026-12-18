 /*
 * Product:     Amiga Meshcore library
 * File:        events.h
 * Description: Meshcore event handling function module
 * Changes:     v1.0 code for Amiga OS 3
 *              v1.1 doSendDirectFailed command handler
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

#ifndef __H_EVENTS_MESHCORE
#define __H_EVENTS_MESHCORE
#include "meshcore.h"

// Utility
void initEvent(struct EventInfo *info, enum meshcore_event event, enum meshcore_return code);

// Collection of command triggered event responders
enum meshcore_return doContactProcessingStart(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doContactProcessingEnd(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doContactProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doChannelProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doDataProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doMessageProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doExitStartup(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doPacketSent(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doError(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doChannelTxtMessageSent(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doContactInfo(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doContactAddUpdate(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doContactRemove(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);

// Collection of push event responders
enum meshcore_return onPushCodeAdvert(struct Meshcore *root);
enum meshcore_return onPushNewAdvert(struct Meshcore *root);
enum meshcore_return onPathUpdated(struct Meshcore *root);
enum meshcore_return onSendConfirmed(struct Meshcore *root);
enum meshcore_return onMessageWaiting(struct Meshcore *root);

// Command callback functions to initialise command properly
enum meshcore_return fnScanAllChannelsCmd(struct Meshcore *root, struct MeshCommand *cmd);

// Command fail handlers
enum meshcore_return doSendDirectFailed(struct Meshcore *root, struct MeshCommand *acmd);










#endif