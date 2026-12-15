 /*
 * Product:     Amiga Meshcore library
 * File:        command.h
 * Description: meshcore command handling functions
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

#ifndef __H_CMD_MESHCORE
#define __H_CMD_MESHCORE
#include "meshcore.h"

void resetTransitions(struct MeshCommand *command);
BOOL addTransition(struct MeshCommand *command, UBYTE response, enum meshcore_state newState, BOOL persist, t_fnDoCmd fncmd);
void removeTransition(struct MeshCommand *command, UBYTE response);
void initCommand(struct MeshCommand *command, UBYTE *frame, UWORD len, ULONG time);

// copies all transitions and callback functions. Creates new command in queue. Returns command message pointer
// into newcmd if not NULL.
enum meshcore_return cloneCommand(struct Meshcore *root, struct MeshCommand **newcmd, struct MeshCommand *cmd);
// Set head or tail postion for clone
enum meshcore_return cloneCommandAt(struct Meshcore *root, struct MeshCommand **newcmd, struct MeshCommand *cmd, BOOL last);
// Utility to copy a command from cmdfrom to cmdto. cmdto must be a queue command
// with valid Node structure to work. Node will not be copied.
void copyCommand(struct MeshCommand *cmdto, struct MeshCommand *cmdfrom);
#endif