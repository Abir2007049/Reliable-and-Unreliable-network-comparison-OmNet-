//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#ifndef __ABIR49_TCX_H
#define __ABIR49_TCX_H

#include <omnetpp.h>

using namespace omnetpp;

namespace abir49 {

/**
 * Implements the Txc simple module. See the NED file for more information.
 */
class Txc : public cSimpleModule
{
  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

    // helpers
    void sendData(int seq);
    void sendAck(int seq);
    int parseSeqFromName(const char *name);

    // parameters
    bool reliable;
    simtime_t timeout;
    double lossRate;
    simtime_t recordInterval;
  simtime_t sendInterval;
  double ackLossRate;
  bool verbose;
  
  // DHCP parameters
  bool isDHCPServer;
  std::string ipAddress;
  int dhcpPoolStart;
  int dhcpPoolEnd;

    // runtime state
    int seqToSend = 0; // next sequence number to send
    bool waitingForAck = false;
    int lastSentSeq = -1; // sequence number for which we await ACK
    int lastArrivalGate = 0; // track which gate message arrived on (for routing)
    
    // DHCP state
    int nextAvailableIP = 0; // For DHCP server: next IP to allocate
    bool dhcpComplete = false; // For clients: true once IP is assigned

    // timers
    cMessage *retransmitTimer = nullptr; // self-message for retransmission
    cMessage *recordTimer = nullptr;     // self-message to record time-series
  cMessage *sendTimer = nullptr;       // self-message to schedule next new DATA

    // counters / stats
    long packetsSent = 0;       // counts every DATA transmit attempt (incl retransmits)
    long packetsDelivered = 0;  // successful deliveries (ACKs received)
    long packetsLost = 0;       // packets dropped at receiver due to loss
    long retransmissions = 0;   // number of retransmits
  long ackDrops = 0;          // ACKs dropped at receiver (simulated)

    // output vectors
    cOutVector lossVector;
    cOutVector deliveryRatioVector;
  cOutVector rttVector;

  // extra metrics
  simtime_t lastSendTime = SIMTIME_ZERO;
  double rttSum = 0.0;
  long rttCount = 0;
  simtime_t rttMin = SIMTIME_ZERO;
  simtime_t rttMax = SIMTIME_ZERO;
};

}; // namespace

#endif
