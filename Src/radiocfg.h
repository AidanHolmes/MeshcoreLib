/*
 * Product:     Amiga Meshcore library (Amesh)
 * File:        radiocfg.h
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
 
 /* How does Meshcore configuration work?
 * -------------------|---------------------------|--------------------------------------|----------------------------
 * Cfg Name           |Get Value                  |Set Value                             |Set Fn
 * -------------------|---------------------------|--------------------------------------|----------------------------
 * TX Power dBm       |RESP_CODE_SELF_INFO        |CMD_SET_RADIO_TX_POWER                |meshcoreUpdateRadioParams
 * Latitude           |RESP_CODE_SELF_INFO        |CMD_SET_ADVERT_LATLON                 |meshcoreUpdateIdentity
 * Longitude          |RESP_CODE_SELF_INFO        |CMD_SET_ADVERT_LATLON                 |meshcoreUpdateIdentity
 * Radio Advert Name  |RESP_CODE_SELF_INFO        |CMD_SET_ADVERT_NAME                   |meshcoreUpdateIdentity
 * Multi Acks         |RESP_CODE_SELF_INFO        |CMD_SET_OTHER_PARAMS                  |meshcoreUpdateOtherParams
 * Ad Local Policy    |RESP_CODE_SELF_INFO        |CMD_SET_OTHER_PARAMS                  |meshcoreUpdateOtherParams
 * Telemetry Modes    |RESP_CODE_SELF_INFO        |CMD_SET_OTHER_PARAMS                  |meshcoreUpdateOtherParams
 * Maual Add Contacts |RESP_CODE_SELF_INFO        |CMD_SET_OTHER_PARAMS                  |meshcoreUpdateOtherParams
 * Radio Frequency    |RESP_CODE_SELF_INFO        |CMD_SET_RADIO_PARAMS                  |meshcoreUpdateRadioParams
 * Radio Bandwidth    |RESP_CODE_SELF_INFO        |CMD_SET_RADIO_PARAMS                  |meshcoreUpdateRadioParams
 * Radio Spread Fact  |RESP_CODE_SELF_INFO        |CMD_SET_RADIO_PARAMS                  |meshcoreUpdateRadioParams
 * Radio CR           |RESP_CODE_SELF_INFO        |CMD_SET_RADIO_PARAMS                  |meshcoreUpdateRadioParams 
 * Repeat Enabled     |CMD_DEVICE_QUERY           |CMD_SET_RADIO_PARAMS                  |meshcoreUpdateRadioParams
 * BLE Pin            |CMD_DEVICE_QUERY           |CMD_SET_DEVICE_PIN                    |
 * Path Hash Mode     |CMD_DEVICE_QUERY           |CMD_SET_PATH_HASH_MODE                |meshcoreUpdateHashMode
 * Time               |CMD_GET_DEVICE_TIME        |CMD_SET_DEVICE_TIME                   |
 * RX Delay Base      |CMD_GET_TUNING_PARAMS      |CMD_SET_TUNING_PARAMS                 |
 * Airtime factor     |CMD_GET_TUNING_PARAMS      |CMD_SET_TUNING_PARAMS                 |
 * Auto Add Flags     |CMD_GET_AUTOADD_CONFIG     |CMD_SET_AUTOADD_CONFIG                |meshcoreUpdateContactConfig
 * Auto Add Max Hops  |CMD_GET_AUTOADD_CONFIG     |CMD_SET_AUTOADD_CONFIG                |meshcoreUpdateContactConfig
 * Region Key         |CMD_GET_DEFAULT_FLOOD_SCOPE|CMD_SET_FLOOD_SCOPE_KEY               |
 * Region Scope       |CMD_GET_DEFAULT_FLOOD_SCOPE|CMD_SET_DEFAULT_FLOOD_SCOPE           |meshcore(Set/Get)FloodScope
 * Public Key         |RESP_CODE_SELF_INFO        |<Import/Export, otherwise Read Only>  |
 * Allowed Rpt Freq   |CMD_GET_ALLOWED_REPEAT_FREQ|<Read Only>                           |
 * Max TX Power       |RESP_CODE_SELF_INFO        |<Read Only>                           |
 * Battery mV         |CMD_GET_BATT_AND_STORAGE   |<Read Only>                           |
 *                    |CMD_GET_STATS              |<Read Only>                           |
 * Used storage       |CMD_GET_BATT_AND_STORAGE   |<Read Only>                           |
 * Free storage       |CMD_GET_BATT_AND_STORAGE   |<Read Only>                           |
 * Radio Uptime       |CMD_GET_STATS              |<Read Only>                           |
 * Error flags        |CMD_GET_STATS              |<Read Only>                           |
 * Queue length       |CMD_GET_STATS              |<Read Only>                           |
 * Noise floor        |CMD_GET_STATS              |<Read Only>                           |
 * Last RSSI          |CMD_GET_STATS              |<Read Only>                           |
 * SNR                |CMD_GET_STATS              |<Read Only>                           |
 * TX Air Time sec    |CMD_GET_STATS              |<Read Only>                           |
 * RX Air Time sec    |CMD_GET_STATS              |<Read Only>                           |
*/
#ifndef __MESHCORE_RADIOCFG_H
#define __MESHCORE_RADIOCFG_H
#include "meshcore.h"

enum meshcore_return doSetAutoAddConfig(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doGetAutoAddConfig(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSelfInfoProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doDeviceInfoProcessing(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetOtherParams(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetRadioParams(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetTxPower(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetAdvertName(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetAdvertLatLon(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doSetFloodScope(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);
enum meshcore_return doGetFloodScope(struct Meshcore *root, struct MeshCommand *cmd, UBYTE response);

// Command callback functions to initialise command properly
enum meshcore_return fnDeviceTimeCmd(struct Meshcore *root, struct MeshCommand *cmd);

// Set configuration 
enum meshcore_return meshcoreUpdateIdentity(struct Meshcore *root, char *name, BOOL locationinAdvert, LONG lat, LONG lon);
enum meshcore_return meshcoreUpdateRadioParams(struct Meshcore *root, ULONG freq, ULONG bw, ULONG sf, UBYTE cr, BOOL repeat, UBYTE power);
enum meshcore_return meshcoreUpdateContactConfig(struct Meshcore *root, BOOL autoadd, UBYTE confBits, BYTE maxhops);

// Set configuration by radio config
enum meshcore_return meshcoreUpdateHashMode(struct Meshcore *root, UBYTE hashsize);
enum meshcore_return meshcoreUpdateOtherParams(struct Meshcore *root, BOOL manualAddContacts, UBYTE telemetryModes, BOOL locationinAdvert);
enum meshcore_return meshcoreSetFloodScope(struct Meshcore *root, char *scopeName, UBYTE *key);

// Get configuration by radio config
enum meshcore_return meshcoreGetFloodScope(struct Meshcore *root);
enum meshcore_return meshcoreGetAutoAddConfig(struct Meshcore *root);


#endif