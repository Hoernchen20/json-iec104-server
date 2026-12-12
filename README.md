# json-iec104-server

This software converts json styled messages to/from stdin/stdout and a scada system via [IEC60870-5-104](https://de.wikipedia.org/wiki/IEC_60870). It is designed to use from a daemon-node in Node-Red.

Supported ASDU types in monitoring direction:
* M_SP_TB_1 (Single-point information with time tag CP56Time2a)
* M_DP_TB_1 (Double-point information with time tag CP56Time2a)
* M_ME_TD_1 (Measured value, normalized value with time tag CP56Time2a)
* M_ME_TE_1 (Measured value, scaled value with time tag CP56Time2a)
* M_ME_TF_1 (Measured value, short floating point value with time tag CP56Time2a)
* M_IT_TB_1 (Integrated totals with time tag CP56Time2a)

Supported ASDU types in control direction:
* C_SC_NA_1 (Single command)
* C_DC_NA_1 (Double command)
* C_SE_NA_1 (Set-point command, normalized value)
* C_CS_NA_1 (Clock synchronization command)
* C_IC_NA_1 (Interrogation command group 20)

The server holds a local copy of all ASDUs in monitirong direction, to answer the interrogation command.
The interrogation answer uses the types without time tag (M_SP_NA_1, M_DP_NA_1, M_ME_NA_1, M_ME_NB_1, M_ME_NC_1).
The integrated totals are send every minute and not in the interrogation command.
All ASDUs in monitoring direction are only send, if the value has changed.

## Installation
```
git clone https://github.com/Hoernchen20/json-iec104-server.git
cd json-iec104-server
cp server_config.h.example server_config.h
```

Change server settings like ip addresses, data model size and object addresses in `server_config.h`.
```
nano server_config.h
```

Build with CMake (3.18 or newer). The dependencies lib60870 and cJSON are downloaded automatically during the configure step:
```
cmake -S . -B build
cmake --build build
```
The binary is `build/json-iec104-server`.

To build without network access, point CMake to local copies of the dependencies:
```
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_LIB60870=/path/to/lib60870 -DFETCHCONTENT_SOURCE_DIR_CJSON=/path/to/cJSON
```

To update a dependency, change the `URL` and `URL_HASH` in `CMakeLists.txt`.

## Tests
The unit tests are built together with the server (disable them with `-DJSON_IEC104_BUILD_TESTS=OFF`). They use their own configuration in `tests/config/server_config.h`, independent of your `server_config.h`. Run them with:
```
ctest --test-dir build --output-on-failure
```

## Source overview
| File | Purpose |
| --- | --- |
| `src/json-iec104-server.c` | `main()`: start the server and read JSON messages from stdin |
| `src/json_input.c` | Parse one JSON input line |
| `src/monitoring.c` | Store received values and send changed values spontaneously |
| `src/datamodel.c` | Thread safe local copy of all monitoring direction values |
| `src/interrogation.c` | Answer the station interrogation |
| `src/integrated_totals.c` | Send the integrated totals once per minute |
| `src/commands.c` | Receive commands (C_SC_NA_1, C_DC_NA_1, C_SE_NA_1) |
| `src/clock_sync.c` | Receive the clock synchronization command |
| `src/connection.c` | Accept or deny clients, connection events |
| `src/iec_server.c` | Create and configure the IEC 60870-5-104 server |
| `src/asdu_batch.c` | Split many information objects into several ASDUs |
| `src/cp56time.c` | CP56Time2a time stamps in local time |
| `src/convert.c` | Convert JSON strings to IEC types and quality descriptors |
| `src/output.c` | Write JSON lines to stdout |

## Usage
There are some example flows in `nodered-flows`.

If you like to test without Node-Red, simple starts the server with `./build/json-iec104-server`.

To send a singel point information with CP56 timetag, use:
```
{"type":"M_SP_TB_1", "value":1, "address":0, "qualifier":"IEC60870_QUALITY_GOOD"}
```

To send a normalizied measurment value with CP56 timetag, use:
```
{"type":"M_ME_TD_1", "value":0.12345, "address":0, "qualifier":"IEC60870_QUALITY_GOOD"}
```

To send a normalizied measurment value with CP56 timetag and invalid bit set, use:
```
{"type":"M_ME_TD_1", "value":0.12345, "address":0, "qualifier":"IEC60870_QUALITY_INVALID"}
```

To send a short floating point measurment value with CP56 timetag, use:
```
{"type":"M_ME_TF_1", "value":1234.5, "address":0, "qualifier":"IEC60870_QUALITY_GOOD"}
```

To send a scaled measurment value with CP56 timetag, use:
```
{"type":"M_ME_TE_1", "value":-300, "address":0, "qualifier":"IEC60870_QUALITY_GOOD"}
```
Scaled values are rounded to an integer. Values outside -32768 .. 32767 are limited to this range and get the overflow bit set.

Messages receive from the scada system has the same style.


## Credits
* MZ Automation ([lib60870](https://github.com/mz-automation/lib60870))
* Dave Gamble ([cJSON](https://github.com/DaveGamble/cJSON))

## License
This Software is license under [GPLv3](https://www.gnu.org/licenses/gpl-3.0.en.html).