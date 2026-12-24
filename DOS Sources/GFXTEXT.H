/*
 * GFXTEXT.H - runs the text user interface in graphics modes.
 * Shared by NOTE16.CPP (Turbo C++) and NOTE32.CPP (DJGPP); included at the end of both.
 *
 * The editor keeps drawing characters and colours into "text memory". In a graphics
 * mode that memory is an ordinary RAM buffer, and gfx_flush() draws every cell that
 * changed as pixels, with the font from the video ROM (same idea as HCTEXT).
 *
 * Modes: CGA 4,5,6 - EGA/VGA 0Dh to 13h - VESA 4, 8, 15, 16, 24 and 32 bits per pixel.
 */
#ifndef __DJGPP__
#pragma codeseg GFX_TEXT  /* NOTE16's own 64 KB code segment is nearly full */
#endif

#define GFX_PLANAR 1   /* 16 colours in 4 planes */
#define GFX_BITS   2   /* 1 bit per pixel */
#define GFX_CGA4   3   /* 2 bits per pixel */
#define GFX_PACKED 4   /* 1 to 4 bytes per pixel */
#define GFX_MAX_COLS 160

int gfx_kind = 0;
int gfx_w, gfx_h, gfx_bypp;
int gfx_interlaced;             /* CGA: odd lines live 8 KB higher */
int gfx_two_tone;               /* the mode can only show dark and lit pixels */
unsigned int gfx_pitch, gfx_seg;
int gfx_window, gfx_bank;       /* VESA bank switching */
unsigned long gfx_gran, gfx_winsize;
unsigned long gfx_pal[16];
unsigned char* gfx_font = NULL; /* 256 characters, font_height bytes each */
unsigned char* gfx_shown = NULL; /* what is on the screen now */
int gfx_old_mode = -1, gfx_old_rows = 25; /* mode to go back to, if we changed it */
int gfx_mask;                   /* value in the VGA bit mask register */

unsigned char gfx_row[GFX_MAX_COLS * 2];
unsigned char gfx_fg[GFX_MAX_COLS], gfx_bg[GFX_MAX_COLS];
unsigned char* gfx_glyph[GFX_MAX_COLS];
unsigned char gfx_line[GFX_MAX_COLS * 8 * 4];
unsigned char gfx_info[256];    /* VESA mode information */

static const unsigned char gfx_rgb[16][3] = {
    {0,0,0}, {0,0,170}, {0,170,0}, {0,170,170}, {170,0,0}, {170,0,170}, {170,85,0}, {170,170,170},
    {85,85,85}, {85,85,255}, {85,255,85}, {85,255,255}, {255,85,85}, {255,85,255}, {255,255,85}, {255,255,255}
};

/* --- The few things that differ between real mode and DJGPP --- */
unsigned int gr_ax, gr_bx, gr_cx, gr_dx, gr_es, gr_bp;

#ifdef __DJGPP__
void gfx_int10(int with_info) {
    __dpmi_regs r;
    memset(&r, 0, sizeof(r));
    r.x.ax = gr_ax; r.x.bx = gr_bx; r.x.cx = gr_cx; r.x.dx = gr_dx;
    if (with_info) {
        memset(gfx_info, 0, 256);
        dosmemput(gfx_info, 256, __tb);
        r.x.es = __tb >> 4; r.x.di = __tb & 15;
    }
    __dpmi_int(0x10, &r);
    gr_ax = r.x.ax; gr_bx = r.x.bx; gr_cx = r.x.cx; gr_dx = r.x.dx; gr_es = r.x.es; gr_bp = r.x.bp;
    if (with_info) dosmemget(__tb, 256, gfx_info);
}
#define gfx_out16(port, value) outportw(port, value)
void gfx_get_low(unsigned char* to, unsigned int seg, unsigned int off, int n) { dosmemget(seg * 16L + off, n, to); }
void gfx_write(unsigned int off, unsigned char* from, unsigned int n) { dosmemput(from, n, gfx_seg * 16L + off); }
void gfx_poke(unsigned int off, unsigned char v) { _farpokeb(_dos_ds, gfx_seg * 16L + off, v); }
unsigned char gfx_peek(unsigned int off) { return _farpeekb(_dos_ds, gfx_seg * 16L + off); }
void gfx_get_row(int row) { dosmemget(video_address + row * SCREEN_COLS * 2L, SCREEN_COLS * 2, gfx_row); }
int gfx_make_shadow(unsigned int bytes) {
    int selector, seg = __dpmi_allocate_dos_memory((bytes + 15) >> 4, &selector);
    if (seg == -1) return 0;
    video_address = seg * 16L;
    return 1;
}
#else
void gfx_int10(int with_info) {
    struct REGPACK r;
    memset(&r, 0, sizeof(r));
    r.r_ax = gr_ax; r.r_bx = gr_bx; r.r_cx = gr_cx; r.r_dx = gr_dx;
    if (with_info) {
        memset(gfx_info, 0, 256);
        r.r_es = FP_SEG((void far*)gfx_info); r.r_di = FP_OFF((void far*)gfx_info);
    }
    intr(0x10, &r);
    gr_ax = r.r_ax; gr_bx = r.r_bx; gr_cx = r.r_cx; gr_dx = r.r_dx; gr_es = r.r_es; gr_bp = r.r_bp;
}
#define gfx_out16(port, value) outport(port, value)
void gfx_get_low(unsigned char* to, unsigned int seg, unsigned int off, int n) { _fmemcpy(to, MK_FP(seg, off), n); }
void gfx_write(unsigned int off, unsigned char* from, unsigned int n) { _fmemcpy(MK_FP(gfx_seg, off), from, n); }
void gfx_poke(unsigned int off, unsigned char v) { unsigned char far* p = (unsigned char far*)MK_FP(gfx_seg, off); *p = v; }
unsigned char gfx_peek(unsigned int off) { volatile unsigned char far* p = (volatile unsigned char far*)MK_FP(gfx_seg, off); return *p; }
void gfx_get_row(int row) { _fmemcpy(gfx_row, MK_FP(video_segment, row * SCREEN_COLS * 2), SCREEN_COLS * 2); }
int gfx_make_shadow(unsigned int bytes) {
    char far* raw = (char far*)malloc(bytes + 16);
    if (!raw) return 0;
    video_segment = FP_SEG(raw) + ((FP_OFF(raw) + 15) >> 4);
    return 1;
}
#endif

/* --- Video modes --- */
void gfx_call(unsigned int ax, unsigned int bx, unsigned int cx, unsigned int dx) {
    gr_ax = ax; gr_bx = bx; gr_cx = cx; gr_dx = dx;
    gfx_int10(0);
}

int gfx_has_ega() { gfx_call(0x1200, 0xFF10, 0, 0); return (gr_bx & 0xFF) != 0x10; }
int gfx_has_vga() { gfx_call(0x1A00, 0, 0, 0); return (gr_ax & 0xFF) == 0x1A; }

int gfx_current_mode() {
    gfx_call(0x4F03, 0, 0, 0);
    if (gr_ax == 0x004F && (gr_bx & 0x3FFF) >= 0x100) return gr_bx & 0x3FFF;
    gfx_call(0x0F00, 0, 0, 0);
    return gr_ax & 0x7F;
}

int gfx_set_mode(int mode) {
    if (mode >= 0x100) gfx_call(0x4F02, mode, 0, 0);
    else gfx_call(mode, 0, 0, 0);
    return gfx_current_mode() == mode;
}

void gfx_geometry(int kind, unsigned int seg, int w, int h, unsigned int pitch) {
    gfx_kind = kind; gfx_seg = seg; gfx_w = w; gfx_h = h; gfx_pitch = pitch;
}

unsigned int gfx_info16(int at) { return gfx_info[at] | ((unsigned int)gfx_info[at + 1] << 8); }

/* Works out how to draw in a mode. 1 = we can, 0 = it is a text mode, -1 = graphics we cannot draw */
int gfx_probe(int mode) {
    int i, bpp, model;
    gfx_kind = 0; gfx_interlaced = 0; gfx_two_tone = 0; gfx_bypp = 1;
    gfx_window = 0; gfx_gran = gfx_winsize = 65536L;

    if (mode <= 3 || mode == 7) return 0;
    if (mode <= 6) {
        gfx_geometry(mode == 6 ? GFX_BITS : GFX_CGA4, 0xB800, mode == 6 ? 640 : 320, 200, 80);
        gfx_interlaced = 1;
        gfx_two_tone = (mode == 6);
        return 1;
    }
    switch (mode) {
    case 0x0D: gfx_geometry(GFX_PLANAR, 0xA000, 320, 200, 40); return 1;
    case 0x0E: gfx_geometry(GFX_PLANAR, 0xA000, 640, 200, 80); return 1;
    case 0x0F: gfx_geometry(GFX_PLANAR, 0xA000, 640, 350, 80); gfx_two_tone = 1; return 1;
    case 0x10: gfx_geometry(GFX_PLANAR, 0xA000, 640, 350, 80); return 1;
    case 0x11: gfx_geometry(GFX_BITS, 0xA000, 640, 480, 80); gfx_two_tone = 1; return 1;
    case 0x12: gfx_geometry(GFX_PLANAR, 0xA000, 640, 480, 80); return 1;
    case 0x13:
        gfx_geometry(GFX_PACKED, 0xA000, 320, 200, 320);
        for (i = 0; i < 16; i++) gfx_pal[i] = i;
        return 1;
    }
    if (mode < 0x100) { /* A mode number of the card's own: is the VGA drawing text or pixels? */
        if (!gfx_has_vga()) return 0;
        outportb(0x3CE, 6);
        return (inportb(0x3CF) & 1) ? -1 : 0;
    }

    gr_ax = 0x4F01; gr_bx = 0; gr_cx = mode; gr_dx = 0;
    gfx_int10(1);
    if (gr_ax != 0x004F) return -1;
    if (!(gfx_info[0] & 0x10)) return 0;
    if ((gfx_info[2] & 5) == 5) { gfx_window = 0; gfx_seg = gfx_info16(8); }
    else if ((gfx_info[3] & 5) == 5) { gfx_window = 1; gfx_seg = gfx_info16(10); }
    else return -1;
    if (gfx_seg == 0) return -1;
    if (gfx_info16(4)) gfx_gran = gfx_info16(4) * 1024L;
    if (gfx_info16(6)) gfx_winsize = gfx_info16(6) * 1024L;
    if (gfx_winsize > 65536L) gfx_winsize = 65536L;
    bpp = gfx_info[0x19]; model = gfx_info[0x1B];
    if (gfx_info16(0x12) < 320 || gfx_info16(0x14) < 200) return -1;
    gfx_geometry(0, gfx_seg, gfx_info16(0x12), gfx_info16(0x14), gfx_info16(0x10));

    if (bpp == 4 && model == 3) { gfx_kind = GFX_PLANAR; return 1; }
    if (bpp == 8 && model == 4) {
        gfx_kind = GFX_PACKED;
        for (i = 0; i < 16; i++) gfx_pal[i] = i;
        return 1;
    }
    if (bpp >= 15 && (model == 4 || model == 6)) {
        int rs = gfx_info[0x1F], rp = gfx_info[0x20], gs = gfx_info[0x21];
        int gp = gfx_info[0x22], bs = gfx_info[0x23], bp = gfx_info[0x24];
        gfx_kind = GFX_PACKED;
        gfx_bypp = (bpp + 7) / 8;
        if (rs == 0) { /* VBE 1.x: standard layouts */
            if (bpp == 15) { rs = 5; rp = 10; gs = 5; gp = 5; bs = 5; bp = 0; }
            else if (bpp == 16) { rs = 5; rp = 11; gs = 6; gp = 5; bs = 5; bp = 0; }
            else { rs = 8; rp = 16; gs = 8; gp = 8; bs = 8; bp = 0; }
        }
        for (i = 0; i < 16; i++) {
            gfx_pal[i] = ((unsigned long)(gfx_rgb[i][0] >> (8 - rs)) << rp) |
                         ((unsigned long)(gfx_rgb[i][1] >> (8 - gs)) << gp) |
                         ((unsigned long)(gfx_rgb[i][2] >> (8 - bs)) << bp);
        }
        return 1;
    }
    return -1;
}

/* Copies the ROM font. Returns 0 if characters 128-255 have no shapes (plain CGA). */
int gfx_load_font() {
    int i, high_ok = 1;
    if (gfx_has_ega()) {
        gfx_call(0x1130, font_height == 16 ? 0x0600 : (font_height == 14 ? 0x0200 : 0x0300), 0, 0);
        gfx_get_low(gfx_font, gr_es, gr_bp, (font_height == 8 ? 128 : 256) * font_height);
        if (font_height == 8) {
            gfx_call(0x1130, 0x0400, 0, 0);
            gfx_get_low(gfx_font + 1024, gr_es, gr_bp, 1024);
        }
    } else {
        unsigned char v[4]; /* INT 1Fh points at the upper half, if GRAFTABL loaded one */
        gfx_get_low(gfx_font, 0xF000, 0xFA6E, 1024);
        gfx_get_low(v, 0, 0x1F * 4, 4);
        high_ok = (v[0] | v[1] | v[2] | v[3]) != 0;
        if (high_ok) gfx_get_low(gfx_font + 1024, v[2] | ((unsigned int)v[3] << 8), v[0] | ((unsigned int)v[1] << 8), 1024);
        else memset(gfx_font + 1024, 0, 1024);
    }
    /* The mouse pointer has its own shape in the CURSOR_CHAR slot */
    for (i = 0; i < font_height; i++)
        gfx_font[CURSOR_CHAR * font_height + i] = (font_height == 8) ? mouse_arrow88[i] : mouse_arrow[i];
    return high_ok;
}

/* --- Drawing --- */
unsigned int gfx_select(unsigned long off) {
    int bank;
    if (off < gfx_winsize && gfx_bank == 0) return (unsigned int)off;
    bank = (int)(off / gfx_gran);
    if (bank != gfx_bank) {
        if (video_mode >= 0x100) gfx_call(0x4F05, gfx_window, 0, bank);
        gfx_bank = bank;
    }
    return (unsigned int)(off - bank * gfx_gran);
}

void gfx_put(unsigned long off, unsigned char* from, unsigned int n) {
    while (n) {
        unsigned int at = gfx_select(off);
        unsigned long room = gfx_winsize - at;
        unsigned int part = (room < n) ? (unsigned int)room : n;
        gfx_write(at, from, part);
        off += part; from += part; n -= part;
    }
}

unsigned long gfx_line_start(int y) {
    if (gfx_interlaced) return (y & 1) * 0x2000L + (y >> 1) * 80;
    return (unsigned long)y * gfx_pitch;
}

void gfx_set_mask(int mask) {
    if (mask != gfx_mask) { gfx_out16(0x3CE, (mask << 8) | 8); gfx_mask = mask; }
}

/* Picks the colours for a cell. Modes with few colours show normal text as light on
   dark, and anything on another background (selection, buttons) reversed. */
void gfx_cell_colors(int c, unsigned char attr, int base_bg) {
    unsigned char fg = attr & 15, bg = attr >> 4;
    if (gfx_two_tone) {
        fg = (bg == base_bg) ? 15 : 0;
        bg = 15 - fg;
    } else if (gfx_kind == GFX_CGA4) {
        if (bg == base_bg) { bg = 0; fg = (fg == 8) ? 1 : 3; }
        else { bg = ((bg & 7) == 4) ? 2 : 1; fg = 0; }
    }
    gfx_fg[c] = fg; gfx_bg[c] = bg;
}

/* Draws cells first..last of a text row, one pixel line at a time */
void gfx_draw_run(int row, int first, int last) {
    int y, c, i;
    for (y = 0; y < font_height; y++) {
        unsigned long off = gfx_line_start(row * font_height + y);
        unsigned char* p = gfx_line;

        if (gfx_kind == GFX_PLANAR) {
            off += first;
            for (c = first; c <= last; c++, off++) {
                unsigned char bits = gfx_glyph[c][y];
                unsigned int at = gfx_select(off);
                gfx_set_mask(0xFF);
                if (bits == 0xFF) gfx_poke(at, gfx_fg[c]);
                else {
                    gfx_poke(at, gfx_bg[c]);
                    if (bits) {
                        gfx_peek(at); /* the card remembers the background... */
                        gfx_set_mask(bits);
                        gfx_poke(at, gfx_fg[c]); /* ...and only these pixels change */
                    }
                }
            }
            continue;
        }

        for (c = first; c <= last; c++) {
            unsigned char bits = gfx_glyph[c][y];
            if (gfx_kind == GFX_BITS) *p++ = gfx_fg[c] ? bits : (unsigned char)~bits;
            else if (gfx_kind == GFX_CGA4) {
                for (i = 0; i < 2; i++) {
                    unsigned char wide = 0;
                    if (bits & 0x80) wide |= 0xC0;
                    if (bits & 0x40) wide |= 0x30;
                    if (bits & 0x20) wide |= 0x0C;
                    if (bits & 0x10) wide |= 0x03;
                    *p++ = (wide & (gfx_fg[c] * 0x55)) | (~wide & (gfx_bg[c] * 0x55));
                    bits <<= 4;
                }
            }
            else if (gfx_bypp == 1) {
                unsigned char fg = gfx_fg[c], bg = gfx_bg[c];
                for (i = 0; i < 8; i++) { *p++ = (bits & 0x80) ? fg : bg; bits <<= 1; }
            }
            else {
                unsigned long fg = gfx_pal[gfx_fg[c]], bg = gfx_pal[gfx_bg[c]];
                for (i = 0; i < 8; i++) {
                    unsigned long v = (bits & 0x80) ? fg : bg;
                    *p++ = (unsigned char)v;
                    *p++ = (unsigned char)(v >> 8);
                    if (gfx_bypp > 2) *p++ = (unsigned char)(v >> 16);
                    if (gfx_bypp > 3) *p++ = 0;
                    bits <<= 1;
                }
            }
        }
        if (gfx_kind == GFX_BITS) off += first;
        else if (gfx_kind == GFX_CGA4) off += first * 2;
        else off += (unsigned long)first * 8 * gfx_bypp;
        gfx_put(off, gfx_line, (unsigned int)(p - gfx_line));
    }
}

/* Draws every cell that changed since the last call. Does nothing in text modes. */
void gfx_flush() {
    int row, c, started = 0, base_bg;
    int row_bytes = SCREEN_COLS * 2;
    if (!gfx_kind) return;
    base_bg = get_bg_color() >> 4;

    for (row = 0; row < SCREEN_ROWS; row++) {
        unsigned char* shown = gfx_shown + row * row_bytes;
        gfx_get_row(row);
        if (memcmp(gfx_row, shown, row_bytes) == 0) continue;

        if (!started) {
            started = 1;
            gfx_bank = (video_mode >= 0x100) ? -1 : 0; /* someone else may have moved the window */
            if (gfx_kind == GFX_PLANAR) {
                gfx_mask = -1;
                gfx_out16(0x3C4, 0x0F02); /* all planes */
                gfx_out16(0x3CE, 0x0001);
                gfx_out16(0x3CE, 0x0003);
                gfx_out16(0x3CE, 0x0205); /* write mode 2: the byte written is a colour */
            }
        }
        for (c = 0; c < SCREEN_COLS; c++) {
            int first = c;
            while (c < SCREEN_COLS && (gfx_row[c * 2] != shown[c * 2] || gfx_row[c * 2 + 1] != shown[c * 2 + 1])) {
                gfx_glyph[c] = gfx_font + gfx_row[c * 2] * font_height;
                gfx_cell_colors(c, gfx_row[c * 2 + 1], base_bg);
                c++;
            }
            if (c > first) gfx_draw_run(row, first, c - 1);
        }
        memcpy(shown, gfx_row, row_bytes);
    }
    if (started && gfx_kind == GFX_PLANAR) { /* back to what the BIOS expects */
        gfx_set_mask(0xFF);
        gfx_out16(0x3CE, 0x0005);
    }
}

/* --- Start and end --- */
/* Takes /G and /G:mode out of the command line; returns the new argc */
int gfx_parse_args(int argc, char* argv[]) {
    int i, n = 1;
    for (i = 1; i < argc; i++) {
        char* a = argv[i];
        if ((a[0] == '/' || a[0] == '-') && toupper(a[1]) == 'G' && (a[2] == '\0' || a[2] == ':'))
            gfx_wanted = (a[2] == ':') ? (int)strtol(a + 3, NULL, 16) : -1;
        else argv[n++] = a;
    }
    if (n < argc) argv[n] = NULL;
    return n;
}

/* Called once the text layout is known. Leaves everything alone in a text mode. */
void gfx_setup() {
    int start_mode = gfx_current_mode();
    int found = gfx_probe(start_mode);
    int mode = start_mode;

    if (gfx_wanted || found < 0) {
        int tries[2], i;
        tries[0] = (gfx_wanted > 0) ? gfx_wanted : 0;
        tries[1] = gfx_has_vga() ? 0x12 : (gfx_has_ega() ? 0x10 : 6);
        gfx_old_mode = start_mode; gfx_old_rows = SCREEN_ROWS;
        found = 0;
        for (i = 0; i < 2 && found != 1; i++) {
            mode = tries[i];
            if (mode && gfx_set_mode(mode)) found = gfx_probe(mode);
        }
        if (found != 1) { gfx_set_mode(3); gfx_kind = 0; return; }
    }
    if (found != 1) { gfx_kind = 0; return; }

    video_mode = mode;
    font_height = (gfx_h >= 400) ? 16 : ((gfx_h >= 350) ? 14 : 8);
    SCREEN_COLS = gfx_w / 8;
    if (SCREEN_COLS > GFX_MAX_COLS) SCREEN_COLS = GFX_MAX_COLS;
    SCREEN_ROWS = gfx_h / font_height;

    gfx_font = (unsigned char*)malloc(256 * 16);
    gfx_shown = (unsigned char*)malloc(SCREEN_COLS * SCREEN_ROWS * 2);
    if (!gfx_font || !gfx_shown || !gfx_make_shadow(SCREEN_COLS * SCREEN_ROWS * 2)) {
        if (gfx_old_mode < 0) gfx_old_mode = start_mode;
        gfx_set_mode(3);
        gfx_kind = 0; video_mode = 3; SCREEN_COLS = 80; SCREEN_ROWS = 25; font_height = 16;
        return;
    }
    gfx_no_high_chars = !gfx_load_font();
    memset(gfx_shown, 0xFF, SCREEN_COLS * SCREEN_ROWS * 2); /* so the first flush draws it all */
}

void gfx_shutdown() {
    if (gfx_kind) {
        gfx_flush();
        gfx_call(0x0200, 0, 0, 0); /* DOS prompt at the top left */
    }
    if (gfx_old_mode >= 0) {
        gfx_set_mode(gfx_old_mode);
        if (gfx_old_mode <= 3 && gfx_old_rows > 25 && gfx_has_ega()) gfx_call(0x1112, 0, 0, 0); /* 43/50 lines */
    }
}
