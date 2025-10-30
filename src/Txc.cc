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

#include "Txc.h"

namespace abir49 {

Define_Module(Txc);

void Txc::initialize()
{
    // read parameters
    reliable = par("reliable").boolValue();
    timeout = par("timeout");
    lossRate = par("lossRate").doubleValue();
    ackLossRate = par("ackLossRate").doubleValue();
    recordInterval = par("recordInterval");
    sendInterval = par("sendInterval");
    verbose = par("verbose").boolValue();
    
    // DHCP parameters
    isDHCPServer = par("isDHCPServer").boolValue();
    ipAddress = par("ipAddress").stringValue();
    dhcpPoolStart = par("dhcpPoolStart").intValue();
    dhcpPoolEnd = par("dhcpPoolEnd").intValue();
    nextAvailableIP = dhcpPoolStart;

    // create timers
    retransmitTimer = new cMessage("retransmitTimer");
    recordTimer = new cMessage("recordTimer");
    sendTimer = new cMessage("sendTimer");

    // initialize vectors
    lossVector.setName("packetLossFraction");
    deliveryRatioVector.setName("deliveryRatio");
    rttVector.setName("rtt");

    // start periodic recording
    scheduleAt(simTime() + recordInterval, recordTimer);

    // DHCP: If not a server and no IP assigned, request one
    if (!isDHCPServer && ipAddress.empty()) {
        cMessage *discover = new cMessage("DHCP_DISCOVER");
        // Broadcast to all gates (will reach router/DHCP server)
        for (int i = 0; i < gateSize("out"); i++) {
            send(discover->dup(), "out", i);
        }
        delete discover;
        if (verbose)
            EV << "*** " << getFullPath() << " sending DHCP_DISCOVER ***\n";
    } else if (isDHCPServer) {
        ipAddress = "192.168.1.1"; // Server has static IP
        par("ipAddress").setStringValue(ipAddress.c_str());
        getDisplayString().setTagArg("t", 0, ipAddress.c_str());
        dhcpComplete = true;
        if (verbose)
            EV << "*** " << getFullPath() << " is DHCP server with IP " << ipAddress << " ***\n";
    } else {
        // Already has static IP configured
        getDisplayString().setTagArg("t", 0, ipAddress.c_str());
        dhcpComplete = true;
    }

    // if configured, start sending immediately (after DHCP completes)
    if (par("sendInitialMessage").boolValue()) {
        // schedule immediate send (handled by sendTimer to keep timing consistent)
        scheduleAt(simTime() + 0.1, sendTimer); // Small delay to allow DHCP first
        if (verbose)
            EV << "*** " << getFullPath() << " starting in " 
               << (reliable ? "RELIABLE" : "UNRELIABLE") << " mode ***\n";
    }
}

void Txc::sendData(int seq)
{
    std::string name = std::string("DATA-") + std::to_string(seq);
    cMessage *msg = new cMessage(name.c_str());
    // send the DATA message on first output gate
    send(msg, "out", 0);
    packetsSent++;
    lastSentSeq = seq;
    lastSendTime = simTime();
    if (reliable) {
        waitingForAck = true;
        // (re)start retransmit timer
        cancelEvent(retransmitTimer);
        scheduleAt(simTime() + timeout, retransmitTimer);
    }
}

void Txc::sendAck(int seq)
{
    std::string name = std::string("ACK-") + std::to_string(seq);
    cMessage *ack = new cMessage(name.c_str());
    // simulate ACK loss
    double r = uniform(0,1);
    if (r < ackLossRate) {
        if (verbose)
            EV_INFO << "Dropping ACK seq=" << seq << " (ackLossRate=" << ackLossRate << ")\n";
        ackDrops++;
        delete ack;
        return;
    }
    // ACKs are sent back on the gate where DATA arrived
    int arrivalGate = lastArrivalGate;
    send(ack, "out", arrivalGate);
}

int Txc::parseSeqFromName(const char *name)
{
    // names are like "DATA-<n>" or "ACK-<n>"
    std::string s(name);
    auto pos = s.find('-');
    if (pos == std::string::npos) return -1;
    std::string num = s.substr(pos+1);
    try {
        return std::stoi(num);
    } catch (...) {
        return -1;
    }
}

void Txc::handleMessage(cMessage *msg)
{
    // self messages: retransmitTimer, recordTimer, sendTimer
    if (msg->isSelfMessage()) {
        if (msg == retransmitTimer) {
            // retransmit if still waiting for ACK
            if (reliable && waitingForAck) {
                if (verbose)
                    EV_INFO << "Retransmitting seq=" << lastSentSeq << "\n";
                retransmissions++;
                // send a fresh copy of DATA with same seq
                sendData(lastSentSeq);
            }
        }
        else if (msg == recordTimer) {
            // record time-series: loss fraction and delivery ratio
            double lossFraction = 0.0;
            long totalEvents = packetsSent;
            if (totalEvents > 0)
                lossFraction = (double)packetsLost / (double)totalEvents;
            double deliveryRatio = 0.0;
            if (totalEvents > 0)
                deliveryRatio = (double)packetsDelivered / (double)totalEvents;
            lossVector.record(lossFraction);
            deliveryRatioVector.record(deliveryRatio);
            // reschedule
            scheduleAt(simTime() + recordInterval, recordTimer);
        }
        else if (msg == sendTimer) {
            // schedule/attempt next DATA send
            if (reliable && waitingForAck) {
                // can't send new data until ACK received (stop-and-wait)
                // try again at next interval
            } else {
                sendData(seqToSend);
                // advance sequence number for next new DATA only (not for retransmits)
                seqToSend++;
            }
            // always schedule next send attempt
            scheduleAt(simTime() + sendInterval, sendTimer);
        }
        // self-messages are not deleted, they're reused
        return;
    }

    // messages from peer: DHCP, DATA or ACK
    // Store arrival gate for routing
    lastArrivalGate = msg->getArrivalGate()->getIndex();
    
    const char *name = msg->getName();
    
    // DHCP messages
    if (strcmp(name, "DHCP_DISCOVER") == 0) {
        if (isDHCPServer && nextAvailableIP <= dhcpPoolEnd) {
            // Allocate an IP
            std::string newIP = "192.168.1." + std::to_string(nextAvailableIP);
            nextAvailableIP++;
            
            cMessage *offer = new cMessage("DHCP_OFFER");
            offer->addPar("offeredIP") = newIP.c_str();
            send(offer, "out", lastArrivalGate);
            
            if (verbose)
                EV << "DHCP Server offering IP " << newIP << " to client on gate " << lastArrivalGate << "\n";
        }
        delete msg;
        return;
    }
    else if (strcmp(name, "DHCP_OFFER") == 0) {
        // Client received offer
        if (!dhcpComplete && ipAddress.empty()) {
            std::string offeredIP = msg->par("offeredIP").stringValue();
            
            cMessage *request = new cMessage("DHCP_REQUEST");
            request->addPar("requestedIP") = offeredIP.c_str();
            send(request, "out", lastArrivalGate);
            
            if (verbose)
                EV << getFullPath() << " received OFFER for " << offeredIP << ", sending REQUEST\n";
        }
        delete msg;
        return;
    }
    else if (strcmp(name, "DHCP_REQUEST") == 0) {
        // Server confirms allocation
        if (isDHCPServer) {
            std::string requestedIP = msg->par("requestedIP").stringValue();
            
            cMessage *ack = new cMessage("DHCP_ACK");
            ack->addPar("assignedIP") = requestedIP.c_str();
            send(ack, "out", lastArrivalGate);
            
            if (verbose)
                EV << "DHCP Server confirming IP " << requestedIP << " with DHCP_ACK\n";
        }
        delete msg;
        return;
    }
    else if (strcmp(name, "DHCP_ACK") == 0) {
        // Client finalizes IP assignment
        if (!dhcpComplete && ipAddress.empty()) {
            ipAddress = msg->par("assignedIP").stringValue();
            par("ipAddress").setStringValue(ipAddress.c_str());
            getDisplayString().setTagArg("t", 0, ipAddress.c_str());
            dhcpComplete = true;
            
            if (verbose)
                EV << "*** " << getFullPath() << " assigned IP: " << ipAddress << " ***\n";
        }
        delete msg;
        return;
    }
    
    if (name && strncmp(name, "DATA-", 5) == 0) {
        int seq = parseSeqFromName(name);
        
        // Check if this is a router (has multiple gates) - just forward
        if (gateSize("out") > 1) {
            // Router behavior: pair ports (0<->1), (2<->3), etc.
            int n = gateSize("out");
            int outGate = (lastArrivalGate % 2 == 0) ? lastArrivalGate + 1 : lastArrivalGate - 1;
            if (outGate < 0 || outGate >= n) outGate = 0; // safety fallback
            if (verbose)
                EV_INFO << "Router forwarding DATA seq=" << seq << " from gate " << lastArrivalGate << " to gate " << outGate << "\n";
            send(msg, "out", outGate);
            return;
        }
        
        // End host behavior: process the packet
        // simulate packet loss at receiver
        double r = uniform(0,1);
        if (r < lossRate) {
            // drop the packet
            packetsLost++;
            if (verbose)
                EV_INFO << "Dropping DATA seq=" << seq << " (lossRate=" << lossRate << ")\n";
            delete msg;
            return;
        }
        // Packet received successfully
        if (verbose) EV_INFO << "Received DATA seq=" << seq;
        
        // Only send ACK if we are configured for reliable mode
        // (In real networks, receiver responds based on protocol requirements)
        if (reliable) {
            if (verbose) EV_INFO << " -> sending ACK\n";
            sendAck(seq);
        } else {
            if (verbose) EV_INFO << " (unreliable mode - no ACK sent)\n";
        }
        
        delete msg;
        return;
    }
    else if (name && strncmp(name, "ACK-", 4) == 0) {
        int seq = parseSeqFromName(name);
        
        // Check if this is a router - just forward
        if (gateSize("out") > 1) {
            // Router behavior: pair ports (0<->1), (2<->3), etc.
            int n = gateSize("out");
            int outGate = (lastArrivalGate % 2 == 0) ? lastArrivalGate + 1 : lastArrivalGate - 1;
            if (outGate < 0 || outGate >= n) outGate = 0; // safety fallback
            if (verbose)
                EV_INFO << "Router forwarding ACK seq=" << seq << " from gate " << lastArrivalGate << " to gate " << outGate << "\n";
            send(msg, "out", outGate);
            return;
        }
        
        // End host behavior: process ACK
        if (verbose) EV_INFO << "Received ACK seq=" << seq << "\n";
        // any sender (reliable or unreliable) can count this as a delivery
        packetsDelivered++;
        // measure RTT for this ACK
        simtime_t rtt = simTime() - lastSendTime;
        rttVector.record(rtt);
        // aggregate RTT stats
        rttSum += rtt.dbl();
        rttCount++;
        if (rttCount == 1 || rtt < rttMin) rttMin = rtt;
        if (rttCount == 1 || rtt > rttMax) rttMax = rtt;
        // if reliable and this ACK matches what we're waiting for, stop retransmissions
        if (reliable && waitingForAck && seq == lastSentSeq) {
            waitingForAck = false;
            // cancel retransmit timer
            cancelEvent(retransmitTimer);
        }
        delete msg;
        return;
    }

    // unknown message: forward it (compatibility)
    if (gateSize("out") > 0) {
        send(msg, "out", 0);
    } else {
        delete msg;
    }
}

void Txc::finish()
{
    // cancel and delete timers
    cancelAndDelete(retransmitTimer);
    cancelAndDelete(recordTimer);
    cancelAndDelete(sendTimer);

    // Print summary to console
    if (packetsSent > 0 || packetsLost > 0) {
        EV << "\n==========================================\n";
        EV << "FINAL STATISTICS for " << getFullPath() << "\n";
        EV << "==========================================\n";
        EV << "Mode: " << (reliable ? "RELIABLE (ACK-based)" : "UNRELIABLE (no ACK)") << "\n";
        EV << "Packets Sent: " << packetsSent << "\n";
        EV << "Packets Delivered (ACKs): " << packetsDelivered << "\n";
        EV << "Packets Lost: " << packetsLost << "\n";
        EV << "Retransmissions: " << retransmissions << "\n";
        EV << "ACK Drops: " << ackDrops << "\n";
        if (rttCount > 0) {
            double rttMean = rttSum / (double)rttCount;
            EV << "RTT Count: " << rttCount << ", Mean: " << rttMean << "s, Min: " << rttMin << "s, Max: " << rttMax << "s\n";
        }
        if (packetsSent > 0) {
            double deliveryRate = (double)packetsDelivered / (double)packetsSent * 100.0;
            EV << "Delivery Rate: " << deliveryRate << "%\n";
            double t = simTime().dbl();
            if (t > 0) {
                double throughput = (double)packetsDelivered / t;
                EV << "Throughput: " << throughput << " pkts/s\n";
            }
        }
        EV << "==========================================\n\n";
    }

    // record scalars
    recordScalar("packetsSent", packetsSent);
    recordScalar("packetsDelivered (ACKs seen)", packetsDelivered);
    recordScalar("packetsLost (dropped at receiver)", packetsLost);
    recordScalar("retransmissions", retransmissions);
    recordScalar("ackDrops (dropped at receiver)", ackDrops);
    if (packetsSent > 0) {
        recordScalar("deliveryRatePercent", (double)packetsDelivered / (double)packetsSent * 100.0);
    }
    double t = simTime().dbl();
    if (t > 0) recordScalar("throughputPktsPerSec", (double)packetsDelivered / t);
    if (rttCount > 0) {
        double rttMean = rttSum / (double)rttCount;
        recordScalar("rttCount", (double)rttCount);
        recordScalar("rttMean", rttMean);
        recordScalar("rttMin", rttMin.dbl());
        recordScalar("rttMax", rttMax.dbl());
    }
}

} // namespace
