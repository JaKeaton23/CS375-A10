#include "Clock.h"
#include <iostream>

Clock::Clock(int frameCount)
    : frameCount(frameCount), clockHand(0) {

    frames.resize(frameCount);

    // initialize frames as empty
    for (int i = 0; i < frameCount; i++) {
        frames[i].pid = -1;
        frames[i].pageNumber = -1;
        frames[i].referenced = false;
    }
}


int Clock::evictAndReplace(int pid, int pageNumber, int& evictedPage) {

    while (true) {
        FrameEntry &current = frames[clockHand];

        // Case 1: Empty frame → use it immediately
        if (current.pid == -1) {
            evictedPage = -1; // no eviction occurred
            current.pid = pid;
            current.pageNumber = pageNumber;
            current.referenced = true;

            int usedFrame = clockHand;
            clockHand = (clockHand + 1) % frameCount;
            return usedFrame;
        }

        // Case 2: referenced bit = 1 → give second chance
        if (current.referenced) {
            current.referenced = false;
            clockHand = (clockHand + 1) % frameCount;
        }
        else {
            // Case 3: referenced == 0 → evict this frame
            evictedPage = current.pageNumber;

            current.pid = pid;
            current.pageNumber = pageNumber;
            current.referenced = true;

            int victimIndex = clockHand;
            clockHand = (clockHand + 1) % frameCount;
            return victimIndex;
        }
    }
}
