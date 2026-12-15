 /*
 * Product:     Amiga Meshcore library
 * File:        command.c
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
 
#include "command.h"
#include "compatibility.h"
#include <proto/exec.h>
#include <string.h>

__INLINE__ void resetTransitions(struct MeshCommand *command)
{
	command->transitionCount = 0;
}

BOOL addTransition(struct MeshCommand *command, UBYTE response, enum meshcore_state newState, BOOL persist, t_fnDoCmd fncmd)
{
	UWORD i;
	
	// Check if we have this response already mapped and update if we do
	for(i=0;i<command->transitionCount;i++){
		if (command->transitions[i].responseCode == response){
			command->transitions[i].newState = newState;
			command->transitions[i].persist = persist;
			command->transitions[i].fnDoCmd = fncmd;
			return TRUE ;
		}
	}
	
	// Can we add a new transition?
	if (command->transitionCount +1 >= MESHCORE_MAX_TRANSITIONS){
		return FALSE;
	}
	
	// Add new transition
	command->transitions[command->transitionCount].responseCode = response;
	command->transitions[command->transitionCount].newState = newState;
	command->transitions[command->transitionCount].persist = persist;
	command->transitions[command->transitionCount].fnDoCmd = fncmd;
	command->transitionCount++;
	
	return TRUE;
}

__INLINE__ void removeTransition(struct MeshCommand *command, UBYTE response)
{
	UWORD i,j;
	
	// iterate though existing list and exclude the response we don't want
	for(i=0,j=0;i<command->transitionCount;i++){
		if (command->transitions[i].responseCode != response){
			command->transitions[j++] = command->transitions[i];
		}else{
			command->transitionCount--;
		}
	}
}

void copyCommand(struct MeshCommand *cmdto, struct MeshCommand *cmdfrom)
{
	// Copy the commands but don't alter the starting node struct due to this containing
	// unique links to lists in memory
	memcpy((UBYTE*)cmdto+(sizeof(struct Node)), (UBYTE*)cmdfrom+(sizeof(struct Node)), sizeof(struct MeshCommand) - sizeof(struct Node));
}

enum meshcore_return cloneCommandAt(struct Meshcore *root, struct MeshCommand **newcmd, struct MeshCommand *cmd, BOOL last)
{
	struct MeshCommand *command;
	
	if (newcmd) *newcmd = NULL;
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,last))){
		return queue_full_warn;
	}

	// Copy command content but not the node info
	copyCommand(command, cmd);
	
	
	// Reset retries and update created time
	command->retries = MESHCORE_DEF_RETRIES;
	command->createdTime = root->lastEpochTime;
	
	if (newcmd) *newcmd = command;
	return ok;
}

enum meshcore_return cloneCommand(struct Meshcore *root, struct MeshCommand **newcmd, struct MeshCommand *cmd)
{
	return cloneCommandAt(root, newcmd, cmd, TRUE);
}

void initCommand(struct MeshCommand *command, UBYTE *frame, UWORD len, ULONG time)
{
	if (len > MESHCORE_MAX_FRAME){ // defensive check of length
		len = MESHCORE_MAX_FRAME;
	}
	memcpy(command->frame, frame, len);
	command->length = len;
	command->createdTime = time;
	command->startedTime = 0;
	command->timeout = MESHCORE_DEFAULT_CMD_TIMEOUT;
	command->entryState = mesh_idle;
	command->retries = MESHCORE_DEF_RETRIES;
	resetTransitions(command);
}