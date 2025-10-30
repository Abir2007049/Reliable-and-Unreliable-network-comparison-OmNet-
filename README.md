# Reliable vs Unreliable Transmission - OMNeT++ Sample

## Overview

This project demonstrates the difference between **reliable** (ACK-based with retransmission) and **unreliable** (no ACK) packet transmission in a simple two-node network.

### What You'll Learn

- Implement custom message handling (ACK/retransmission)
- Use `recordScalar()` to record statistics
- Use `cOutVector` to record time-series data
- Compare packet delivery ratios between transmission modes
- Graph packet loss vs time

## Network Architecture

- **Network**: `Tictoc` - Two nodes (`tic` and `toc`) connected bidirectionally
- **Channel delay**: 100ms in each direction (200ms RTT)
- **Sender**: `tic` module sends DATA packets
- **Receiver**: `toc` module responds with ACKs (or simulates packet loss)

## Implementation Details

### Module: `Txc`

**Key Parameters** (in `src/Txc.ned`):

- `reliable` (bool): Enable ACK-based retransmission (default: false)
- `timeout` (time): Retransmission timeout for reliable mode (default: 1s)
- `lossRate` (double): Probability [0,1) of dropping incoming DATA packets (default: 0.1)
- `sendInterval` (time): Interval between new DATA messages (default: 1s)
- `recordInterval` (time): How often to record loss/delivery vectors (default: 0.5s)

**Stop-and-Wait Protocol** (Reliable Mode):

1. Sender transmits DATA packet with sequence number
2. Starts retransmission timer
3. Waits for ACK before sending next packet
4. If timeout occurs, retransmits the same packet
5. On ACK receipt, cancels timer and allows next packet

**Unreliable Mode**:

- Sends packets at fixed intervals without waiting for ACKs
- No retransmission mechanism
- Packets lost due to `lossRate` are gone forever

### Statistics Recorded

**Scalars** (recorded at simulation end via `finish()`):

- `packetsSent`: Total DATA transmissions (includes retransmits)
- `packetsDelivered (ACKs seen)`: Successful deliveries (ACK count)
- `packetsLost (dropped at receiver)`: Packets dropped due to lossRate
- `retransmissions`: Number of retransmit attempts (reliable mode only)

**Vectors** (time-series, recorded every `recordInterval`):

- `packetLossFraction`: Loss rate over time
- `deliveryRatio`: Delivery success rate over time

## Running Simulations

### Build the Project

```bash
cd samples/abir49
make
```

### Run Configurations

**Unreliable Mode** (no retransmissions):
```bash
cd simulations
./run -u Cmdenv -c Unreliable
```

**Reliable Mode** (ACK-based retransmissions):
```bash
./run -u Cmdenv -c Reliable
```

### Configuration Parameters

Both configs use:
- `lossRate = 0.2` (20% packet drop rate)
- `sendInterval = 0.5s` (send every 0.5 seconds)
- `sim-time-limit = 20s`

Reliable mode adds:
- `timeout = 0.8s` (retransmit after 0.8s)

## Analyzing Results

### View Scalar Results

Results are stored in `simulations/results/` with separate files per config:
- `Unreliable-0.sca` - Unreliable mode statistics
- `Reliable-0.sca` - Reliable mode statistics
- `Unreliable-0.vec` - Unreliable mode time-series
- `Reliable-0.vec` - Reliable mode time-series

**Example Results from Reliable Mode**:

```
Tictoc.tic:
  packetsSent: 37
  packetsDelivered (ACKs seen): 32
  packetsLost (dropped at receiver): 0
  retransmissions: 4

Tictoc.toc:
  packetsLost (dropped at receiver): 4
```

**Interpretation**:
- Sender (`tic`) sent 37 total transmissions (original + retransmits)
- 32 packets were successfully delivered (ACKs received)
- 4 retransmissions occurred due to packet loss
- Receiver (`toc`) dropped 4 DATA packets (20% loss rate applied)
- Delivery ratio: 32/37 = **86.5%** effective delivery

### Expected Differences

| Metric | Unreliable | Reliable |
|--------|-----------|----------|
| Delivery Ratio | ~80% (depends on lossRate) | ~100% (eventual delivery) |
| Retransmissions | 0 | Multiple |
| Total Packets Sent | Lower | Higher (includes retransmits) |
| Latency | Lower | Higher (due to retransmits) |

## Plotting Results

### Using OMNeT++ IDE

1. Open OMNeT++ IDE
2. Go to **Analysis** perspective
3. Open `.anf` file or create new analysis
4. Add datasets from `results/*.vec` and `results/*.sca`
5. Plot:
   - **Line chart**: `deliveryRatio` vs time (both configs on same graph)
   - **Line chart**: `packetLossFraction` vs time
   - **Bar chart**: Compare scalar values (packetsSent, packetsDelivered)

### Using Python/Matplotlib

If you have Python with pandas and matplotlib:

```python
import pandas as pd
import matplotlib.pyplot as plt

# Read vector file (simplified parsing - use scavetool or omnetpp library for full support)
# Or export from IDE to CSV first

# Example plot structure:
plt.figure(figsize=(12, 5))

plt.subplot(1, 2, 1)
plt.plot(time_unreliable, delivery_unreliable, label='Unreliable')
plt.plot(time_reliable, delivery_reliable, label='Reliable')
plt.xlabel('Simulation Time (s)')
plt.ylabel('Delivery Ratio')
plt.title('Delivery Ratio vs Time')
plt.legend()
plt.grid(True)

plt.subplot(1, 2, 2)
plt.plot(time_unreliable, loss_unreliable, label='Unreliable')
plt.plot(time_reliable, loss_reliable, label='Reliable')
plt.xlabel('Simulation Time (s)')
plt.ylabel('Packet Loss Fraction')
plt.title('Packet Loss vs Time')
plt.legend()
plt.grid(True)

plt.tight_layout()
plt.show()
```

### Using scavetool (Command Line)

```bash
# Export vectors to CSV
opp_scavetool export -o vectors.csv results/*.vec

# Export scalars to CSV
opp_scavetool export -o scalars.csv results/*.sca

# Then plot with your favorite tool (Excel, Python, R, etc.)
```

## Extensions & Experiments

### Add-ons You Can Try

1. **Variable Loss Rate**: Test with different `lossRate` values (0.1, 0.3, 0.5)
   
2. **Timeout Sensitivity**: Vary `timeout` parameter (0.5s, 1.0s, 2.0s) to see impact on retransmissions

3. **Go-Back-N or Selective Repeat**: Extend to window-based protocols instead of stop-and-wait

4. **Network Congestion**: Add dynamic delay variation to channels

5. **Multiple Senders**: Scale to multiple sender nodes competing for bandwidth

6. **ACK Loss**: Simulate ACK packet loss (currently only DATA packets are dropped)

7. **Cumulative ACKs**: Implement ACKs that acknowledge multiple packets

8. **Histograms**: Add `recordHistogram()` for latency distribution

### Modifying Loss Rate

Edit `simulations/omnetpp.ini`:

```ini
[Config HighLoss]
extends = Reliable
**.tic.lossRate = 0.5  # 50% loss rate
```

Then run:
```bash
./run -u Cmdenv -c HighLoss
```

## Files Modified

- `src/Txc.h` - Added timers, counters, and helper methods
- `src/Txc.cc` - Implemented reliable/unreliable logic, ACK handling, statistics
- `src/Txc.ned` - Added parameters for reliability, timeout, loss rate
- `simulations/omnetpp.ini` - Created Unreliable and Reliable configs

## Key Takeaways

✅ **Reliable transmission** ensures eventual delivery but at the cost of increased overhead (retransmissions)

✅ **Unreliable transmission** is faster and simpler but loses packets permanently

✅ The **packet delivery ratio** directly reflects the effectiveness of the retransmission mechanism

✅ **Stop-and-wait** is simple but inefficient (only one packet in flight at a time)

✅ Statistics and vectors let you analyze protocol behavior quantitatively

## Next Steps

- Implement sliding window protocols (Go-Back-N, Selective Repeat)
- Add congestion control mechanisms
- Test with realistic network topologies (multi-hop)
- Compare with TCP-like flow control
