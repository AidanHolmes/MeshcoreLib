/*
 * Product:     Amiga Meshcore Client (Amesh)
 * File:        meshlibtypes.h (exported as libtypes.h)
 * Description: header definitions for meshcore.library 
 * Changes:     v1.1 flood scope and hash mode configuration extensions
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
 
 
#ifndef __MESHCORE_LIB_TYPES_C
#define __MESHCORE_LIB_TYPES_C
#include <exec/types.h>

enum meshcore_return {	
	ok=0x0000, 
	oknull = 0x0001, 
	okmore = 0x0002, 
	okdeleted = 0x0003,
						
	queue_full_warn = 0x4001, 
	syntax_error=0x4002, 
	unsupported_error=0x4003, 
	radio_store_full=0x4004, 
	radio_unspecified_error=0x4005, 
	app_disconnected=0x4006, 
	cmd_timeout=0x4007, 
	cmd_invalidid = 0x4008,
						
	memory_error=0x8001, 
	internal_error=0x8002, 
	resource_error=0x8004, 
	db_error=0x8005, 
	io_error=0x8006};
	
enum meshcore_event {
	meshradio_fail=0, 
	meshradio_disconnect, 
	meshradio_error, 
	meshradio_startup, 
	meshradio_contact, 
	meshradio_contactexists, 
	meshradio_channel, 
	meshradio_messagereceive, 
	meshradio_ack, 
	meshradio_config
};

enum meshcore_config_event_type {
	meshcore_config_all, 
	meshcore_config_selfinfo, 
	meshcore_config_deviceinfo, 
	meshcore_config_autoadd, 
	meshcore_config_allowedfreq, 
	meshcore_config_tuning, 
	meshcore_config_otherparams,
	meshcore_config_radioparams,
	meshcore_config_txpower,
	meshcore_config_latlon,
	meshcore_config_setname,
	meshcore_config_floodscope,
	meshcore_config_hashmode
};

enum meshcore_message_status {
	meshcore_message_pending=0,
	meshcore_message_delivered=1,
	meshcore_message_received=2,
	meshcore_message_failed=3
};// 0 = pending, 1 = delivered, 2 = received, 3 = failed

#define ADV_TYPE_NONE     0
#define ADV_TYPE_CHAT     1
#define ADV_TYPE_REPEATER 2
#define ADV_TYPE_ROOM     3
#define ADV_TYPE_SENSOR   4 

#define MESHCORE_MAX_FRAME				255

struct EventInfo
{
	enum meshcore_event eventID;
	UWORD count;					// times triggered since last reset
	ULONG createdTime;				// original time of event since first instance triggered
	ULONG updatedTime;				// last event time triggered
	ULONG channelID;				// 0xFFFFFFFF for no channel or channel ID
	enum meshcore_return status;
	ULONG key;						// lowest key since event started
	UWORD pklen ;					// Can be 6 for prefix key, 16 for channel secret, or 32 for full key
	UBYTE pk[32];
};

struct MeshObjInfo
{
	ULONG recno;
	char type ;
	LONG code;
};

struct MeshContactInfo
{
	struct MeshObjInfo hdr;
	ULONG id;
	UBYTE pk[32];
	UBYTE type;
	UBYTE flags;
	UBYTE pathlen;
	UBYTE pad; // fix ULONG alignment in struct - this is zero
	UBYTE path[64];
	char name[32];
	ULONG lastadvert;
	LONG lat;
	LONG lon;
	ULONG lastmod;
};

struct MeshMessageInfo
{
	struct MeshObjInfo hdr;
	ULONG id;
	BYTE snr;
	UBYTE pkprefix[6];
	UBYTE channel;
	UBYTE pathlen;
	UBYTE type;
	ULONG senderTimestamp;
	UBYTE signature[4];
	UBYTE topkprefix[6];
	UBYTE status;			// 0 = pending, 1 = delivered, 2 = received, 3 = failed
	char text[255];
};

struct MeshChannel
{
	UBYTE channel_idx;
	char name[32];
	UBYTE secret[16];
};

struct MeshcoreRadio
{
	UBYTE type;//               byte      // ADV_TYPE_* (§9)
	UBYTE tx_power_dbm;//       byte      // current TX power, dBm
	UBYTE max_tx_power;//       byte      // max TX power radio supports
	UBYTE public_key[32];//         bytes(32)
	ULONG adv_lat;//            int32     // latitude * 1e6
	ULONG adv_lon;//            int32     // longitude * 1e6
	BOOL multi_acks;//         byte      // 0 = no extra ACKs, 1 = send extra ACK
	BOOL share_advert_loc_policy;//  byte      // 0 = don't share, 1 = share
	UBYTE telemetry_modes;//    byte      // bitfield: bits 0-1 base mode, bits 2-3 location mode (0=DENY,1=apply contact.flags,2=ALLOW ALL)
	BOOL manual_add_contacts;// byte     // 0 or 1
	ULONG radio_freq;//         uint32    // freq * 1000
	ULONG radio_bw;//           uint32    // bandwidth(kHz) * 1000
	UBYTE radio_sf;//           byte      // spreading factor
	UBYTE radio_cr;//           byte      // coding rate
	char name[MESHCORE_MAX_FRAME-58+1]; //              varchar   // remainder of frame, device name (no forced null terminator)
};

struct MeshcoreDevice
{
	UBYTE firmware_ver; //          byte
	// --- fields below present only if firmware_ver >= 3 ---
	UBYTE max_contacts_div_2; //    byte        // actual max contacts = value * 2
	UBYTE max_channels; //          byte
	ULONG ble_pin; //               uint32
	char firmware_build_date[12]; //   chars(12)   // ASCII/UTF-8, null-padded, e.g. "19 Feb 2025"
	char manufacturer_model[40]; //    chars(40)   // null-padded
	char semantic_version[20]; //      chars(20)  // null-padded
	// --- fields below present only on newer firmware, check length ---
	UBYTE client_repeat_pref; //    byte        // firmware v9+
	UBYTE path_hash_mode; //        byte        // firmware v10+
};

struct MeshcoreAutoAdd
{
	UBYTE configBits;
	BYTE maxHops;
};

struct MeshcoreConnectParam
{
	char deviceName[108];
	LONG unit;
	ULONG baud;
};

struct MeshcoreFloodScope
{
	char scopeName[31];
	UBYTE key[16]; // not normally set by user and instead hash of scope name
};

#endif
