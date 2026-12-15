/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        radiocfg.c
 * Description: radio configuration functions for meshcore library
 * Changes:     v1.1 hash mode and flood scope updates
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
  
#include "radiocfg.h"
#include "events.h"
#include "command.h"
#include "serialise.h"
#include "meshcore_defines.h"
#include <proto/exec.h>
#include "compatibility.h"
#include <string.h>

#define WORD_BYTE_SWAP(W) (((W >> 8) & 0x00FF) | ((W << 8) & 0xFF00))
#define LONG_BYTE_SWAP(L) (((L >> 24) & 0x000000FF) | ((L >> 8) & 0x0000FF00) | ((L << 8) & 0x00FF0000) | ((L << 24) & 0xFF000000))

enum meshcore_return fnDeviceTimeCmd(struct Meshcore *root, struct MeshCommand *cmd)
{
	ULONG epochTime = root->lastEpochTime;
	cmd->frame[1] = epochTime & 0x000000FF ;
	cmd->frame[2] = (epochTime >> 8) & 0x000000FF ;
	cmd->frame[3] = (epochTime >> 16) & 0x000000FF ;
	cmd->frame[4] = (epochTime >> 24) & 0x000000FF ;
	return ok;
}

// Receive response from CMD_GET_AUTOADD_CONFIG
enum meshcore_return doGetAutoAddConfig(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_AUTOADD_CONFIG){
		root->autoaddcfg.configBits = root->frame[1];
		if (root->frameLength >= 3){
			root->autoaddcfg.maxHops = root->frame[2];
		}
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_autoadd;
			D(bug(root, "doGetAutoAddConfig: eventing set auto config %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

// Receive response from CMD_SET_AUTOADD_CONFIG
enum meshcore_return doSetAutoAddConfig(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		root->autoaddcfg.configBits = cmd->frame[1];
		if (cmd->length >= 3){
			root->autoaddcfg.maxHops = cmd->frame[2];
		}
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_autoadd;
			D(bug(root, "doSetAutoAddConfig: eventing set auto config %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

// Receive response from RESP_CODE_SELF_INFO
enum meshcore_return doSelfInfoProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	// Could memcpy it into the struct but padding and alignment may cause me problems, so let's 
	// do it the long way.
	
	// Check length
	if (root->frameLength < 58){
		return unsupported_error;
	}
	
	root->radiocfg.type = root->frame[1];
	root->radiocfg.tx_power_dbm = root->frame[2];
	root->radiocfg.max_tx_power = root->frame[3];
	memcpy(root->radiocfg.public_key,&root->frame[4], 32);
	root->radiocfg.adv_lat = (root->frame[39] << 24) | (root->frame[38] << 16) | (root->frame[37] << 8) | root->frame[36];
	root->radiocfg.adv_lon = (root->frame[43] << 24) | (root->frame[42] << 16) | (root->frame[41] << 8) | root->frame[40];
	root->radiocfg.multi_acks = (BOOL)((root->frame[44] == 0)?FALSE:TRUE);
	root->radiocfg.share_advert_loc_policy = (BOOL)((root->frame[45] == 0)?FALSE:TRUE);
	root->radiocfg.telemetry_modes = root->frame[46];
	root->radiocfg.manual_add_contacts = (BOOL)((root->frame[47] == 0)?FALSE:TRUE);
	root->radiocfg.radio_freq = (root->frame[51] << 24) | (root->frame[50] << 16) | (root->frame[49] << 8) | root->frame[48];
	root->radiocfg.radio_bw = (root->frame[55] << 24) | (root->frame[54] << 16) | (root->frame[53] << 8) | root->frame[52];
	root->radiocfg.radio_sf = root->frame[56];
	root->radiocfg.radio_cr = root->frame[57];
	
	root->radiocfg.name[0] = '\0'; // terminate ahead of processing
	if (root->frameLength > 58){
		memcpy(root->radiocfg.name, &root->frame[58], root->frameLength-58);
		root->radiocfg.name[root->frameLength-58] = '\0' ; // ensure terminated
	}
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_config,ok);
		info.key = meshcore_config_selfinfo;
		D(bug(root, "doSelfInfoProcessing: eventing self info request success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	D(bug(root, "doSelfInfoProcessing: received info from %s\n", root->radiocfg.name));
	
	return okmore;
}

// Receive response from CMD_DEVICE_QUERY
enum meshcore_return doDeviceInfoProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{	
	struct EventInfo info;
	
	// Check length
	if (root->frameLength < 61){
		return unsupported_error;
	}
	
	root->devicecfg.firmware_ver = root->frame[1];
	root->devicecfg.max_contacts_div_2 = root->frame[2];
	root->devicecfg.max_channels = root->frame[3];
	root->devicecfg.ble_pin = (root->frame[7] << 24) | (root->frame[6] << 16) | (root->frame[5] << 8) | root->frame[4];
	memcpy(root->devicecfg.firmware_build_date, &root->frame[8], 12);
	memcpy(root->devicecfg.manufacturer_model, &root->frame[20], 40);
	memcpy(root->devicecfg.semantic_version, &root->frame[60], 20);
	if (root->devicecfg.firmware_ver >= 9 && root->frameLength >= 81){
		root->devicecfg.client_repeat_pref = root->frame[80];
	}else{
		root->devicecfg.client_repeat_pref = 0;
	}
	if (root->devicecfg.firmware_ver >= 10 && root->frameLength >= 82){
		root->devicecfg.path_hash_mode = root->frame[81];
	}else{
		root->devicecfg.path_hash_mode = 0;
	}
	
	if (root->interface.fnEvent){
		initEvent(&info, meshradio_config,ok);
		info.key = meshcore_config_deviceinfo;
		D(bug(root, "doDeviceInfoProcessing: eventing config success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
		root->interface.fnEvent(root->interface.context, root, &info);
	}
	D(bug(root, "doDeviceInfoProcessing: manufacturer model %s, firmware version %u\n", root->devicecfg.manufacturer_model, root->devicecfg.firmware_ver));
	
	return okmore;
}

// OK response handler from CMD_SET_OTHER_PARAMS
enum meshcore_return doSetOtherParams(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		if (cmd->length >=2){
			root->radiocfg.manual_add_contacts = (cmd->frame[1]==0)?FALSE:TRUE;
		}
		if (cmd->length >=3){
			root->radiocfg.telemetry_modes = cmd->frame[2];
		}
		if (cmd->length >=4){
			root->radiocfg.share_advert_loc_policy = (cmd->frame[3]==0)?FALSE:TRUE;
		}
		if (cmd->length >=5){
			root->radiocfg.multi_acks = (cmd->frame[4]==0)?FALSE:TRUE;
		}
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_otherparams;
			D(bug(root, "doSetOtherParams: eventing config success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_RADIO_PARAMS
enum meshcore_return doSetRadioParams(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	ULONG bswap ;
	
	if (response == RESP_CODE_OK){
		memcpy(&bswap, &cmd->frame[1], 4);
		root->radiocfg.radio_freq = LONG_BYTE_SWAP(bswap);
		memcpy(&bswap, &cmd->frame[5], 4);
		root->radiocfg.radio_bw = LONG_BYTE_SWAP(bswap);
		root->radiocfg.radio_sf = cmd->frame[9];
		root->radiocfg.radio_cr = cmd->frame[10];
		
		if (cmd->length >=12){
			root->devicecfg.client_repeat_pref = cmd->frame[11];
		}
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_radioparams;
			D(bug(root, "doSetRadioParams: eventing radio params config success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if(response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_ILLEGAL_ARG){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_config,syntax_error);
					info.key = meshcore_config_radioparams;
					D(bug(root, "doSetRadioParams: eventing radio params config error %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_RADIO_TX_POWER
enum meshcore_return doSetTxPower(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	ULONG bswap ;
	
	if (response == RESP_CODE_OK){
		root->radiocfg.tx_power_dbm = cmd->frame[1];

		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_txpower;
			D(bug(root, "doSetTxPower: eventing tx power config success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if(response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_ILLEGAL_ARG){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_config,syntax_error);
					info.key = meshcore_config_txpower;
					D(bug(root, "doSetTxPower: eventing tx power config error %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, 0));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_ADVERT_NAME
enum meshcore_return doSetAdvertName(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	ULONG bswap ;
	
	if (response == RESP_CODE_OK){
		strncpy(root->radiocfg.name, &cmd->frame[1], 31);
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_setname;
			D(bug(root, "doSetAdvertName: eventing ad name config success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_PATH_HASH_MODE
enum meshcore_return doSetHashMode(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		root->devicecfg.path_hash_mode = cmd->frame[2];
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_hashmode;
			D(bug(root, "doSetHashMode: eventing set path hash mode success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if(response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_ILLEGAL_ARG){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_config,syntax_error);
					info.key = meshcore_config_hashmode;
					D(bug(root, "doSetHashMode: eventing set path hash mode error %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_ADVERT_LATLON
enum meshcore_return doSetAdvertLatLon(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	LONG bswap ;
	
	if (response == RESP_CODE_OK){
		memcpy(&bswap, &cmd->frame[1], 4);
		root->radiocfg.adv_lat = LONG_BYTE_SWAP(bswap);
		memcpy(&bswap, &cmd->frame[5], 4);
		root->radiocfg.adv_lon = LONG_BYTE_SWAP(bswap);
		
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_latlon;
			D(bug(root, "doSetAdvertLatLon: eventing set lat lon success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if(response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_ILLEGAL_ARG){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_config,syntax_error);
					info.key = meshcore_config_latlon;
					D(bug(root, "doSetAdvertLatLon: eventing set lat lon error %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

// OK response handler from CMD_SET_DEFAULT_FLOOD_SCOPE 
enum meshcore_return doSetFloodScope(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_OK){
		if (cmd->length >= 48){
			memcpy(root->floodcfg.scopeName, &cmd->frame[1], 31);
			memcpy(root->floodcfg.key, &cmd->frame[32], 16);
		}else{
			root->floodcfg.scopeName[0] = '\0';
			memset(root->floodcfg.key,0,16);
		}
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_floodscope;
			D(bug(root, "doSetFloodScope: eventing set flood scope success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}else if(response == RESP_CODE_ERR){
		if (root->frameLength >= 2){
			if (root->frame[1] == ERR_CODE_ILLEGAL_ARG){
				if (root->interface.fnEvent){
					initEvent(&info, meshradio_config,syntax_error);
					info.key = meshcore_config_floodscope;
					D(bug(root, "doSetFloodScope: eventing set flood scope error %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
					root->interface.fnEvent(root->interface.context, root, &info);
				}
			}else{
				return doError(root, cmd, response);
			}
		}else{
			return doError(root, cmd, response);
		}
	}
	
	return ok;
}

// RESP_CODE_DEFAULT_FLOOD_SCOPE response handler from CMD_GET_DEFAULT_FLOOD_SCOPE 
enum meshcore_return doGetFloodScope(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response)
{
	struct EventInfo info;
	
	if (response == RESP_CODE_DEFAULT_FLOOD_SCOPE){
		if (root->frameLength >= 48){
			memcpy(root->floodcfg.scopeName, &root->frame[1], 31);
			memcpy(root->floodcfg.key, &root->frame[32], 16);
		}else{
			root->floodcfg.scopeName[0] = '\0';
			memset(root->floodcfg.key,0,16);
		}
		// Notify clients about the update of config
		if (root->interface.fnEvent){
			initEvent(&info, meshradio_config,ok);
			info.key = meshcore_config_floodscope;
			D(bug(root, "doGetFloodScope: eventing get flood scope success %d (flag 0x%08X), key %u\n", meshradio_config, 1 << meshradio_config, info.key));
			root->interface.fnEvent(root->interface.context, root, &info);
		}
	}
	
	return ok;
}

// Create command queue items for contact configuration.
// Pushes CMD_SET_AUTOADD_CONFIG and CMD_SET_OTHER_PARAMS into the queue
enum meshcore_return meshcoreUpdateContactConfig(struct Meshcore *root, BOOL autoadd, UBYTE confBits, BYTE maxhops)
{
	struct MeshCommand *command;
	UBYTE cmd[3] = {CMD_SET_AUTOADD_CONFIG};
	UBYTE cmdManualAdd[2] = {CMD_SET_OTHER_PARAMS };
	UWORD len = 3;
	
	D(bug(root, "meshcoreUpdateContactConfig: setting configBits 0x%02X, maxhops %d (less than zero it is excluded)\n", confBits, maxhops));

	cmd[1] = confBits;
	if (maxhops < 0){
		len = 2;
	}else{
		cmd[2] = (maxhops > 64)?64:maxhops;
	}
	
	// Update options for contact handling
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, cmd, len, root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetAutoAddConfig);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	D(bug(root, "meshcoreUpdateContactConfig: queued command CMD_SET_AUTOADD_CONFIG: bits 0x%02X, max hops %d\n", confBits, maxhops));
	
	// Update auto add config
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	cmdManualAdd[1] = autoadd?0:1;
	D(bug(root, "meshcoreUpdateContactConfig: setting manual add contacts %d\n", cmdManualAdd[1]));
	
	initCommand(command, cmdManualAdd, sizeof(cmdManualAdd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetOtherParams);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	D(bug(root, "meshcoreUpdateContactConfig: queued command CMD_SET_OTHER_PARAMS: manual add contacts %d\n", cmdManualAdd[1]));
	
	return ok;
}

enum meshcore_return meshcoreUpdateRadioParams(struct Meshcore *root, ULONG freq, ULONG bw, ULONG sf, UBYTE cr, BOOL repeat, UBYTE power)
{
	struct MeshCommand *command;
	UBYTE cmdRadioParams[12] = {CMD_SET_RADIO_PARAMS  };
	UBYTE cmdRadioTxPower[2] = {CMD_SET_RADIO_TX_POWER  };
	ULONG bswap;
	
	// Update Radio Params
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	bswap = LONG_BYTE_SWAP(freq);
	memcpy(&cmdRadioParams[1], &bswap, 4);
	bswap = LONG_BYTE_SWAP(bw);
	memcpy(&cmdRadioParams[5], &bswap, 4);
	cmdRadioParams[9] = sf;
	cmdRadioParams[10] = cr;
	cmdRadioParams[11] = repeat?1:0;
		
	D(bug(root, "meshcoreUpdateRadioParams: setting freq %u, bandwidth %u, spread factor %u, coding rate %u\n", freq, bw, sf, cr));
	
	initCommand(command, cmdRadioParams, sizeof(cmdRadioParams), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetRadioParams);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doSetRadioParams);
	
	// Update power setting
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	cmdRadioTxPower[1] = power ;

	D(bug(root, "meshcoreUpdateRadioParams: setting power db %u (max allowed is %u)\n", power, root->radiocfg.max_tx_power));
	
	initCommand(command, cmdRadioTxPower, sizeof(cmdRadioTxPower), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetTxPower);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doSetTxPower);
	
	return ok;
}

enum meshcore_return meshcoreUpdateIdentity(struct Meshcore *root, char *name, BOOL locationinAdvert, LONG lat, LONG lon)
{
	struct MeshCommand *command;
	UBYTE cmdAdName[33] = {CMD_SET_ADVERT_NAME};
	UBYTE cmdPosition[9] = {CMD_SET_ADVERT_LATLON};
	UBYTE cmdIncludeLoc[4] = {CMD_SET_OTHER_PARAMS };
	LONG bswaplat, bswaplon;
	
	if (name){		
		D(bug(root, "meshcoreUpdateIdentity: setting name %s\n", name));
		// Queue update for name change
		if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
			return queue_full_warn;
		}
		
		strncpy(&cmdAdName[1], name, 31);
		
		initCommand(command, cmdAdName, sizeof(cmdAdName), root->lastEpochTime);
		addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetAdvertName);
		addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	}
	
	// Set lon and lat values
	bswaplat = LONG_BYTE_SWAP(lat);
	memcpy(&cmdPosition[1], &bswaplat, 4);
	bswaplon = LONG_BYTE_SWAP(lon);
	memcpy(&cmdPosition[5], &bswaplon, 4);
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	D(bug(root, "meshcoreUpdateIdentity: setting lat %d (bigendian %d), lon %d (bigendian %d)\n", lat, bswaplat, lon, bswaplon));
	initCommand(command, cmdPosition, sizeof(cmdPosition), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetAdvertLatLon);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doSetAdvertLatLon);
	
	// Set location in advert policy
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	cmdIncludeLoc[1] = root->radiocfg.manual_add_contacts?1:0;
	cmdIncludeLoc[2] = root->radiocfg.telemetry_modes;
	cmdIncludeLoc[3] = locationinAdvert?1:0;

	D(bug(root, "meshcoreUpdateIdentity: locationinAdvert %u\n", cmdIncludeLoc[3]));
	
	initCommand(command, cmdIncludeLoc, sizeof(cmdIncludeLoc), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetOtherParams);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

enum meshcore_return meshcoreUpdateHashMode(struct Meshcore *root, UBYTE hashsize)
{
	struct MeshCommand *command;
	UBYTE cmd[3] = {CMD_SET_PATH_HASH_MODE, 0, 0};
	
	// Set hash mode command
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	cmd[2] = hashsize;
	
	initCommand(command, cmd, sizeof(cmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetHashMode);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doSetHashMode);
	
	return ok;	
}

enum meshcore_return meshcoreUpdateOtherParams(struct Meshcore *root, BOOL manualAddContacts, UBYTE telemetryModes, BOOL locationinAdvert)
{
	struct MeshCommand *command;
	UBYTE cmd[4] = {CMD_SET_OTHER_PARAMS, 0, 0, 0};
	
	// Set other params
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	cmd[1] = manualAddContacts?1:0;
	cmd[2] = telemetryModes;
	cmd[3] = locationinAdvert?1:0;
	
	initCommand(command, cmd, sizeof(cmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetOtherParams);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

enum meshcore_return meshcoreSetFloodScope(struct Meshcore *root, char *scopeName, UBYTE *key)
{
	struct MeshCommand *command;
	UWORD framelen = 48;
	UBYTE cmd[48] = {CMD_SET_DEFAULT_FLOOD_SCOPE};
	
	if (scopeName[0] == '\0' || !key){
		framelen = 1;
	}else{
		memcpy(&cmd[1], scopeName, 31);
		memcpy(&cmd[32], key, 16);
	}
	
	// Set flood scope params
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, cmd, framelen, root->lastEpochTime);
	addTransition(command, RESP_CODE_OK, mesh_idle, FALSE, doSetFloodScope);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

enum meshcore_return meshcoreGetFloodScope(struct Meshcore *root)
{
	struct MeshCommand *command;
	UBYTE cmd[1] = {CMD_GET_DEFAULT_FLOOD_SCOPE};
	
	// Get request
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, cmd, sizeof(cmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_DEFAULT_FLOOD_SCOPE, mesh_idle, FALSE, doGetFloodScope);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}

enum meshcore_return meshcoreGetAutoAddConfig(struct Meshcore *root)
{
	struct MeshCommand *command;
	UBYTE autoAddConfigCmd[] = {CMD_GET_AUTOADD_CONFIG};
	
	// Get request
	if (!(command = (struct MeshCommand*)MESH_Add_New_Item(&root->qcmd,TRUE))){
		return queue_full_warn;
	}
	
	initCommand(command, autoAddConfigCmd, sizeof(autoAddConfigCmd), root->lastEpochTime);
	addTransition(command, RESP_CODE_AUTOADD_CONFIG, mesh_idle, FALSE, doGetAutoAddConfig);
	addTransition(command, RESP_CODE_ERR, mesh_idle, FALSE, doError);
	
	return ok;
}