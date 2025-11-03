
#include <iostream>
#include <vector>
#include <iomanip>
#include <stdexcept>
#include <fstream>
using namespace std;


const int PAGE_SIZE = 256;
const int NUM_FRAMES = 8;
const int NUM_SEGMENTS = 4;
const int PAGES_PER_SEG = 8;



// Inner page table entry
struct PageTableEntry {
    int frame;
    bool valid;
    bool referenced;
    bool modified;
    PageTableEntry() : frame(-1), valid(false), referenced(false), modified(false) {}
};

// Two-level page table (outer -> inner)
struct TwoLevelPageTable {
    vector<vector<PageTableEntry>> level1;
    TwoLevelPageTable(int numPages, int split = 2) {
        // split divides pages into groups (simulate 2-level)
        int outerCount = split;
        int innerCount = numPages / split;
        level1.resize(outerCount, vector<PageTableEntry>(innerCount));
    }
};

// Segment info
struct Segment {
    int base;
    int limit;
    bool writeProtect;
    TwoLevelPageTable table;
    Segment(int numPages = PAGES_PER_SEG)
        : base(0), limit(0), writeProtect(false), table(numPages) {}
};

// ====================== PHYSICAL MEMORY (LRU) ======================

class PhysicalMemory {
private:
    struct Frame {
        int pageID;
        long long lastUsed;
        Frame() : pageID(-1), lastUsed(0) {}
    };
    vector<Frame> frames;
    long long clockTime;

public:
    PhysicalMemory(int size = NUM_FRAMES) : frames(size), clockTime(0) {}

    int allocateFrameLRU(int pageID) {
        clockTime++;

        // Step 1: look for free frame
        for (int i = 0; i < (int)frames.size(); ++i) {
            if (frames[i].pageID == -1) {
                frames[i].pageID = pageID;
                frames[i].lastUsed = clockTime;
                return i;
            }
        }

        // Step 2: find least recently used frame
        int victim = 0;
        long long oldest = frames[0].lastUsed;
        for (int i = 1; i < (int)frames.size(); ++i) {
            if (frames[i].lastUsed < oldest) {
                oldest = frames[i].lastUsed;
                victim = i;
            }
        }

        cout << "  [Replacement: LRU] Frame " << victim
             << " replaced (PageID=" << frames[victim].pageID
             << " -> " << pageID << ")\n";

        frames[victim].pageID = pageID;
        frames[victim].lastUsed = clockTime;
        return victim;
    }

    void touchFrame(int frameIndex) {
        clockTime++;
        frames[frameIndex].lastUsed = clockTime;
    }

    void printFrames() {
        cout << "\n[Physical Memory Frames]\n";
        for (int i = 0; i < (int)frames.size(); ++i) {
            cout << "  Frame " << setw(2) << i << ": ";
            if (frames[i].pageID == -1)
                cout << "(empty)";
            else
                cout << "Page " << frames[i].pageID
                     << " (LastUsed=" << frames[i].lastUsed << ")";
            cout << "\n";
        }
    }
};

// ====================== SEGMENT MANAGER ======================

class SegmentManager {
private:
    vector<Segment> segments;
    PhysicalMemory memory;

public:
    SegmentManager() : segments(NUM_SEGMENTS), memory(NUM_FRAMES) {
        setupDemoSegments();
    }

    void setupDemoSegments() {
        for (int i = 0; i < NUM_SEGMENTS; ++i) {
            segments[i].base = i * PAGES_PER_SEG * PAGE_SIZE;
            segments[i].limit = PAGES_PER_SEG * PAGE_SIZE;
            segments[i].writeProtect = (i % 2 == 0); // alternate protection
        }
    }

    // Helper to access two-level page
    PageTableEntry &getPageEntry(int segNum, int pageNum) {
        TwoLevelPageTable &table = segments[segNum].table;
        int outer = pageNum / (PAGES_PER_SEG / 2);
        int inner = pageNum % (PAGES_PER_SEG / 2);
        return table.level1[outer][inner];
    }

    int translateAddress(int segNum, int pageNum, int offset, char mode) {
        if (segNum >= NUM_SEGMENTS) throw runtime_error("Invalid segment");
        Segment &seg = segments[segNum];

        if (offset >= seg.limit)
            throw runtime_error("Segmentation violation");

        PageTableEntry &entry = getPageEntry(segNum, pageNum);

        // Page fault handling
        if (!entry.valid) {
            cout << "  [Page Fault] Segment " << segNum << " Page " << pageNum << "\n";
            int pageID = segNum * 100 + pageNum;
            entry.frame = memory.allocateFrameLRU(pageID);
            entry.valid = true;
        }

        // Protection check
        if (mode == 'W' && seg.writeProtect)
            throw runtime_error("Protection violation: write denied");

        int physicalAddress = (entry.frame * PAGE_SIZE) + offset;
        entry.referenced = true;
        if (mode == 'W') entry.modified = true;
        memory.touchFrame(entry.frame);
        return physicalAddress;
    }

    void printState() {
        memory.printFrames();
        cout << "\n[Segment Tables]\n";
        for (int i = 0; i < NUM_SEGMENTS; ++i) {
            cout << "Segment " << i << ": "
                 << (segments[i].writeProtect ? "(write-protected)" : "(writable)") << "\n";
            TwoLevelPageTable &table = segments[i].table;
            for (int o = 0; o < (int)table.level1.size(); ++o) {
                cout << "  Outer[" << o << "]:\n";
                for (int j = 0; j < (int)table.level1[o].size(); ++j) {
                    PageTableEntry &e = table.level1[o][j];
                    cout << "    Inner[" << j << "] -> Frame " << setw(2) << e.frame
                         << " | Valid: " << e.valid
                         << " | Ref: " << e.referenced
                         << " | Mod: " << e.modified << "\n";
                }
            }
            cout << "\n";
        }
    }
};

// ====================== MAIN PROGRAM ======================

int main() {
    cout << "==============================\n";
    cout << "Segmented + Paged Memory Simulator (Parts 1–4)\n";
    cout << "==============================\n\n";

    SegmentManager system;

    ifstream fin("input.txt");
    if (!fin) {
        cerr << "Error: could not open input.txt\n";
        return 1;
    }

    int seg, page, offset;
    char mode;
    while (fin >> seg >> page >> offset >> mode) {
        cout << "Accessing Seg=" << seg << " Page=" << page
             << " Offset=" << offset << " Mode=" << mode << "\n";
        try {
            int pa = system.translateAddress(seg, page, offset, mode);
            cout << "  -> Physical Address: " << pa << "\n";
        } catch (const exception &e) {
            cout << "  -> ERROR: " << e.what() << "\n";
        }
    }

    cout << "\n=== Final Memory State ===\n";
    system.printState();
    return 0;
}
