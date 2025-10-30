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

package abir49;

//
// Immediately sends out any message it receives. It can optionally generate
// a message at the beginning of the simulation, to bootstrap the process.
//
simple Txc
{
    parameters:
        bool sendInitialMessage = default(false);
        bool reliable = default(false); // if true, sender uses ACKs and retransmits on timeout
        double timeout @unit(s) = default(1s);   // retransmission timeout for reliable mode
        double lossRate = default(0.1); // probability [0,1) of dropping an incoming DATA packet
        double ackLossRate = default(0.0); // probability [0,1) of dropping ACKs at receiver
        double recordInterval @unit(s) = default(0.5s); // how often to record loss/delivery vectors
        double sendInterval @unit(s) = default(1s); // interval between new DATA messages (both modes)
        bool verbose = default(true); // enable extra EV logging
        
        // DHCP parameters
        bool isDHCPServer = default(false); // if true, this node acts as DHCP server
        string ipAddress @mutable = default(""); // assigned IP address (empty until DHCP assigns)
        int dhcpPoolStart = default(10); // DHCP pool: 192.168.1.X start
        int dhcpPoolEnd = default(50);   // DHCP pool: 192.168.1.X end
        
        @display("t=$ipAddress");  // Show IP address as text label
    gates:
        input in[];
        output out[];
}