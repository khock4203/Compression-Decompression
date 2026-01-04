#include "bitsy.h"
#include <stdlib.h>

// compressor: read bytes from stdin and write compressed bitstream to stdout

int main() {
    unsigned char history[8];
    int hist_pos = 0;    
    int have = 0;        

    // Read input bytes using read_byte
    while (1) {
        unsigned short rb = read_byte();
        if (rb == 256) break;   
        unsigned char cur = (unsigned char) rb;

        // search history for a match
        int found = -1;
        for (int psn = 0; psn < have && psn < 8; ++psn) {
            int idx = (hist_pos - 1 - psn);
            if (idx < 0) idx += 8;
            if (history[idx] == cur) {
                found = psn;
                break;
            }
        }

        if (found >= 0) {
	  //0 followed by 3-bit psn
            write_bit(0);
            write_bit((found >> 2) & 1);
            write_bit((found >> 1) & 1);
            write_bit(found & 1);
        } else {
	  //1 followed by full 8-bit symbol 
            write_bit(1);
            write_byte(cur);
        }

        //update history
        history[hist_pos] = cur;
        hist_pos = (hist_pos + 1) & 7;
        if (have < 8) have++;
    }

    //pad remaining bits with ones and flush
    flush_write_buffer();
    return 0;
}
