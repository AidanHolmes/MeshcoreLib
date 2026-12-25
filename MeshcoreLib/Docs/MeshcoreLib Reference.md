# Meshcore.library API Reference

## Overview

Base is **MeshcoreBase**.  
See Include/meshcore/libtypes.h for error codes and callback typedef  

Some functions return values immediately through returns or parameters, others are asynchronous with the radio and return events (or may never return).  
Events are signalled to a process owning a **handle**. The signal number can be obtained through GetSignal and should be waited for.  
Alternatively an application can poll GetEvents, but this is strongly discouraged due to potential to miss events and create unnecessary CPU overheads.  
Some structured values returned by functions can be cached in the library against the handle. The values can be used for the lifetime of the handle or until another call is made to update the values (where they become overwritten). It's recommended to make copies if using elsewhere in your code.  

## Library management

### AllocateHandle
Params:  
Returns: APTR (handle)   
Notes: returned handle must be freed when no longer required  
Also see: FreeHandle  

### FreeHandle
Params: handle  
Returns: <void>  
Notes: free an already allocated handle from AllocateHandle  
Also see: AllocateHandle  

### GetSignal
Params: handle  
Returns: BYTE signal number  
Notes: Signal allocated by library for all events back to calling application.  
Also see:  

## Companion control

### OpenSerial
Params: handle, deviceName, unit, baud  
Returns: BOOL  
Notes: open new connection or change existing connection to new radio  
Also see: Connected, CloseSerial  

### CloseSerial
Params: handle  
Returns: BOOL  
Notes: close an existing serial connection.  
Also see: OpenSerial, Connected  

### GetSerialInfo
Params: handle  
Returns: struct MeshcoreConnectParam*  
Notes: Fetch open connection parameters for device, unit and baud. Device may be zero length string when not connected.  
Also see: Connected 

### Connected
Params: handle  
Returns: BOOL  
Notes: returns TRUE if serial connection is open  
Also see: OpenSerial  

### MuteEvent
Params: handle, event  
Returns: BOOL  
Notes: events are returned by meshcore library. Event param is a bit mask of events to mute and stop receiving  
Also see: HearEvent  

### HearEvent
Params: handle, event  
Returns: BOOL  
Notes: events are returned by meshcore library. Event param is a bit mask of events to hear and start receiving  
Also see: MuteEvent  

### GetEvents
Params: handle, clear  
Returns: ULONG  
Notes: fetches an event mask of fired events. Each bit is an enum meshcore_event position bit (1 << eventID). Setting clear to TRUE will clear all events.  
Also see: GetEventInfo  

### GetEventInfo
Params: handle, event, *info, clear  
Returns: ULONG  
Notes: fetches information on an existing event and can be cleared by setting the clear BOOL to TRUE. This only returns one info structure even if multiple same events fired. A count of the events that fired is in the info structure. Clearing the event resets all data for future info structures. Returns event mask for all events.  
```
struct EventInfo
{
    enum meshcore_event eventID;    // id matching requested event
    UWORD count;                    // times triggered since last reset
    ULONG createdTime;              // original time of event since first instance triggered
    ULONG updatedTime;              // last event time triggered
    ULONG channelID;                // 0xFFFFFFFF for no channel or channel ID
    enum meshcore_return status;    // check for errors (other fields in info may not be set if error)
    ULONG key;                      // lowest key since event started
    UWORD pklen ;                   // Can be 6 for prefix key, 16 for channel secret, or 32 for full key
    UBYTE pk[32];                   // cryptographic key or partial key - assumed to be unique for a radio
};
```
Also see: GetEvents

## Data store

### NewContactInfo
Params: handle, time, *info, contacts  
Returns: UWORD  
Notes: Request list of contacts using time parameter as key. Multiple contacts can be returned by setting info to be large enough for all UWORD contacts requested. Generally one contact can be returned at a time with single info buffer and contacts set to 1.  
Also see: NextContactInfo  

### NewMessageInfo
Params: handle, channelID, id, *info, messages  
Returns: UWORD  
Notes: Request list of messages using channelID and id as unique keys. Channel can be -1 for direct messages. ID is the message ID from DB, and zero for the first message. info buffer should be sized to receive UWORD messages count. Generally get 1 message at a time.  
Also see: NextMessageInfo  

### NextContactInfo
Params: handle, time, recno, *info, contacts  
Returns: UWORD  
Notes: get the next contact following NewContactInfo or start with zero recno and 0xFFFFFFFF time key. Recno is the database ID and unique per record.  
Also see: NewContactInfo  

### NextMessageInfo
Params: handle, channelID, id, recno, *info, messages  
Returns: UWORD  
Notes: fetch next unique message in index. Returned info struct will provide recno and id for next call.  
Also see: NewMessageInfo

### PrevContactInfo
Params: handle, time, recno, *info, contacts  
Returns: UWORD  
Notes: get the previous contact following NewContactInfo or start with zero recno and 0xFFFFFFFF time key. Recno is the database ID and unique per record.  
Also see: NewContactInfo  

### PrevMessageInfo
Params: handle, channelID, id, recno, *info, messages  
Returns: UWORD  
Notes: fetch previous unique message in index. The returned info record will provide recno and id for next iteration.  
Also see: NewMessageInfo

### GetContactInfo
Params: handle, recno, *info  
Returns: UWORD  
Notes: fetch a single contact info using the unique recno database ID

### GetMessageInfo
Params: handle, recno, channelid, *info  
Returns: UWORD  
Notes: fetch a single message from database using recno ID.  

## GetContactByPK
Params: handle, *pk, *info  
Returns: BOOL  
Notes: query a contact stored in the database. This returns the contact details in the info structure provided by caller.  

## Channel

### GetChannel
Params: handle, id  
Returns: struct MeshChannel*  
Notes: get information for a channel by providing the channel ID  
```
struct MeshChannel
{
    UBYTE channel_idx;  // index already related to id provided
    char name[32];      // name as null terminated string
    UBYTE secret[16];   // channel cryptographic key
};
```
Also see:  

### SetRadioChannel
Params: handle, name, *pk  
Returns: BOOL  
Notes: create a new custom radio channel a name and key.  

### DeleteRadioChannel
Params: handle, idx  
Returns: BOOL  
Notes: delete a radio channel using its channel number.  

## Message delivery

### MessageToChannel
Params: handle, channelID, message  
Returns: BOOL  
Notes: Send a message direct to a channel using this function. No confirmation of delivery exists for lora comms.  

### MessageToDirect
Params: handle, *pkprefix, *message  
Returns: BOOL  
Notes: send a message to a contact using a short pkprefix to identify.  

### SendAdvert
Params: handle, flood  
Returns: BOOL  
Notes: send a radio advert to the mesh. If flood is false then only sends with zero hops.  

## Configuration

### GetDeviceInfo
Params: handle  
Returns: struct MeshcoreDevice*  
Notes: fetch cached device information from this function call. Results are valid as long as handle hasn't been freed.  
Also see: GetRadioInfo  

### GetRadioInfo
Params: handle  
Returns: struct MeshcoreRadio*  
Notes: fetch radio configuration info. Results are valid as long as handle hasn't been freed.  
Also see: GetDeviceInfo   

### SetRadioHashChannel
Params: handle, *hashchan  
Returns: BOOL  
Notes: create a new radio channel using a hash name.  


## UpdateIdentity
Params: handle, *name, locationInAdvert, lat, lon  
Returns: BOOL  
Notes: Set radio identity parameters. This can return up to 3 meshradio_config events.  
Also see: GetRadioInfo  

## SetRadioParams
Params: handle, freq, bw, sf, cr, repeat, power  
Returns: BOOL  
Notes: Set the radio communication parameters. This can return up to 2 meshradio_config events. freq is in kHz, bandwidth in Hz, power cannot exceed the radio max power and will send failure event if over the max power level (see GetRadioInfo).  
Also see: GetRadioInfo  

## UpdateContactConfig
Params: handle, autoadd, bits, maxhops  
Returns: BOOL  
Notes: Set the general contact configuration. This can return up to 2 meshradio_config events. autoadd is actually an inverted setting of manual_add_contacts from the radio settings. bits relate to a set of manual add preferences (if autoadd is FALSE). maxhops is zero for no max setting - 1 is no hops, 2 is one, ...  
```
config bit | Meaning
-----------|-----------------------------------------------------------------------------------
0x01       | Overwrite the oldest non-favourite contact when storage is full 
           | (emits PUSH_CODE_CONTACT_DELETED)
0x02       | Auto-add Chat (companion) contacts
0x04       | Auto-add Repeaters
0x08       | Auto-add Room servers
0x10       | Auto-add Sensors
```
Also see: GetAutoAddConfig  

## GetAutoAddConfig
Params: handle  
Returns: struct MeshcoreAutoAdd*  
Notes: get the configuration specifically for the auto add configuration. Returns the value in config and can be used for lifetime of handle.  
```
struct MeshcoreAutoAdd
{
    UBYTE configBits;   // Config bits (see UpdateContactConfig)
    BYTE maxHops;       // hops value (see UpdateContactConfig)
};
```
Also see: UpdateContactConfig  

## UpdateHashMode
Params: handle, hashsize  
Returns: BOOL  
Notes: Set the hash size used by the radio. Values can be 1, 2 or 3. The function doesn't validate the entry so other values could return an meshradio_config event with error. 1 event returned.  

## SetFloodScope
Params: handle, *name, *key  
Returns: BOOL  
Notes: the key is optional and can be null if the name is a hashed region name (very much the standard and the library will create the key). Set a key if the region is custom with its own key.  

## GetFloodScope
Params: handle  
Returns: struct MeshcoreFloodScope*  
Notes: fetches the flood key and name from cached values in memory. Flood scopes are loaded on first connection to the radio and are always correct in cache.  
```
struct MeshcoreFloodScope
{
    char scopeName[31];  // name of flood scope (excludes hash if used for key)
    UBYTE key[16];       // key can be custom set or auto generated
};
```

## Radio storage

### ContactInRadio
Params: handle, *pk  
Returns: BOOL  
Notes: sends a query to the radio to confirm if the contact is stored in the radio. Response is via a meshradio_contactexists event.  

### AddContactToRadio
Params: handle, *info  
Returns: BOOL  
Notes: Write a contact to the radio store. Events a meshradio_contact response.  

### RemoveContactFromRadio
Params: handle, *pk, onlyFromRadio  
Returns: BOOL  
Notes: Delete a contact from the radio. If onlyFromRadio is FALSE then also deletes from the database.  

