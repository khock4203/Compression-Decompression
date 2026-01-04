#include "bitsy.h"
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

//Input buffering
#define BUF_SIZE 1024

static unsigned char in_buf[BUF_SIZE];
static ssize_t in_bytes = 0;   
static ssize_t in_pos = 0;     
static int in_bitpos = 0;


//Output Buffering
static unsigned char out_buf[BUF_SIZE];
static ssize_t out_count = 0;  //bytes fo to out_buf

//Accumulator
static unsigned char out_acc = 0;   
static int out_acc_bits = 0;        

//return byte size or 0 if not or -1 if error
static ssize_t refill_inbuf() {
    in_bytes = read(0, in_buf, BUF_SIZE);
    if (in_bytes > 0) {
        in_pos = 0;
        in_bitpos = 0;
    }
    return in_bytes;
}

//flush out_buf
static int flush_outbuf_full() {
    ssize_t written = 0;
    ssize_t to_write = out_count;
    unsigned char *p = out_buf;
    while (to_write > 0) {
        written = write(1, p, (size_t) to_write);
        if (written <= 0) return -1;
        to_write -= written;
        p += written;
    }
    out_count = 0;
    return 0;
}

//Read bit
unsigned short read_bit(){
  //Make sure byte is in buffer
    if (in_pos >= in_bytes) {
        ssize_t r = refill_inbuf();
        if (r <= 0) {
	  //EOF
            return 256;
        }
    }

    unsigned char cur = in_buf[in_pos];
    //Extract MSB-first
    unsigned short bit = (cur >> (7 - in_bitpos)) & 1;
    in_bitpos++;
    if (in_bitpos == 8) {
        in_bitpos = 0;
        in_pos++;
    }
    return bit;
}

//read_byte, if at boundry return directly if not assemble from bit reads
unsigned short read_byte(){
    if (in_bitpos == 0) {
        if (in_pos >= in_bytes) {
            ssize_t r = refill_inbuf();
            if (r <= 0) return 256;
        }
        unsigned short b = in_buf[in_pos++];
        return b;
    }

   
    unsigned int value = 0;
    for (int i = 0; i < 8; ++i) {
        unsigned short bit = read_bit();
        if (bit == 256) return 256;
        value = (value << 1) | (bit & 1);
    }
    return (unsigned short) (value & 0xFF);
}

// Write bit
void write_bit(unsigned char bit) {
    bit &= 1;
    out_acc = (unsigned char) ((out_acc << 1) | (bit & 1));
    out_acc_bits++;

    if (out_acc_bits == 8) {
       
        out_buf[out_count++] = out_acc;
        out_acc = 0;
        out_acc_bits = 0;
        if (out_count == BUF_SIZE) {
	  //flush
            if (flush_outbuf_full() < 0) {
            }
        }
    }
}


void write_byte(unsigned char byte) {
    for (int i = 7; i >= 0; --i) {
        unsigned char bit = (byte >> i) & 1;
        write_bit(bit);
    }
}

//Partial accumulator byte, pad remaining bits with 1s
void flush_write_buffer() {
    
    if (out_acc_bits > 0) {
     
        int remaining = 8 - out_acc_bits;
        for (int i = 0; i < remaining; ++i) {
            out_acc = (unsigned char) ((out_acc << 1) | 1);
        }
       
        out_buf[out_count++] = out_acc;
        out_acc = 0;
        out_acc_bits = 0;
    }

    //flush remaining bits
    if (out_count > 0) {
        
        ssize_t total = out_count;
        ssize_t written = 0;
        unsigned char *p = out_buf;
        while (total > 0) {
            written = write(1, p, (size_t) total);
            if (written <= 0) break;
            total -= written;
            p += written;
        }
        out_count = 0;
    }
}
