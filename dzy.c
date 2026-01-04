#include "bitsy.h"
#include <stdlib.h>

// decompressor: read compressed bitstream from stdin

int main() {
    unsigned char history[8];
    int hist_pos = 0;
    int have = 0;

    while (1) {
        unsigned short bit = read_bit();
        if (bit == 256) break; 

        if (bit == 1) {
	  //next 8 bits are a symbol
            unsigned short b = read_byte();
            if (b == 256) {
                
                break;
            }
            unsigned char ch = (unsigned char) b;
           
            write_byte(ch);

            
            history[hist_pos] = ch;
            hist_pos = (hist_pos + 1) & 7;
            if (have < 8) have++;
        } else {
	  //next 3 bits is psn
            int psn = 0;
            for (int i = 0; i < 3; ++i) {
                unsigned short bb = read_bit();
                if (bb == 256) {
                    goto done;
                }
                psn = (psn << 1) | (bb & 1);
            }
            if (psn >= have) {
	      //ignore
                goto done;
            }
            int idx = (hist_pos - 1 - psn);
            if (idx < 0) idx += 8;
            unsigned char ch = history[idx];
            write_byte(ch);
            history[hist_pos] = ch;
            hist_pos = (hist_pos + 1) & 7;
            if (have < 8) have++;
        }
    }

done:
    //flush writer
    flush_write_buffer();
    return 0;
}
