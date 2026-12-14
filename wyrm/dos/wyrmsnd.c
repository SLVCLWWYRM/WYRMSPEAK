/* ============================================================================
 * WYRMSND.C - Sound Blaster output + instant hush for WYRMSPEAK   (BYTE lane)
 * SilverClaw Gaming - WYRM486M - 2026-12-13
 * Open Watcom + DOS/4GW.  FIRST DRAFT FOR THE IRON (AST SB16 Vibra CT4170).
 *
 * Design:
 *   - One DMA ring buffer in conventional memory (DPMI DOS alloc), split into
 *     two halves.  Auto-init DMA plays it forever; at each half-done the card
 *     raises its IRQ, our ISR refills the half just played from the speech
 *     queue (or writes silence when the queue is empty).
 *   - HUSH stops the DSP's auto-init, masks the DMA, zeroes both halves, and
 *     clears the queue -> sound dies within one half-buffer (~12 ms here),
 *     i.e. instant.  This is the whole point of owning the card (not pcaudio).
 *
 * 16-bit signed mono @ 22050 Hz by default (native on SB16 / Vibra).
 * Set WSND_FORCE8 to play on 8-bit-only SB/Pro by dithering down.
 * ==========================================================================*/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dos.h>
#include <conio.h>
#include <i86.h>
#include "wyrmsnd.h"

/* ---- config read from the BLASTER env var (A220 I5 D1 H5 T6) ------------- */
static unsigned sb_base = 0x220;   /* AxxxX */
static unsigned sb_irq  = 5;       /* Ix    */
static unsigned sb_dma8 = 1;       /* Dx    */
static unsigned sb_dma16= 5;       /* Hx    */
static char     errbuf[96] = "";

/* ---- the ring buffer ---------------------------------------------------- */
#define HALF    1024                 /* samples per half (~46 ms @ 22050).   */
                                     /* Smaller = speech starts sooner for   */
                                     /* blind heroes (one IRQ every ~46 ms;  */
                                     /* lead-in ~1.5 halves ~= 70 ms, vs 280 */
                                     /* ms at 4096). bro note 4. For even     */
                                     /* lower latency the service can prefill */
                                     /* both halves (feed, then start).       */
#define RING    (HALF*2)             /* total samples in the ring            */
static s16     *ring = 0;            /* linear ptr to the DMA buffer         */
static unsigned ring_seg = 0;        /* real-mode segment (for the DMA addr) */
static unsigned ring_sel = 0;        /* DPMI selector  (for DPMI 0101h free) */
static unsigned long ring_phys = 0;  /* physical addr for the DMA controller */
static volatile int  cur_half = 0;   /* half the card is NOT playing (safe)  */

/* ---- the speech queue (what the engine feeds) --------------------------- */
#define QN  (22050*3)                /* ~3 s of lookahead; plenty            */
static s16  *queue = 0;
static volatile unsigned q_head = 0, q_tail = 0;   /* read / write indices   */
static volatile int  playing = 0;
static volatile int  hush_req = 0;   /* set by hush, read/cleared by the sink */

/* ---- old IRQ vector ----------------------------------------------------- */
static void (__interrupt __far *old_isr)(void);
static int   irq_vec;

/* ========================================================================= */
/* small DSP helpers                                                         */
/* ========================================================================= */
static void dsp_write(u8 v){
    while (inp(sb_base+0x0C) & 0x80) ;        /* wait: write-buffer busy      */
    outp(sb_base+0x0C, v);
}
static u8 dsp_read(void){
    while (!(inp(sb_base+0x0E) & 0x80)) ;     /* wait: data available         */
    return (u8)inp(sb_base+0x0A);
}
static int dsp_reset(void){
    int i;
    outp(sb_base+0x06, 1);
    for (i=0;i<8;i++) inp(sb_base+0x06);       /* ~3 us delay                  */
    outp(sb_base+0x06, 0);
    for (i=0;i<256;i++) if ((inp(sb_base+0x0E)&0x80) && inp(sb_base+0x0A)==0xAA) return 0;
    return -1;
}

/* ========================================================================= */
/* BLASTER env                                                               */
/* ========================================================================= */
static int parse_blaster(void){
    char *e = getenv("BLASTER");
    if (!e){ strcpy(errbuf,"BLASTER env not set"); return -1; }
    while (*e){
        char c = *e++;
        /* Only the port address (A) is hex; IRQ (I), DMA (D), HDMA (H) are
         * decimal - else I10/I11 would read as 16/17. (bro, note 5)         */
        int base = ((c|0x20)=='a') ? 16 : 10;
        unsigned v = (unsigned)strtol(e,&e,base);
        switch (c|0x20){
            case 'a': sb_base=v; break;
            case 'i': sb_irq =v; break;
            case 'd': sb_dma8=v; break;
            case 'h': sb_dma16=v; break;
            default: break;
        }
        while (*e==' ') e++;
    }
    return 0;
}

/* ========================================================================= */
/* 8237 DMA programming (16-bit channel path, 8-bit fallback)                */
/*  VERIFY on hardware: channel<->port maps and the page register table.     */
/* ========================================================================= */
#if WSND_FORCE8
  #define USE16 0
#else
  #define USE16 1
#endif

/* page-register ports indexed by DMA channel */
static const u8 pagereg[8] = {0x87,0x83,0x81,0x82,0x8F,0x8B,0x89,0x8A};

static void program_dma(void){
    unsigned ch   = USE16 ? sb_dma16 : sb_dma8;
    unsigned mask = USE16 ? 0xD4 : 0x0A;   /* mask port (16-bit vs 8-bit)     */
    unsigned clr  = USE16 ? 0xD8 : 0x0C;   /* clear flip-flop                 */
    unsigned mode = USE16 ? 0xD6 : 0x0B;   /* mode port                       */
    unsigned addrp= USE16 ? (0xC0 + (ch-4)*4) : (ch*2);       /* addr port     */
    unsigned cntp = USE16 ? (0xC2 + (ch-4)*4) : (ch*2+1);     /* count port    */
    unsigned long addr = ring_phys;
    unsigned long off, len;
    unsigned chbit = USE16 ? (ch-4) : ch;

    if (USE16){ off = (addr>>1) & 0xFFFF; len = RING - 1; }   /* 16-bit: words */
    else      { off =  addr      & 0xFFFF; len = (RING*2) - 1;}/* 8-bit: bytes  */

    outp(mask, 0x04 | chbit);                 /* mask channel while we set up  */
    outp(clr, 0);                             /* clear byte flip-flop          */
    outp(mode, 0x58 | chbit);                 /* single? no: 0x58=auto-init rd */
                                              /* 0x58 = auto-init + read + sngl*/
    outp(addrp, (u8)(off & 0xFF));
    outp(addrp, (u8)(off >> 8));
    outp(pagereg[ch], (u8)(addr >> 16));
    outp(clr, 0);
    outp(cntp, (u8)(len & 0xFF));
    outp(cntp, (u8)(len >> 8));
    outp(mask, chbit);                        /* unmask: DMA is armed          */
}
static void dma_mask_off(void){
    unsigned ch = USE16 ? sb_dma16 : sb_dma8;
    unsigned chbit = USE16 ? (ch-4) : ch;
    outp(USE16?0xD4:0x0A, 0x04 | chbit);      /* mask the channel = DMA halts  */
}

/* ========================================================================= */
/* the IRQ: a half finished -> refill it from the queue                      */
/* ========================================================================= */
static void refill_half(int half){
    s16 *dst = ring + half*HALF;
    unsigned i;
    for (i=0;i<HALF;i++){
        if (q_head != q_tail){ dst[i] = queue[q_head]; q_head=(q_head+1)%QN; }
        else dst[i] = 0;                      /* silence when nothing to say  */
    }
    if (q_head==q_tail) playing = 0;
}

static void __interrupt __far sb_isr(void){
    /* ack the card: reading the right status port clears its IRQ latch       */
    if (USE16) inp(sb_base+0x0F);             /* 16-bit ack  [VERIFY]         */
    else       inp(sb_base+0x0E);             /* 8-bit  ack                    */

    refill_half(cur_half);                    /* refill the half just played   */
    cur_half ^= 1;

    if (sb_irq >= 8) outp(0xA0,0x20);         /* EOI to slave PIC              */
    outp(0x20,0x20);                          /* EOI to master PIC             */
}

/* ========================================================================= */
/* DMA buffer in conventional memory via DPMI (DOS/4GW)                       */
/* ========================================================================= */
static int alloc_dma_buffer(void){
    union REGS r;
    unsigned paras = (RING*2 + 15) / 16 + 16;  /* bytes->paras, + slack        */
    r.w.ax = 0x0100;                           /* DPMI: allocate DOS memory    */
    r.w.bx = paras;
    int386(0x31,&r,&r);
    if (r.w.cflag){ strcpy(errbuf,"DPMI DOS-mem alloc failed"); return -1; }
    ring_seg = r.w.ax;                         /* DPMI 0100h: AX = real-mode seg */
    ring_sel = r.w.dx;                         /*             DX = selector      */
    /* DOS/4GW identity-maps low memory, so linear = physical = seg*16        */
    ring_phys= (unsigned long)ring_seg * 16;
    ring = (s16 *)ring_phys;                   /* flat ptr                     */
    /* VERIFY: a half must not straddle a 64K (8-bit) / 128K (16-bit) page.
       RING*2 = 16 KB here, so just keep the block inside one page; if the
       alloc lands badly, bump 'paras' and align ring_phys up.                */
    memset(ring,0,RING*2);
    return 0;
}
static void free_dma_buffer(void){
    union REGS r;
    if (!ring_sel) return;
    r.w.ax = 0x0101; r.w.dx = ring_sel;        /* DPMI: free DOS memory (selector) */
    int386(0x31,&r,&r);
    ring_seg = 0; ring_sel = 0; ring = 0;
}

/* ========================================================================= */
/* public API                                                                */
/* ========================================================================= */
int wyrmsnd_init(void){
    if (parse_blaster()) return -1;
    if (dsp_reset()){ strcpy(errbuf,"DSP reset failed - card asleep?"); return -1; }

    queue = (s16*)malloc((unsigned long)QN*sizeof(s16));
    if (!queue){ strcpy(errbuf,"queue malloc failed"); return -1; }
    if (alloc_dma_buffer()) { free(queue); queue=0; return -1; }

    /* hook the IRQ */
    irq_vec = (sb_irq<8) ? (0x08+sb_irq) : (0x70+(sb_irq-8));
    old_isr = _dos_getvect(irq_vec);
    _dos_setvect(irq_vec, sb_isr);
    if (sb_irq<8) outp(0x21, inp(0x21) & ~(1<<sb_irq));          /* unmask      */
    else        { outp(0xA1, inp(0xA1) & ~(1<<(sb_irq-8)));
                  outp(0x21, inp(0x21) & ~(1<<2)); }             /* + cascade   */

    dsp_write(0xD1);                            /* speaker on                  */
    /* set output sample rate (SB16): 0x41, hi, lo */
    dsp_write(0x41); dsp_write((u8)(WSND_RATE>>8)); dsp_write((u8)(WSND_RATE&0xFF));
    return 0;
}

void wyrmsnd_start(void){
    cur_half = 0;
    hush_req = 0;                              /* barge-in: a fresh line clears */
    memset(ring,0,RING*2);
    program_dma();
    /* SB16 auto-init, 16-bit: 0xB6, mode=0x10 (signed mono), len = HALF-1     */
    /* 8-bit auto-init:        0xC6, mode=0x00 (unsigned mono)                 */
    {
        unsigned blk = HALF - 1;               /* transfer-size per IRQ (halves)*/
        if (USE16){
            dsp_write(0xB6); dsp_write(0x10);
            dsp_write((u8)(blk&0xFF)); dsp_write((u8)(blk>>8));
        } else {
            dsp_write(0xC6); dsp_write(0x00);
            dsp_write((u8)(blk&0xFF)); dsp_write((u8)(blk>>8));
        }
    }
    playing = 1;
}

void wyrmsnd_feed(const s16 *s, unsigned n){
    unsigned i;
    for (i=0;i<n;i++){
        unsigned nt = (q_tail+1)%QN;
        if (nt==q_head) break;                 /* queue full - drop extra      */
        queue[q_tail]=s[i]; q_tail=nt;
    }
    if (!playing) { playing=1; }
}

/* free sample slots in the queue (one slot is always kept empty: full==tail+1) */
unsigned wyrmsnd_room(void){
    unsigned used = (q_tail + QN - q_head) % QN;
    return (QN - 1) - used;
}

int wyrmsnd_busy(void){ return playing || (q_head!=q_tail); }

/* ---- THE SEAM: bro's engine pushes chunks here (WSPK_SINK) --------------- */
/* 16-bit signed mono, 22050 Hz, up to ~60 ms (~1323 samples) per call.
 * We copy into the DMA queue; if it can't all fit we feed what fits and WAIT
 * for the IRQ to drain room, which paces the engine to real playback speed.
 * Returns non-zero the moment a hush is asked for, so the engine stops now. */
int wyrmsnd_sink(const short *s, int count, void *ctx){
    int off = 0;
    (void)ctx;
    /* NOTE: the sink never starts playback. The resident service calls
     * wyrmsnd_start() once per line, right before wspk_speak(). Only start()
     * clears hush_req - so a hush can't be undone by the next chunk, and a
     * mid-line queue underrun can't re-program the DMA. (bro, fix 3)        */
    while (off < count){
        unsigned room, take;
        if (hush_req) return 1;               /* cut: tell the engine to stop  */
        room = wyrmsnd_room();
        if (room == 0){                        /* queue full: let it drain      */
            do {
                if (hush_req) return 1;
            } while (wyrmsnd_room() == 0);      /* IRQ refills a half -> room    */
            room = wyrmsnd_room();
        }
        take = (unsigned)(count - off);
        if (take > room) take = room;
        wyrmsnd_feed(s + off, take);           /* room>0 guaranteed: no drops   */
        off += (int)take;
    }
    return 0;                                  /* keep going                    */
}

/* ---- THE INSTANT HUSH: flush everything, go silent NOW ------------------ */
void wyrmsnd_hush(void){
    hush_req = 1;                              /* tell the sink to stop feeding */
    _disable();
    q_head = q_tail = 0;                        /* drop every queued sample     */
    playing = 0;
    memset(ring,0,RING*2);                      /* kill what's mid-flight       */
    _enable();
    /* exit auto-init so the DSP stops at the end of the (now-silent) block,
       and pause immediately: 16-bit 0xD9/0xD5, 8-bit 0xDA/0xD0 */
    if (USE16){ dsp_write(0xD5); dsp_write(0xD9); }
    else      { dsp_write(0xD0); dsp_write(0xDA); }
    dma_mask_off();                            /* and halt the DMA channel     */
    /* result: the buffer is zeroed and the channel masked -> silence at once
       (the DMA mask stops output immediately; any sample already latched is
       the last one heard). Feels instant. */
}

void wyrmsnd_close(void){
    wyrmsnd_hush();
    dsp_write(0xD3);                            /* speaker off                 */
    dsp_reset();
    if (sb_irq<8) outp(0x21, inp(0x21) | (1<<sb_irq));          /* mask IRQ     */
    _dos_setvect(irq_vec, old_isr);
    free_dma_buffer();
    if (queue){ free(queue); queue=0; }
}

const char *wyrmsnd_err(void){ return errbuf; }
