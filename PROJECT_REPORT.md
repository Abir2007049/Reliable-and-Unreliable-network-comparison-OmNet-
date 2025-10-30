# Network Reliability Study: Comparing Reliable and Unreliable Data Transmission

## Summary

In this project, we built a network simulation using OMNeT++ to understand how reliable and unreliable data delivery actually work. Think of it like comparing regular mail (which might get lost) versus certified mail (which keeps trying until delivered).

We created a simple network where one computer sends data packets to another through a router. In the reliable version, the receiver sends back a confirmation message (ACK) for each packet, and the sender will keep trying if it doesn't hear back. In the unreliable version, packets are just sent once with no follow-up.

We measured things like how many packets got through, how many had to be resent, and how long delivery took. We also tested what happens when packets get lost frequently or when multiple devices are talking at once.

**Key terms**: OMNeT++, stop-and-wait protocol, acknowledgments, packet loss, retransmission, round-trip time, delivery rate.

---

## 1. Introduction: What We're Trying to Learn

When you send data over a network, packets can get lost along the way—maybe because of a bad connection, network congestion, or other issues. So networks need ways to make sure data actually arrives.

There are two basic approaches:
- **Unreliable delivery**: Send it once and hope for the best. If it gets lost, too bad.
- **Reliable delivery**: Keep track of what you sent, wait for confirmation, and resend if needed.

This project shows the difference between these two approaches using a simple simulation.

**What we wanted to accomplish:**
- Build a working example of both reliable and unreliable transmission
- Measure how well each one performs (delivery rate, speed, overhead)
- See what happens when packets get lost frequently
- Test different settings to find what works best
- Understand the trade-offs between reliability and performance

---

## 2. System Design

### 2.1 Topology

We use a small topology that evolves with the experiments:

- Baseline (pair): `pc1 <--> pc2` with 100 ms one-way delay (200 ms RTT).
- Routed path: `pc1 <-> router <-> pc2` with 50 ms per hop (still ~200 ms total RTT).
- Extended: Additional hosts `pc3` and `pc4` can be attached to the router via extra ports.

Router behavior is intentionally simple: it forwards based on paired gate indices (0↔1, 2↔3), so multiple flows can be isolated or intentionally made to share a link.

### 2.2 Module Overview

The single C++ simple module `Txc` plays multiple roles depending on its gate sizes and parameterization:
- End host (pc1, pc2, pc3, pc4): single in/out gate; may send/receive DATA/ACK.
- Router: multiple in/out gates; just forwards DATA/ACK between paired ports.

Locations:
- `src/Txc.ned`: Module parameters and gate declarations.
- `src/Txc.h` and `src/Txc.cc`: Implementation.
- `simulations/Tictoc.ned`: Network composition (pc1, router, pc2, optional pc3/pc4).
- `simulations/omnetpp.ini`: Experiment configurations.

### 2.3 Protocol Logic (Stop-and-Wait)

- Sender (pc1) transmits `DATA-<seq>` and starts a timeout.
- Receiver (pc2) responds with `ACK-<seq>` (reliable=true only).
- If ACK doesn’t arrive by `timeout`, sender retransmits the same sequence.
- Upon ACK, the sender cancels the timeout and advances to the next sequence.

Random loss is modeled both for DATA (at receiver) and ACK (at receiver before sending ACK), controlled independently.

### 2.4 Parameters (Txc.ned)

- `reliable: bool`: enable/disable ACK+retransmission.
- `timeout: double @unit(s)`: retransmit timer.
- `sendInterval: double @unit(s)`: rate of new DATA packets.
- `lossRate: double [0..1]`: probability of dropping incoming DATA at receiver.
- `ackLossRate: double [0..1]`: probability of dropping outgoing ACK at receiver.
- `recordInterval: double @unit(s)`: cadence for time-series recording.
- `verbose: bool`: extra EV logging to make behavior visible.

---

## 3. Implementation Details

### 3.1 Key Methods (Txc.cc)

- `initialize()`: reads parameters; creates timers (`retransmitTimer`, `sendTimer`, `recordTimer`); schedules periodic recording and initial send if configured.
- `sendData(seq)`: creates a `DATA-<seq>` message, records send time for RTT, increments counters; starts timeout if reliable.
- `sendAck(seq)`: may drop ACK based on `ackLossRate`, otherwise sends `ACK-<seq>` back on the arrival gate.
- `handleMessage(msg)`: central event handler.
  - Self-messages: retransmit on timeout; send next DATA on `sendTimer`; record periodic vectors.
  - Router: forwards DATA/ACK from gate i to i^1 (0↔1, 2↔3, etc.).
  - End host (receiver): may drop DATA based on `lossRate`; if not dropped and `reliable=true`, sends ACK.
  - End host (sender): on ACK, increments deliveries, records RTT vector and aggregates (mean/min/max), cancels retransmit.
- `finish()`: cancels timers; prints a summary; records scalars (including throughput, delivery rate, RTT aggregates, ackDrops).

### 3.2 Message Naming and Parsing

Messages are plain `cMessage` with names like `DATA-7` or `ACK-7`. Sequence numbers are parsed from the name to match DATA and ACK.

### 3.3 Router Forwarding

Gate vectors (`in[]`, `out[]`) allow multi-port behavior. The router forwards between paired ports by index: even ports to the next odd, odd ports to the previous even. This isolates flows on separate port pairs and allows us to add cross-traffic without interfering with the main flow unless we intentionally co-locate them.

---

## 4. Instrumentation and Metrics

### 4.1 Scalars (recorded at `finish()`)

- `packetsSent`: total DATA transmissions (original + retransmissions).
- `packetsDelivered (ACKs seen)`: ACKs received by the sender.
- `packetsLost (dropped at receiver)`: DATA drops due to `lossRate`.
- `retransmissions`: count of retransmit attempts.
- `ackDrops (dropped at receiver)`: ACK drops due to `ackLossRate`.
- `deliveryRatePercent`: deliveries / sends × 100.
- `throughputPktsPerSec`: deliveries / simulationTime.
- `rttCount`, `rttMean`, `rttMin`, `rttMax`.

Location: `simulations/results/<Config>-<Run>.sca`.

### 4.2 Vectors (recorded during run)

- `packetLossFraction`: cumulative fraction of DATA lost.
- `deliveryRatio`: cumulative fraction of DATA delivered.
- `rtt`: measured per-ACK between send time and ACK arrival.

Location: `simulations/results/<Config>-<Run>.vec`.

---

## 5. Experiment Configurations

All experiments live in `simulations/omnetpp.ini`.

- `[Config Unreliable]` — no ACKs, no retransmissions; useful baseline.
- `[Config Reliable]` — ACK-based stop-and-wait with timeout; includes sample loss and ack loss.
- `[Config HighLoss]` — increases DATA loss to 50%, `timeout=1s`.
- `[Config VaryTimeout]` — three runs with timeout = 0.5s, 1.0s, 2.0s for sensitivity.
- `[Config LongRun]` — 100s simulation for better statistics.
- `[Config ExtraTraffic]` — enables `pc3` traffic to `pc4` over isolated router ports (does not affect `pc1↔pc2`).

Each config inherits from `[General]`: network, time limit, and output settings.

---

## 6. How to Build, Run, and Inspect

Run these in the OMNeT++ shell (mingwenv on Windows):

```bash
cd samples/abir49
make
cd simulations
# Baselines
./run -u Cmdenv -c Unreliable
./run -u Cmdenv -c Reliable
# Additional experiments
./run -u Cmdenv -c HighLoss
./run -u Cmdenv -c VaryTimeout
./run -u Cmdenv -c LongRun
./run -u Cmdenv -c ExtraTraffic
```

Inspect results:
- Scalars: open `.sca` files under `simulations/results` in the OMNeT++ Analysis perspective (or export via `opp_scavetool`).
- Vectors: open `.vec` files and plot time-series (RTT, deliveryRatio, packetLossFraction).

Optional GUI run for visual intuition:
```bash
./run -u Tkenv -c Reliable
```

---

## 7. Representative Results and Observations

Values below are taken from sample 20-second runs in this project (your numbers will vary due to randomness):

- Unreliable (lossRate≈0.2): `packetsSent=41`, `packetsDelivered=36`, `retransmissions=0`.
- Reliable (timeout=0.8s, lossRate≈0.2, ackLossRate≈0.2): `packetsSent=37`, `packetsDelivered=32`, `retransmissions≈4`.
- HighLoss (lossRate=0.5): similar runtime behavior but more frequent timeouts and higher RTT variance; loss and randomness may require longer runs to reflect configured rates.
- VaryTimeout runs demonstrate the trade-off: shorter timeouts increase spurious retransmissions; longer timeouts reduce spurious retransmits but increase recovery latency and may reduce throughput.
- LongRun (100s) gives more stable statistics; retransmissions closely track actual loss events; throughput stabilizes below the theoretical maximum due to stop-and-wait and timeouts.

Key takeaways:
- Reliable mode ensures eventual delivery but pays with retransmissions and higher latency.
- Unreliable mode has better raw throughput but permanent losses.
- Timeout tuning is critical; too short causes spurious retransmissions; too long delays recovery.
- Under cross-traffic or higher loss, RTT distribution spreads; delivery remains reliable but slower.

---

## 8. Discussion

### 8.1 Strengths
- Minimal code demonstrating ACK-based reliability.
- Clear instrumentation that surfaces both DATA and ACK losses.
- Configurability for multiple experiments without code changes.
- Extensible topology with an easily understandable router behavior.

### 8.2 Limitations
- Stop-and-wait allows only one in-flight packet, limiting throughput (especially on longer RTT paths).
- Router is a stateless forwarder; no queueing or active drop policy is modeled by default.
- Loss is i.i.d.; burst losses are not modeled unless extended.

### 8.3 Validity and Reproducibility
- Results vary with random seeds and short durations; use longer runs (e.g., 100s) or multiple repetitions for robust estimates.
- All parameters are documented and can be changed via `omnetpp.ini`.

---

## 9. Extensions and Future Work

- Sliding window protocols (Go-Back-N, Selective Repeat) to overcome stop-and-wait inefficiency.
- Router queue with drop-tail/RED and queue length statistics for congestion studies.
- Adaptive timeout (RTT estimation + variance like TCP’s RTO calculation).
- Burst loss models (e.g., Gilbert–Elliott) for more realistic wireless links.
- Per-flow fairness experiments by steering multiple senders to a common bottleneck.

---

## 10. Conclusion

This project demonstrates, in a compact and modifiable OMNeT++ setup, how reliability mechanisms affect delivery, latency, and throughput. With simple parameters and a small amount of code, we can observe the core trade-offs between unreliable and reliable transport, and we provide the foundations and tools to explore more advanced protocols and network conditions.

---

## Appendix: File Map and Role

- `src/Txc.ned`: parameters (`reliable`, `timeout`, `lossRate`, `ackLossRate`, `sendInterval`, `recordInterval`, `verbose`), vector gates (`in[]`, `out[]`).
- `src/Txc.h`, `src/Txc.cc`: protocol logic, timers, counters, vector and scalar recording, router forwarding.
- `simulations/Tictoc.ned`: network composition (pc1, router, pc2, optional pc3/pc4), link delays.
- `simulations/omnetpp.ini`: experiment configurations (Unreliable, Reliable, HighLoss, VaryTimeout, LongRun, ExtraTraffic).
- `simulations/results/*.sca`, `*.vec`: recorded outputs (scalars and vectors).
- `README.md`, `RESULTS_ANALYSIS.md`, `EXTENDED_EXPERIMENTS.md`: usage and analysis guides.
