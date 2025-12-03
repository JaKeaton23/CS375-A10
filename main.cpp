#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include "VirtualMemory.h"
#include "Clock.h"

using namespace std;

int main() {
    const int TLB_SIZE = 8;
    const int FRAME_COUNT = 16;

    VirtualMemory vm(TLB_SIZE, FRAME_COUNT);
    Clock clockAlg(FRAME_COUNT);

    int tlbHits = 0;
    int tlbMisses = 0;
    int pageFaults = 0;
    int evictions = 0;

    ifstream file("input/trace.txt");
    if (!file.is_open()) {
        cerr << "Error: Could not open trace file.\n";
        return 1;
    }

    string line;   // <-- REQUIRED
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#')
            continue;

        int pid;
        string addrStr;

        stringstream ss(line);
        ss >> pid >> addrStr;

        unsigned int virtualAddress = stoul(addrStr, nullptr, 16);
        int physicalAddress;

        // Attempt address translation
        bool hit = vm.translateAddress(pid, virtualAddress, physicalAddress);

        if (hit) {
            tlbHits++;
            cout << "TLB HIT: PID " << pid
                 << " VA=0x" << hex << virtualAddress
                 << " -> PA=0x" << physicalAddress << dec << endl;
        }
        else {
            tlbMisses++;
            pageFaults++;

            cout << "PAGE FAULT: PID " << pid
                 << " VA=0x" << hex << virtualAddress << dec << endl;

            int pageNumber = virtualAddress >> 12;

            // Use CLOCK algorithm to find frame
            int evictedPage;
            int frame = clockAlg.evictAndReplace(pid, pageNumber, evictedPage);

            if (evictedPage != -1) {
                evictions++;
                cout << "  Evicted page: " << evictedPage
                     << " from frame " << frame << endl;
            }

            // Update page tables
            vm.loadPage(pid, pageNumber, frame);

            // Insert into TLB
            vm.insertTLB(pid, pageNumber, frame);

            // Form physical address
            int offset = virtualAddress & 0xFFF;
            physicalAddress = (frame << 12) | offset;

            cout << "  Loaded into frame " << frame
                 << ", PA=0x" << hex << physicalAddress << dec << endl;
        }
    }

    cout << "\n===== Simulation Results =====\n";
    cout << "TLB Hits:      " << tlbHits << endl;
    cout << "TLB Misses:    " << tlbMisses << endl;
    cout << "Page Faults:   " << pageFaults << endl;
    cout << "Evictions:     " << evictions << endl;

    return 0;
}

