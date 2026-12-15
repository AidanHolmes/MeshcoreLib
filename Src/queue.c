/*
 * Product:     Amiga Meshcore library
 * File:        queue.c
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
 
#include "queue.h"
#include <exec/memory.h>
#include <string.h>
#include "compatibility.h"

static void _MESH_Free_Dynamic_Queue(struct MESH_Queue *queue);

__INLINE__ static void _MESH_reset_list(struct List *l)
{
	l->lh_Tail = NULL;
    l->lh_Head = (struct Node *)&l->lh_Tail;
    l->lh_TailPred = (struct Node *)&l->lh_Head;
}

BOOL MESH_Initialise_Pool_Queue(struct MESH_Queue_Pool *pool, UWORD type_size, UWORD pool_size)
{
	void *p = NULL;
	UWORD i = 0;
	
	_MESH_reset_list(&pool->free_queue);
	
	// Allocate block of memory for item pool
	pool->pool_ptr = AllocVec(type_size * pool_size, MEMF_PUBLIC | MEMF_CLEAR);
	if (!pool->pool_ptr){
		return FALSE ;
	}
	
	pool->free_queue_length = 0;

	// Link all the free items into the global pool
	for (p=pool->pool_ptr;i<pool_size;i++){
		AddTail(&pool->free_queue, (struct Node *)p);
		pool->free_queue_length++;
		p = (UBYTE *)p + type_size;
	}
	pool->type_size = type_size;
	
	return TRUE ;
}

void MESH_Free_Pool_Queue(struct MESH_Queue_Pool *pool)
{
	if (pool->pool_ptr){
		FreeVec(pool->pool_ptr);
	}
	pool->pool_ptr = NULL ;
}

void MESH_Initialise_Dynamic_Queue(struct MESH_Queue *queue, UWORD type_size, BOOL pool_deleted)
{
	_MESH_reset_list(&queue->free_queue);
	_MESH_reset_list(&queue->item_queue);
	queue->free_queue_length = 0;
	queue->item_queue_length = 0;
	queue->pool = NULL;
	queue->type_size = type_size;
	queue->pool_deleted = pool_deleted;
	
	queue->initialised = TRUE ;
}

void MESH_Initialise_Queue(struct MESH_Queue_Pool *pool, struct MESH_Queue *queue, UWORD queue_size)
{
	UWORD i = 0;
	struct Node *n = NULL ;
	
	_MESH_reset_list(&queue->free_queue);
	_MESH_reset_list(&queue->item_queue);
		
	if (queue_size > pool->free_queue_length){
		queue_size = pool->free_queue_length;
	}
	queue->free_queue_length = 0;
	queue->item_queue_length = 0;
	queue->pool = pool;
	queue->type_size = pool->type_size ; // inherit size from pool
	queue->pool_deleted = TRUE ; // this is what the queues do when using pool allocation
	
	// Allocate items to free queue
	for(i=0; i < queue_size;i++){
		n = RemHead((struct List *)&pool->free_queue);
		if (n){
			pool->free_queue_length--;
			AddHead(&queue->free_queue,n);
			queue->free_queue_length++;
		}
	}
	
	queue->initialised = TRUE ;
}

void MESH_Resize_Queue(struct MESH_Queue *queue, UWORD new_queue_size)
{
	UWORD i=0, diff=0;
	struct Node *n = NULL ;
	
	if (!queue->pool){
		return ; // not for dynamic lists as they resize as needed
	}
	
	if (queue->free_queue_length + queue->item_queue_length < new_queue_size){
		// Increase allocation
		diff = new_queue_size - (queue->free_queue_length + queue->item_queue_length) ;
		if (diff > queue->pool->free_queue_length){
			diff = queue->pool->free_queue_length; // cannot allocate more than is available
		}
		for (;i<diff;i++){
			n = RemHead(&queue->pool->free_queue);
			
			if (n){
				queue->pool->free_queue_length--;
				AddHead(&queue->free_queue,n);
				queue->free_queue_length++;
			}
		}
	}else{
		// remove queue allocation - this may not be possible if items are in use
		diff = (queue->free_queue_length + queue->item_queue_length) - new_queue_size ;
		if (diff > queue->free_queue_length){
			diff = queue->free_queue_length; // cannot deallocate more than is available in the free queue
		}
		for (;i<diff;i++){
			n = RemHead(&queue->free_queue);
			
			if (n){
				queue->free_queue_length--;
				AddHead(&queue->pool->free_queue,n);
				queue->pool->free_queue_length++;
			}
		}
	}
}

void MESH_Remove_Item_Pos(struct MESH_Queue *queue, WORD pos)
{
	WORD i ;
	struct Node *n = NULL ;
	
    if (pos == -1){
        n = RemTail(&queue->item_queue) ;
    }else if(pos == 0){
        n = RemHead(&queue->item_queue) ;
    }else{
        i=0;
		if (!IsListEmpty(&queue->item_queue)){
			for(n=queue->item_queue.lh_Head; n->ln_Succ != NULL; n = n->ln_Succ){
				if (i == pos){
					Remove(n);
					break;
				}
				i++;
			}
		}
    }
	if (n){
		if(queue->pool_deleted){
			// Relink back to free pool
			AddTail((struct List *)&queue->free_queue, n) ;
			queue->item_queue_length--;
			queue->free_queue_length++ ;
		}else{
			if (!queue->pool){
				// Still don't want to delete a pool allocated item
				FreeVec(n);
				queue->item_queue_length--;
			}
		}
	}
}

void MESH_Remove_Item(struct MESH_Queue *queue, struct Node *n)
{	
	Remove(n);
	if (queue->pool_deleted){
		AddTail((struct List *)&queue->free_queue, n) ;
		queue->item_queue_length--;
		queue->free_queue_length++ ;
	}else{
		if (!queue->pool){
			// Still don't want to delete a pool allocated item
			FreeVec(n);
			queue->item_queue_length--;
		}
	}
}

struct Node* MESH_Add_New_Item(struct MESH_Queue *queue, BOOL atEnd)
{
	// Pull from empty queue list and return for entry
	struct Node *n = NULL;
	
	if(queue->pool){
		n = RemHead(&queue->free_queue);
		if (!n){
			return NULL ; // no free queue items
		}
		memset(n, 0, queue->type_size);
		queue->free_queue_length-- ;
	}else{
		if (queue->pool_deleted){
			if ((n = RemHead(&queue->free_queue))){
				queue->free_queue_length-- ;
				memset(n, 0, queue->type_size);
			}
		}
		if(!n){
			// Dynamic queue item
			n=(struct Node *)AllocVec(queue->type_size, MEMF_PUBLIC | MEMF_CLEAR);
			if (!n){
				// Out of memory
				return NULL ; // no memory to dynamically allocate
			}
		}
	}
	
	if (atEnd){
		AddTail(&queue->item_queue, n) ;
	}else{
		AddHead(&queue->item_queue, n) ;
	}
	queue->item_queue_length++ ;
	
	return n;
}

void MESH_Reset_Queue(struct MESH_Queue *queue)
{
	struct Node *n;
	
	if (queue->initialised){
		if(queue->pool_deleted){
			while((n=RemHead(&queue->item_queue))){
				AddTail((struct List *)&queue->free_queue, n);
				queue->free_queue_length++ ;
			}
			queue->item_queue_length = 0;
		}else{
			_MESH_Free_Dynamic_Queue(queue);
		}
	}
}

void MESH_Free_Queue(struct MESH_Queue *queue)
{
	// Remove queue items in preparation of queue removal
	struct Node *n;
	
	if (queue->initialised){
		if (queue->pool){
			while((n=RemHead(&queue->item_queue))){
				AddTail((struct List *)&queue->pool->free_queue, n);
				queue->pool->free_queue_length++ ;
			}
			queue->item_queue_length = 0;
			
			while((n=RemHead(&queue->free_queue))){
				AddTail((struct List *)&queue->pool->free_queue, n);
				queue->pool->free_queue_length++ ;
			}
			queue->free_queue_length = 0;
			
		}else{
			_MESH_Free_Dynamic_Queue(queue);
		}
	}
}

static void _MESH_Free_Dynamic_Queue(struct MESH_Queue *queue)
{
	struct Node *n;
	
	// A dynamic queue can have items in the free and assigned queue
	if (queue->pool){
		
		return ;
	}
	
	if (!IsListEmpty(&queue->item_queue)){
		while((n=RemHead(&queue->item_queue))){
			FreeVec(n);
		}
	}
	queue->item_queue_length = 0;
	_MESH_reset_list(&queue->item_queue);
	
	if (!IsListEmpty(&queue->free_queue)){
		while((n=RemHead(&queue->free_queue))){
			FreeVec(n);
		}
	}
	queue->free_queue_length = 0;
	_MESH_reset_list(&queue->free_queue);
}

__INLINE__ BOOL MESH_Is_Empty(struct MESH_Queue *queue)
{
	return (BOOL)(IsListEmpty(&queue->item_queue)?TRUE:FALSE);
}

__INLINE__ struct Node* MESH_Get_Queue_Head(struct MESH_Queue *queue)
{
	return queue->item_queue.lh_Head;
}

__INLINE__ struct Node* MESH_Queue_Next(struct MESH_Queue *queue, struct Node *current)
{
	// If called with null current node, then return first item in list or null if queue is empty
	if (!current){
		if (IsListEmpty(&queue->item_queue)){
			return NULL; // nothing registered
		}else{
			return queue->item_queue.lh_Head;
		}
	}
	
	// if the current* has been provided then pass the next service back
	current = current->ln_Succ;
	if (current->ln_Succ){
		return current;
	}
	return NULL;
}

__INLINE__ struct Node* MESH_Queue_Tail(struct MESH_Queue *queue)
{
	if (IsListEmpty(&queue->item_queue)){
		return NULL; // nothing registered
	}
	return queue->item_queue.lh_TailPred;
}
