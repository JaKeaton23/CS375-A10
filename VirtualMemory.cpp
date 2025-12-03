#include "VirtualMemory.h"
#include <iostream>

VirtualMemory::VirtualMemory(int tlbSize, int pageCount)
    : tlbSize(tlbSize), currentTime(0) { 
    tlb.reserve(tlbSize);
}

 //  TLB LOOKUP

bool VirtualMemory::lookupTLB(int pid, int virtualAddress, int& physicalAddress) {
    int pageNumber = virtualAddress >> 12;

    for (auto &entry : tlb) {
        if (entry.pid == pid && entry.pageNumber == pageNumber) {
            entry.lastUsed = currentTime++;

            int offset = virtualAddress & 0xFFF;
            physicalAddress = (entry.frameNumber << 12) | offset;
            return true;
        }
    }
    return false;
}


  // INSERT TLB WITH LRU

void VirtualMemory::insertTLB(int pid, int pageNumber, int frameNumber) {
    // Check for existing entry
    for (auto &entry : tlb) {
        if (entry.pid == pid && entry.pageNumber == pageNumber) {
            entry.frameNumber = frameNumber;
            entry.lastUsed = currentTime++;
            return;
        }
    }

    if ((int)tlb.size() < tlbSize) {
        tlb.push_back({pid, pageNumber, frameNumber, currentTime++});
        return;
    }

    // LRU eviction
    int lruIndex = 0;
    for (int i = 1; i < (int)tlb.size(); i++) {
        if (tlb[i].lastUsed < tlb[lruIndex].lastUsed) {
            lruIndex = i;
        }
    }

    tlb[lruIndex] = {pid, pageNumber, frameNumber, currentTime++};
}


  // LOAD PAGE INTO TWO-LEVEL PT

void VirtualMemory::loadPage(int pid, int pageNumber, int frameNumber) {
    int outer = (pageNumber >> 10) & 0x3FF;

    outerPageTable[{pid, outer}] = 1;  
    innerPageTable[{pid, pageNumber}] = frameNumber;
}


   //ADDRESS TRANSLATION

bool VirtualMemory::translateAddress(int pid, int virtualAddress, int& physicalAddress) {
    currentTime++;

    // 1. TLB lookup
    if (lookupTLB(pid, virtualAddress, physicalAddress)) {
        return true;
    }

    // 2. Extract page number + offset
    int pageNumber = virtualAddress >> 12;
    int offset = virtualAddress & 0xFFF;

    int outer = (pageNumber >> 10) & 0x3FF;

    // 3. Outer page table check
    if (outerPageTable.find({pid, outer}) == outerPageTable.end()) {
        return false;   // page fault
    }

    // 4. Inner table check
    if (innerPageTable.find({pid, pageNumber}) == innerPageTable.end()) {
        return false;   // page fault
    }

    int frame = innerPageTable[{pid, pageNumber}];

    // 5. Add to TLB
    insertTLB(pid, pageNumber, frame);

    // 6. Form physical address
    physicalAddress = (frame << 12) | offset;
    return true;
}


 //  STATS

void VirtualMemory::printStats() const {
    std::cout << "TLB Entries: " << tlb.size() << "\n";
}
