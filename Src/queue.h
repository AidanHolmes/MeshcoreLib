/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        queue.h
 * Description: meshcore queue handling functions
 * Changes:     v1.0 initial code release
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
  
#ifndef	__MESH_CONNECTION_POOL
#define	__MESH_CONNECTION_POOL

#include <proto/exec.h>
#include <exec/types.h>
#include <exec/devices.h>

struct MESH_Queue_Pool{
	UWORD free_queue_length;
	struct List free_queue ;		// global queue allocation
	void *pool_ptr;
	UWORD type_size; // size of a message in the pool queue
};

struct MESH_Queue{
	struct List free_queue;
	struct List item_queue;
	UWORD free_queue_length;
	UWORD item_queue_length;
	struct MESH_Queue_Pool *pool ; // original pool or null for dynamic
	UWORD type_size; // size of a message in the queue
	BOOL pool_deleted; // should deleted dynamic messages be deleted or added to the free list for later reuse?
	BOOL initialised;
};

BOOL MESH_Initialise_Pool_Queue(struct MESH_Queue_Pool *pool, UWORD type_size, UWORD pool_size);
void MESH_Free_Pool_Queue(struct MESH_Queue_Pool *pool);

void MESH_Initialise_Queue(struct MESH_Queue_Pool *pool, struct MESH_Queue *queue, UWORD queue_size);
void MESH_Resize_Queue(struct MESH_Queue *queue, UWORD new_queue_size);

// Queue is dynamically allocated as needed. 
// if the pool_deleted option is TRUE then the dynamic queue will reuse previously deleted allocations
void MESH_Initialise_Dynamic_Queue(struct MESH_Queue *queue, UWORD type_size, BOOL pool_deleted);

// Generic to any queue type
void MESH_Remove_Item_Pos(struct MESH_Queue *queue, WORD pos);
void MESH_Remove_Item(struct MESH_Queue *queue, struct Node *n);
struct Node* MESH_Add_New_Item(struct MESH_Queue *queue, BOOL atEnd);
// MESH_Reset_Queue: Removes all items and pushes back to free queue within the queue. Will delete from dynamic queue if not set to pool
void MESH_Reset_Queue(struct MESH_Queue *queue); 
// MESH_Free_Queue: Cleans up a queue by sending back to pool (if created from pool) or deleting allocated
void MESH_Free_Queue(struct MESH_Queue *queue); 

// Use to access the first node held in the queue
struct Node* MESH_Get_Queue_Head(struct MESH_Queue *queue);

// Checks for empty and only returns a node if there's a final record in queue
struct Node* MESH_Queue_Tail(struct MESH_Queue *queue);

// Pass in a null current node to return first item in list and then pass in last returned
// node to iterate until NULL is returned (end of queue)
struct Node* MESH_Queue_Next(struct MESH_Queue *queue, struct Node *current);

// Check if empty, this is a must have check if iterating from the MESH_Get_Queue_Head call. 
// Not required if iterating from MESH_Queue_Next call.
BOOL MESH_Is_Empty(struct MESH_Queue *queue);

#endif