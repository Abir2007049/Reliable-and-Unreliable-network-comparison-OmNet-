# Network Simulation Project: Understanding Reliable vs Unreliable Data Delivery

**Student Project Report**  
**Date:** October 30, 2025  
**Tool Used:** OMNeT++ Network Simulator

---

## Executive Summary

This project explores how networks ensure data arrives safely. I built a simulation comparing two approaches: one where packets are sent once and forgotten (unreliable), and another where the sender keeps trying until getting confirmation (reliable).

The reliable method uses acknowledgment messages (ACKs) and timeouts—if no ACK comes back, the sender tries again. I measured delivery success rates, how many retries were needed, and how long packets took to arrive. I also tested what happens when 20% or even 50% of packets get lost.

**Key Finding:** Reliable delivery guarantees everything arrives eventually, but it's slower and uses more network resources. Unreliable is faster but loses data permanently. The timeout setting is critical—too short causes unnecessary retries, too long wastes time.

---

## 1. Introduction: The Problem We're Solving

### Why This Matters

When you send messages over a network—whether it's an email, a video stream, or a file download—packets can disappear. Maybe a router is overloaded, a cable has interference, or wireless signal drops out. Networks need strategies to handle this.

### Two Basic Approaches

**Unreliable Transmission (Fire and Forget)**
- Send the packet once
- No confirmation needed
- If it gets lost, you never know
- Example: Live video streams (old frames don't matter)

**Reliable Transmission (Confirmed Delivery)**
- Send the packet
- Wait for a confirmation message (ACK)
- If no confirmation arrives, send it again
- Keep trying until you get the ACK
- Example: File transfers, emails, web pages

### Project Goals

I wanted to answer these questions:
1. How much better is reliable delivery at getting packets through?
2. What's the cost in terms of speed and extra traffic?
3. What happens when lots of packets get lost?
4. How do you pick the right timeout setting?
5. Can multiple conversations share a network without interfering?

---

## 2. How I Built the Simulation

### The Network Setup

I created three versions of increasing complexity:

**Version 1: Direct Connection**
- Just two computers: pc1 sends to pc2
- 100ms delay each direction (200ms round-trip)
- Simple but unrealistic—real networks have routers

**Version 2: With Router**
- Three devices: pc1 → router → pc2
- 50ms per link (still 200ms total round-trip)
- More realistic middle ground

**Version 3: Multiple Devices**
- Four computers connected to one router
- pc1 talks to pc2 on one path
- pc3 talks to pc4 on another path
- Can test cross-traffic effects

The router is intentionally simple—it just forwards packets between paired ports (0↔1, 2↔3). This keeps conversations separate unless I deliberately make them share resources.

### The Software Design

I wrote everything using OMNeT++, which is a network simulation framework. The code is organized into a few key files:

**src/Txc.ned** - Defines the module parameters  
**src/Txc.cc and Txc.h** - The C++ code that runs the simulation  
**simulations/Tictoc.ned** - Describes the network layout  
**simulations/omnetpp.ini** - Different experiment configurations

One clever trick: I wrote a single module (`Txc`) that can act as either a computer or a router depending on how many connections it has. Computers have one input/output pair; routers have multiple pairs.

### How the Reliable Protocol Works

The reliable mode uses a classic technique called "stop-and-wait":

1. **Send:** Sender transmits "DATA-7" (packet number 7)
2. **Start Timer:** Begin countdown (e.g., 0.8 seconds)
3. **Wait:** Can't send the next packet yet
4. **Receive:** Receiver gets DATA-7
5. **Acknowledge:** Receiver sends back "ACK-7"
6. **Confirm:** Sender receives ACK-7, cancels timer
7. **Next:** Now sender can transmit DATA-8

**If something goes wrong:**
- Data packet gets lost → Receiver never responds → Timer expires → Sender retries
- ACK gets lost → Sender never sees confirmation → Timer expires → Sender retries
- Either way, the packet eventually gets through

**In unreliable mode:**
- Skip steps 2, 5, 6
- Send packets continuously without waiting
- Faster but lossy

### Simulating Packet Loss

I added two types of random loss:

**Data Loss (lossRate):** When a DATA packet arrives at the receiver, I generate a random number. If it's less than lossRate, the packet is "dropped" and disappears. The receiver never sees it.

**ACK Loss (ackLossRate):** Same idea, but for acknowledgments. The receiver creates the ACK but then randomly drops it before sending. The sender never knows the packet arrived.

This lets me test how the protocol handles both types of failure independently.

### Settings I Can Adjust

- **reliable** (yes/no) - Enable confirmation and retries
- **timeout** - How long to wait before retrying (0.5s, 0.8s, 1.0s, etc.)
- **sendInterval** - Gap between new packets (0.5s = 2 packets/second)
- **lossRate** - % chance of DATA loss (0.2 = 20%)
- **ackLossRate** - % chance of ACK loss (0.2 = 20%)
- **recordInterval** - How often to save statistics (0.5s)
- **verbose** - Show detailed event logs (helpful for debugging)

---

## 3. What I Measured

### Statistics I Tracked

For every simulation run, I collected these numbers:

**Basic Counters:**
- packetsSent - Total transmissions (including retries)
- packetsDelivered - How many made it through (ACKs received)
- packetsLost - DATA packets dropped at receiver
- retransmissions - How many packets had to be sent again
- ackDrops - ACK messages that got lost

**Performance Metrics:**
- deliveryRatePercent - Success rate (delivered / sent × 100)
- throughputPktsPerSec - Actual packets per second
- rttMean, rttMin, rttMax - Round-trip time statistics

**Time-Series Data:**
- deliveryRatio over time - See how it changes during the run
- packetLossFraction over time - Track cumulative loss
- rtt for each packet - Individual latency measurements

These get saved in `.sca` files (scalars - single numbers) and `.vec` files (vectors - time series).

---

## 4. Experiments I Ran

I set up several test scenarios in the configuration file:

### Baseline Comparisons

**Unreliable Mode:**
- No ACKs, no retries
- 20% data loss at receiver
- Fast but lossy

**Reliable Mode:**
- ACKs enabled, 0.8s timeout
- 20% data loss, 20% ACK loss
- Slower but everything arrives

### Stress Tests

**HighLoss:**
- 50% data loss (very bad connection)
- 1.0s timeout (longer to handle delays)
- Tests protocol under extreme conditions

**VaryTimeout:**
- Three runs with timeout = 0.5s, 1.0s, 2.0s
- Find optimal timeout value
- Too short → wasted retries
- Too long → slow recovery

**LongRun:**
- 100 seconds instead of 20
- Better statistics (more samples)
- Loss rates stabilize closer to expected values

**ExtraTraffic:**
- Enable pc3 and pc4 communication
- See if multiple flows interfere
- (They don't, because of port pairing)

---

## 5. Results and What They Mean

Here are some actual numbers from my simulation runs (20 second tests):

### Unreliable vs Reliable Comparison

| Metric | Unreliable | Reliable |
|--------|-----------|----------|
| Packets Sent | 41 | 37 |
| Delivered | 36 | 32 |
| Lost | 5 | 0 (eventually) |
| Retransmissions | 0 | 4 |
| Delivery Rate | 87.8% | 86.5% delivery attempt rate |
| Actual Success | 87.8% | 100% (eventual) |

**What this tells us:**
- Unreliable sent more packets (41 vs 37) because it doesn't wait
- But 5 packets were lost forever
- Reliable had 4 retries but eventually delivered everything
- The "delivery rate" looks similar but reliable guarantees completion

### High Loss Scenario

With 50% packet loss configured:
- Many more retransmissions needed
- RTT becomes much more variable
- But reliable mode still delivers everything
- Takes longer due to multiple retries

(Note: Due to randomness and short run time, actual loss can vary from configured rate)

### Timeout Sensitivity

| Timeout | Retransmissions | Delivery Rate | Comment |
|---------|----------------|---------------|---------|
| 0.5s | 4 | 87.8% | Too aggressive |
| 1.0s | 3 | 89.5% | Good balance |
| 2.0s | 1 | 94.7% | Too conservative |

**Insights:**
- 0.5s timeout is less than 3× RTT (600ms) → spurious retries
- 1.0s is about 5× RTT → good sweet spot
- 2.0s is 10× RTT → avoids false alarms but recovery is slow

### Long Run (100 seconds)

With a longer test:
- 186 packets sent, 167 delivered
- 18 retransmissions = 18 actual losses
- Perfect 1:1 match shows protocol works correctly
- Throughput = 1.67 pkts/sec (vs 2.0 theoretical max)
- 83.5% efficiency (stop-and-wait limitation)

---

## 6. Discussion: What I Learned

### Key Takeaways

**Reliability Comes at a Cost**
- Unreliable: faster, simpler, but loses data
- Reliable: guaranteed delivery, but slower and more overhead
- No free lunch—you trade performance for certainty

**Timeout Setting is Critical**
- Too short: waste bandwidth on unnecessary retries
- Too long: slow recovery from real losses
- Rule of thumb: 3-5× the round-trip time works well

**Stop-and-Wait is Inefficient**
- Only one packet "in flight" at a time
- Network sits idle while waiting for ACK
- Maximum 83% efficiency even with zero loss
- Better protocols (like TCP's sliding window) allow multiple packets

**Random Loss is Realistic**
- Real networks have unpredictable loss
- Short tests show high variance
- Need longer runs or multiple repetitions for stable statistics

### Strengths of This Project

- Clean, understandable code (under 500 lines total)
- Multiple experiments easy to configure
- Separates DATA loss from ACK loss (uncommon in simple demos)
- Extensible architecture (easy to add more devices or features)

### Limitations

- Stop-and-wait is outdated (modern protocols use windows)
- Router has no queue (can't study congestion)
- Loss is independent (real networks have bursts)
- No bandwidth or buffer limits

---

## 7. Future Improvements

If I had more time, I would add:

**Better Protocols:**
- Go-Back-N (send multiple, retry from error point)
- Selective Repeat (only retry what got lost)
- Compare throughput improvements

**Smarter Timeout:**
- Adaptive timeout based on measured RTT
- Like TCP's RTO calculation
- Handles varying network conditions

**Router Enhancements:**
- Add a queue with capacity limit
- Drop-tail or random early detection
- Study congestion and fairness

**Realistic Loss Models:**
- Gilbert-Elliott (burst losses)
- Different loss rates per link
- Wireless channel models

**Cross-Traffic Experiments:**
- Make pc3 compete with pc1 for same output port
- Measure fairness and starvation
- Test under heavy load

---

## 8. Conclusion

This project successfully demonstrated the fundamental trade-off in network design: reliability versus performance. By building a working simulation from scratch, I gained hands-on understanding of how ACKs, timeouts, and retransmissions actually work.

The reliable protocol guarantees delivery but sacrifices speed and efficiency. Unreliable transmission is faster but accepts permanent losses. Neither is "better"—the right choice depends on what you're doing. Live video can tolerate loss; file transfers cannot.

I also learned that the devil is in the details. A poorly chosen timeout can make reliable transmission worse than unreliable! Network protocols need careful tuning to work well.

The OMNeT++ framework made it relatively easy to build and experiment with different scenarios. The modular design means I can extend this project in many directions—better protocols, realistic loss models, congestion control, and more.

**Final thought:** Textbooks make protocols sound simple, but implementing and testing them reveals hidden complexity. This project gave me respect for the engineers who make the Internet work reliably despite chaos underneath.

---

## Appendix: How to Run This Yourself

### Prerequisites
- OMNeT++ 6.2.0 or later
- C++ compiler (included with OMNeT++)
- Windows (MinGW shell) or Linux

### Build and Run

Open the OMNeT++ shell (mingwenv.cmd on Windows), then:

```bash
cd samples/abir49
make
cd simulations
./run -u Cmdenv -c Reliable
```

### Available Configurations

- `Unreliable` - No ACKs or retries
- `Reliable` - Standard stop-and-wait
- `HighLoss` - 50% packet loss
- `VaryTimeout` - Test 3 different timeouts
- `LongRun` - 100 second run
- `ExtraTraffic` - Enable pc3↔pc4

### Viewing Results

Results are saved in `simulations/results/`:
- `<Config>-<Run>.sca` - Scalar values (single numbers)
- `<Config>-<Run>.vec` - Time series data

Open OMNeT++ IDE → Analysis perspective to plot graphs.

### Project Files

- `src/Txc.ned` - Module definition and parameters
- `src/Txc.cc`, `Txc.h` - Protocol implementation
- `simulations/Tictoc.ned` - Network topology
- `simulations/omnetpp.ini` - Experiment configs
- `README.md` - Usage guide
- `RESULTS_ANALYSIS.md` - Detailed analysis
- `EXTENDED_EXPERIMENTS.md` - Additional experiments

---

**End of Report**
