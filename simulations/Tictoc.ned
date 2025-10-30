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

package abir49.simulations;

import abir49.Txc;

//
// Reliable vs Unreliable Network Transmission Simulation
//
network ReliableNetwork
{
    @display("bgb=800,400;bgi=background/terrain");
    submodules:
        pc1: Txc {
            @display("p=100,200;i=device/pc2");
            gates:
                in[1];
                out[1];
        }
        router: Txc {
            @display("p=400,200;i=abstract/router");
            gates:
                in[4];
                out[4];
        }
        pc2: Txc {
            @display("p=700,200;i=device/pc2");
            gates:
                in[1];
                out[1];
        }
        pc3: Txc {
            @display("p=700,100;i=device/pc2");
            gates:
                in[1];
                out[1];
        }
        pc4: Txc {
            @display("p=700,300;i=device/pc2");
            gates:
                in[1];
                out[1];
        }
    connections:
        pc1.out[0] --> {delay = 50ms;} --> router.in[0];
        pc1.in[0] <-- {delay = 50ms;} <-- router.out[0];
        router.out[1] --> {delay = 50ms;} --> pc2.in[0];
        router.in[1] <-- {delay = 50ms;} <-- pc2.out[0];
        // Additional devices connected but silent by default (won't affect flow)
        router.out[2] --> {delay = 50ms;} --> pc3.in[0];
        router.in[2] <-- {delay = 50ms;} <-- pc3.out[0];
        router.out[3] --> {delay = 50ms;} --> pc4.in[0];
        router.in[3] <-- {delay = 50ms;} <-- pc4.out[0];
}
