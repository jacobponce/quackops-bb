# Minimal Mesh Network - Quackerboard Implementation

A barebones implementation of a hierarchical mesh network using the ClusterDuck Protocol (CDP) for Quackerboard devices (Raspberry Pi Pico + SX126x LoRa transceiver).

## Project Overview

This project provides a minimal implementation of a three-tier mesh network architecture:

```
                    [Papa Duck]
                  (Controller Node)
                         |
          _______________|_______________
         |               |               |
    [Mama Duck]     [Mama Duck]     [Mama Duck]
    (Repeater)      (Repeater)      (Repeater)
         |               |               |
    _____|_____     _____|_____     _____|_____
   |     |     |   |     |     |   |     |     |
  [D]   [D]   [D] [D]   [D]   [D] [D]   [D]   [D]
  (Ducklings - End Nodes)
```

### Node Types

- **Duckling (End Node)**: Simple end devices that send periodic beacons with sensor data
- **Mama Duck (Repeater)**: Intermediate nodes that relay packets from Ducklings to Papa Duck
- **Papa Duck (Controller)**: Network controller that receives all packets and monitors network health

## Features

- ✅ CDP packet structure with 27-byte header
- ✅ SX126x LoRa driver for Raspberry Pi Pico
- ✅ Three node type implementations (Duckling, Mama, Papa)
- ✅ Interrupt-driven packet reception
- ✅ Automatic packet relaying with hop count
- ✅ RSSI and SNR monitoring
- ✅ Network statistics tracking
- ✅ USB serial debug output

## Quick Start

### 1. Build the Firmware

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
cd /Users/jponce/code/quackops-bb/quackops-bb
mkdir build && cd build
cmake ..
make -j4
```

### 2. Flash the Nodes

- Hold BOOTSEL button, connect USB, release button
- Copy the appropriate `.uf2` file to RPI-RP2 drive:
  - `build/src/nodes/duckling/duckling.uf2`
  - `build/src/nodes/mama/mama.uf2`
  - `build/src/nodes/papa/papa.uf2`

### 3. Test the Network

1. Flash one board with `papa.uf2`
2. Flash one board with `mama.uf2`
3. Flash one board with `duckling.uf2`
4. Connect to serial ports (115200 baud)
5. Watch packets flow through the mesh!

## Project Structure

```
quackops-bb/
├── docs/
│   ├── mesh-network-architecture.md    # CDP protocol reference
│   ├── minimal-mesh-network-tasks.md   # Task tracking document
│   └── BUILD_AND_FLASH.md             # Build/flash instructions
├── include/
│   ├── cdp_packet.h                   # CDP packet definitions
│   ├── sx126x.h                       # SX126x driver interface
│   ├── sx126x_defs.h                  # SX126x constants
│   ├── hardware_config.h              # Pin assignments
│   └── common_utils.h                 # Utility functions
├── src/
│   ├── cdp/
│   │   └── cdp_packet.c               # CDP packet implementation
│   ├── sx126x/
│   │   └── sx126x.c                   # SX126x driver implementation
│   └── nodes/
│       ├── duckling/
│       │   └── duckling_main.c        # Duckling node
│       ├── mama/
│       │   └── mama_main.c            # Mama Duck node
│       └── papa/
│           └── papa_main.c            # Papa Duck node
├── CMakeLists.txt                     # Root build configuration
└── README.md                          # This file
```

## Hardware Requirements

- **Quackerboard** (Raspberry Pi Pico + SX126x)
- **Antenna** matched to 915 MHz (or your frequency)
- **USB cable** for programming and power

### Default Pin Assignments

| Function | GPIO |
|----------|------|
| SPI MISO | 12   |
| SPI MOSI | 11   |
| SPI SCK  | 10   |
| NSS (CS) | 13   |
| RESET    | 14   |
| BUSY     | 15   |
| DIO1     | 16   |

## LoRa Configuration

| Parameter        | Default Value |
|------------------|---------------|
| Frequency        | 915 MHz       |
| Spreading Factor | SF7           |
| Bandwidth        | 125 kHz       |
| Coding Rate      | 4/5           |
| TX Power         | 14 dBm        |

## Documentation

- **[Build and Flash Instructions](docs/BUILD_AND_FLASH.md)** - Complete guide to building and flashing firmware
- **[Mesh Network Architecture](docs/mesh-network-architecture.md)** - CDP protocol details and implementation guide
- **[Task Tracking](docs/minimal-mesh-network-tasks.md)** - High-level implementation tasks

## Current Limitations

This is a **minimal** mesh network implementation. The following features are NOT yet implemented:

- ❌ Congestion detection
- ❌ Dynamic frequency switching
- ❌ Network recovery mechanisms
- ❌ Adaptive routing
- ❌ Encryption
- ❌ Acknowledgments/retries

These features will be added in future iterations for testing congestion and frequency hopping.

## Network Operation

### Duckling Behavior
- Sends beacon every 5 seconds
- Beacons contain counter and timestamp
- Listens for responses in between beacons

### Mama Duck Behavior
- Continuously listens for packets
- Relays all received packets toward Papa Duck
- Increments hop count for each relay
- Drops packets that exceed MAX_HOPS (5)

### Papa Duck Behavior
- Continuously listens for packets
- Logs all received packets
- Tracks statistics per node (RSSI, SNR, hop count)
- Prints network statistics every 30 seconds

## Example Serial Output

**Papa Duck receiving a packet:**
```
=================================
Received packet #5:
  SUID: DUCK0001
  DUID: MAMA0001
  MUID: a3f2
  Topic: 0x10 (Status)
  Type: 0x03 (Duckling)
  Hops: 1
  Data Len: 15
  Data: C:5 T:25123
  RSSI: -52 dBm, SNR: 7 dB
=================================
```

## Testing

### Basic Connectivity Test
1. Place all three nodes within range
2. Power on Papa Duck first
3. Power on Mama Duck
4. Power on Duckling
5. Verify Papa Duck receives packets with hop count = 1

### Range Test
1. Gradually increase distance between nodes
2. Monitor RSSI and SNR values
3. Identify maximum reliable range

### Multi-Hop Test
1. Add multiple Mama Ducks
2. Place nodes beyond direct range
3. Verify packets traverse multiple hops
4. Monitor hop count values

## Future Development

The minimal mesh network provides the foundation for implementing:

1. **Congestion Detection**
   - RSSI threshold monitoring
   - SNR degradation detection
   - Packet loss rate tracking

2. **Frequency Switching**
   - Channel switch command protocol
   - Frequency hopping patterns
   - Network resynchronization

3. **Network Recovery**
   - Default frequency for lost nodes
   - Heartbeat/keepalive messages
   - Automatic Mama Duck reconnection

## Troubleshooting

### No packets received
- Check antenna connections
- Verify all nodes use same frequency/SF/BW
- Reduce distance between nodes
- Check serial output for errors

### Packets not relaying
- Verify Mama Duck is receiving packets
- Check hop count (max 5)
- Ensure node IDs are correct

### Build errors
- Verify PICO_SDK_PATH is set
- Install ARM GCC toolchain
- Check CMake version (≥3.13)

See [BUILD_AND_FLASH.md](docs/BUILD_AND_FLASH.md) for detailed troubleshooting.

## License

This project is developed for testing and educational purposes.

## Acknowledgments

Based on the ClusterDuck Protocol (CDP) architecture for mesh networking with LoRa.
