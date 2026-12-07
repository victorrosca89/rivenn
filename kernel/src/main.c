#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>
#include "font.h"

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST, .revision = 0
};

#define COL_BG 0x101820u
#define COL_FG 0xd7e2eau
#define COL_DIM 0x78909cu
#define COL_ACC 0x35d0bau
#define COL_WARN 0xffc857u
#define COL_RED 0xff6b6bu
#define COL_PURPLE 0xb69cffu
#define COL_BLUE 0x78a9ffu
#define COL_GREEN 0x8bd49cu
#define MAX_COLS 120
#define MAX_ROWS 42
#define LINE_MAX 160
#define FILES_MAX 16
#define FILE_SIZE 4096
#define EDIT_SIZE 4096

static volatile uint32_t *fb;
static uint32_t fb_w, fb_h, fb_pitch;
static uint32_t cursor_x, cursor_y;
static uint32_t cols, rows;
static char screen_lines[MAX_ROWS][MAX_COLS + 1];
static uint32_t screen_colors[MAX_ROWS];
static char current_user[32] = "admin";
static char input_line[LINE_MAX];
static size_t input_len;
static char edit_buffer[EDIT_SIZE];
static size_t edit_len;
static char edit_name[64];
static bool editing;
static bool ctrl_down;
static bool shift_down;

typedef struct { char name[64]; char data[FILE_SIZE]; bool used; } ram_file;
static ram_file files[FILES_MAX];

static void pixel(uint32_t x, uint32_t y, uint32_t c) {
    if (!fb || x >= fb_w || y >= fb_h) return;
    volatile uint32_t *p = (volatile uint32_t *)((uintptr_t)fb + (uintptr_t)y * fb_pitch + (uintptr_t)x * 4);
    *p = c;
}
static void rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c) {
    for (uint32_t yy = y; yy < y + h && yy < fb_h; yy++)
        for (uint32_t xx = x; xx < x + w && xx < fb_w; xx++) pixel(xx, yy, c);
}
static void glyph(int x, int y, unsigned char ch, uint32_t fg, uint32_t bg) {
    if (ch < 32 || ch > 127) ch = '?';
    const uint8_t *g = riven_font[ch - 32];
    for (int yy = 0; yy < 16; yy++)
        for (int xx = 0; xx < 8; xx++)
            pixel((uint32_t)(x + xx), (uint32_t)(y + yy), (g[yy] & (1u << (7 - xx))) ? fg : bg);
}
static void text_at(int x, int y, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) { glyph(x, y, (unsigned char)*s++, fg, bg); x += 8; }
}
static size_t text_len(const char *s) { size_t n=0; while (s[n]) n++; return n; }
static void draw_screen(void) {
    rect(0, 0, fb_w, fb_h, COL_BG);
    rect(0, 0, fb_w, 28, 0x182631u);
    text_at(12, 6, "RIVEN OS", COL_ACC, 0x182631u);
    text_at(92, 6, "/ TEXT SERVER EDITION", COL_FG, 0x182631u);
    text_at((int)fb_w - 184, 6, "x86_64 | BIOS/UEFI", COL_PURPLE, 0x182631u);
    rect(0, fb_h - 22, fb_w, 22, 0x182631u);
    text_at(12, (int)fb_h - 17, "RIVEN KERNEL  |  EXPERIMENTAL BUILD  |  RAM FS", COL_DIM, 0x182631u);
    if (editing) {
        int x = 12, y = 38;
        text_at(x, y, "-- EDITOR: Ctrl+S saves to RAM | Esc exits --", COL_WARN, COL_BG);
        y += 20;
        for (size_t i = 0; i < edit_len && y < (int)fb_h - 52; i++) {
            char ch = edit_buffer[i];
            if (ch == '\n') { x = 12; y += 18; }
            else { glyph(x, y, (unsigned char)ch, COL_FG, COL_BG); x += 8; if (x > (int)fb_w - 12) { x = 12; y += 18; } }
        }
    } else {
        for (uint32_t y = 0; y < rows && y < MAX_ROWS; y++)
            text_at(12, 38 + (int)y * 18, screen_lines[y], screen_colors[y], COL_BG);
        text_at(12, (int)fb_h - 43, "Riven@", COL_ACC, COL_BG);
        text_at(60, (int)fb_h - 43, current_user, COL_PURPLE, COL_BG);
        int prompt_x = 60 + (int)text_len(current_user) * 8;
        text_at(prompt_x, (int)fb_h - 43, " -$_ ", COL_ACC, COL_BG);
        text_at(prompt_x + 40, (int)fb_h - 43, input_line, COL_FG, COL_BG);
    }
}
static void redraw(void) { draw_screen(); }
static void clear_lines(void) {
    for (int y=0; y<MAX_ROWS; y++) {
        for (int x=0; x<=MAX_COLS; x++) screen_lines[y][x]=0;
        screen_colors[y]=COL_FG;
    }
    cursor_y = 0;
}
static void scroll_lines(void) {
    for (int y=1; y<MAX_ROWS; y++) {
        for (int x=0; x<=MAX_COLS; x++) screen_lines[y-1][x]=screen_lines[y][x];
        screen_colors[y-1]=screen_colors[y];
    }
    for (int x=0; x<=MAX_COLS; x++) screen_lines[MAX_ROWS-1][x]=0;
    screen_colors[MAX_ROWS-1]=COL_FG;
    cursor_y = MAX_ROWS-1;
}
static void put_line_color(const char *s, uint32_t color) {
    if (cursor_y >= MAX_ROWS) scroll_lines();
    size_t n=0; while (s[n] && n<MAX_COLS) { screen_lines[cursor_y][n]=s[n]; n++; }
    screen_lines[cursor_y][n]=0; screen_colors[cursor_y]=color; cursor_y++;
    redraw();
}
static void put_line(const char *s) { put_line_color(s, COL_FG); }
static void prompt(void) {
    put_line("");
    put_line("RIVEN> ");
    redraw();
}
static void append_char(char *b, size_t *n, size_t max, char c) {
    if (*n + 1 < max) { b[*n]=c; (*n)++; b[*n]=0; }
}
static int str_eq(const char *a, const char *b) {
    while (*a && *b && *a==*b) { a++; b++; }
    return *a==0 && *b==0;
}
static int starts(const char *s, const char *p) {
    while (*p) { if (*s++ != *p++) return 0; }
    return 1;
}
static void copystr(char *d, const char *s, size_t max) {
    size_t i=0; if (max==0) return;
    while (s[i] && i+1<max) { d[i]=s[i]; i++; } d[i]=0;
}
static ram_file *find_file(const char *name, bool create) {
    for (int i=0;i<FILES_MAX;i++) if (files[i].used && str_eq(files[i].name,name)) return &files[i];
    if (create) for (int i=0;i<FILES_MAX;i++) if (!files[i].used) {
        files[i].used=true; copystr(files[i].name,name,sizeof(files[i].name)); files[i].data[0]=0; return &files[i];
    }
    return NULL;
}
static void help(void) {
    put_line("COMMANDS");
    put_line("  help                 show commands");
    put_line("  about | ver          system information");
    put_line("  clear                clear console");
    put_line("  ls                   list RAM files");
    put_line("  touch NAME           create an empty RAM file");
    put_line("  whoami               show current user");
    put_line("  cat NAME.riv         print a file");
    put_line("  edit NAME.riv        open built-in editor");
    put_line("  run NAME.riv         execute a .riv program");
    put_line("  compile FILE.pas     bootstrap literal-writeln compiler");
    put_line("  reboot | halt        machine control");
    put_line("  install.riv --true   safe installer preview only");
    put_line("NOTE: files are RAM-only in this prototype.");
}
static void execute_riv(const char *name) {
    ram_file *f=find_file(name,false);
    if (!f) { put_line("ERR: file not found in RAM."); return; }
    put_line("[RIVEN runtime] executing application...");
    char line[LINE_MAX]; size_t n=0;
    for (size_t i=0; f->data[i] && i<FILE_SIZE; i++) {
        char c=f->data[i];
        if (c=='\n' || c=='\r') {
            line[n]=0;
            if (line[0] && line[0]!='#') {
                if (starts(line,"print ")) put_line(line+6);
                else if (str_eq(line,"clear")) { clear_lines(); redraw(); }
                else if (str_eq(line,"help")) help();
                else if (str_eq(line,"version")) put_line("RIVEN OS runtime 0.4.0-dev");
                else if (str_eq(line,"halt")) { put_line("Application requested halt."); }
                else put_line("RIV ERR: unknown statement");
            }
            n=0; line[0]=0;
        } else append_char(line,&n,sizeof(line),c);
    }
    if (n) { line[n]=0; if (starts(line,"print ")) put_line(line+6); }
    put_line("[RIVEN runtime] application finished.");
}
static void command(const char *s) {
    if (!s[0]) return;
    if (str_eq(s,"help")) help();
    else if (str_eq(s,"about")) {
        put_line_color("RIVEN OS / TEXT SERVER EDITION", COL_ACC);
        put_line("Experimental x86_64 kernel using Limine.");
        put_line("Legacy BIOS + UEFI boot target; framebuffer text console.");
        put_line("Storage: volatile RAM files only.");
    } else if (str_eq(s,"ver")) put_line("RIVEN OS 0.4.0-dev");
    else if (str_eq(s,"clear")) { clear_lines(); redraw(); }
    else if (str_eq(s,"ls")) {
        int found=0; for (int i=0;i<FILES_MAX;i++) if (files[i].used) { put_line_color(files[i].name, COL_BLUE); found=1; }
        if (!found) put_line("(no files in RAM)");
    } else if (starts(s,"touch ")) {
        const char *name=s+6;
        if (!*name) put_line("Usage: touch NAME");
        else if (find_file(name,true)) put_line_color("[ok] file created in RAM", COL_GREEN);
        else put_line_color("[error] RAM file table full", COL_RED);
    } else if (str_eq(s,"whoami")) {
        put_line_color(current_user, COL_PURPLE);
    } else if (str_eq(s,"install.riv --true")) {
        put_line_color("RIVEN INSTALLER: SAFE PREVIEW", COL_WARN);
        put_line("No disks will be modified by this prototype.");
        put_line("Disk discovery, partitioning and installation are not implemented.");
    } else if (starts(s,"compile ")) {
        const char *src_name=s+8;
        ram_file *src=find_file(src_name,false);
        if (!src) { put_line_color("PASCAL: source file not found in RAM", COL_RED); return; }
        size_t name_len=text_len(src_name);
        if (name_len<5 || src_name[name_len-4]!='.' || src_name[name_len-3]!='p' || src_name[name_len-2]!='a' || src_name[name_len-1]!='s') {
            put_line("Usage: compile FILE.pas"); return;
        }
        char out_name[64]; copystr(out_name,src_name,sizeof(out_name));
        out_name[name_len-3]='r'; out_name[name_len-2]='i'; out_name[name_len-1]='v';
        ram_file *dst=find_file(out_name,true);
        if (!dst) { put_line_color("PASCAL: RAM file table full", COL_RED); return; }
        dst->data[0]=0; size_t out_len=0; bool failed=false;
        char pas_line[LINE_MAX]; size_t pas_len=0;
        for (size_t i=0; src->data[i] && i<FILE_SIZE; i++) {
            char ch=src->data[i];
            if (ch!='\n' && ch!='\r') { append_char(pas_line,&pas_len,sizeof(pas_line),ch); continue; }
            pas_line[pas_len]=0;
            char *q=pas_line; while (*q==' ' || *q=='\t') q++;
            if (!*q || starts(q,"program ") || str_eq(q,"begin") || str_eq(q,"end.")) { pas_len=0; continue; }
            if (starts(q,"writeln(")) {
                q+=8; if (*q!='\'' && *q!='"') { failed=true; break; }
                char quote=*q++; size_t start=out_len;
                while (*q && *q!=quote && out_len+8<FILE_SIZE) dst->data[out_len++]=*q++;
                if (*q!=quote) { failed=true; break; }
                q++; while (*q==' ' || *q=='\t') q++; if (*q==';') q++;
                while (*q==' ' || *q=='\t') q++;
                if (*q) { failed=true; break; }
                (void)start; dst->data[out_len++]='\n'; dst->data[out_len]=0;
                /* Prefix each literal line with the RIV print instruction. */
                for (size_t j=out_len; j>start; j--) dst->data[j+6]=dst->data[j-1];
                dst->data[start]='p'; dst->data[start+1]='r'; dst->data[start+2]='i'; dst->data[start+3]='n'; dst->data[start+4]='t'; dst->data[start+5]=' '; out_len+=6; dst->data[out_len]=0;
            } else { failed=true; break; }
            pas_len=0;
        }
        if (pas_len && !failed) {
            pas_line[pas_len]=0; char *q=pas_line; while (*q==' ' || *q=='\t') q++;
            if (*q && !str_eq(q,"end.")) failed=true;
        }
        if (failed) { dst->data[0]=0; put_line_color("PASCAL: unsupported syntax; only literal writeln is supported", COL_RED); }
        else put_line_color("PASCAL: bootstrap translation complete (not native machine code)", COL_GREEN);
    } else if (starts(s,"cat ")) {
        ram_file *f=find_file(s+4,false);
        if (!f) put_line("ERR: file not found.");
        else put_line(f->data);
    } else if (starts(s,"edit ")) {
        const char *name=s+5;
        if (!*name) { put_line("Usage: edit NAME.riv"); return; }
        ram_file *f=find_file(name,true);
        if (!f) { put_line("ERR: RAM file table full."); return; }
        copystr(edit_name,name,sizeof(edit_name)); copystr(edit_buffer,f->data,sizeof(edit_buffer));
        edit_len=0; while(edit_buffer[edit_len] && edit_len+1<EDIT_SIZE) edit_len++;
        editing=true; put_line("-- RIVEN EDITOR -- type text; Enter=new line; Ctrl+S=save; Esc=exit");
        put_line(edit_buffer);
    } else if (starts(s,"run ")) execute_riv(s+4);
    else if (str_eq(s,"reboot")) {
        put_line("Rebooting...");
        for (volatile int i=0;i<1000000;i++) __asm__ volatile("pause");
        __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));
    } else if (str_eq(s,"halt")) { put_line("System halted."); for (;;) __asm__ volatile("cli; hlt"); }
    else put_line("Unknown command. Type 'help'.");
}
static const char *keymap[128] = {
    [0x02]="1",[0x03]="2",[0x04]="3",[0x05]="4",[0x06]="5",[0x07]="6",[0x08]="7",[0x09]="8",[0x0A]="9",[0x0B]="0",
    [0x0C]="-",[0x0D]="=",[0x0E]="\b",[0x0F]="\t",[0x10]="q",[0x11]="w",[0x12]="e",[0x13]="r",[0x14]="t",[0x15]="y",[0x16]="u",[0x17]="i",[0x18]="o",[0x19]="p",
    [0x1A]="[",[0x1B]="]",[0x1C]="\n",[0x1E]="a",[0x1F]="s",[0x20]="d",[0x21]="f",[0x22]="g",[0x23]="h",[0x24]="j",[0x25]="k",[0x26]="l",
    [0x27]=";",[0x28]="'",[0x29]="`",[0x2B]="\\",[0x2C]="z",[0x2D]="x",[0x2E]="c",[0x2F]="v",[0x30]="b",[0x31]="n",[0x32]="m",[0x33]=",",[0x34]=".",[0x35]="/",[0x39]=" "
};
static uint8_t inb(uint16_t port) { uint8_t v; __asm__ volatile("inb %1, %0":"=a"(v):"Nd"(port)); return v; }
static int key_ready(void) { return (inb(0x64) & 1) != 0; }
static void keyboard_poll(void) {
    if (!key_ready()) return;
    uint8_t sc=inb(0x60);
    if (sc==0x2A || sc==0x36) { shift_down=true; return; }
    if (sc==0xAA || sc==0xB6) { shift_down=false; return; }
    if (sc==0x1D) { ctrl_down=true; return; }
    if (sc==0x9D) { ctrl_down=false; return; }
    if (sc & 0x80) return;
    if (editing) {
        if (ctrl_down && sc==0x1F) {
            ram_file *f=find_file(edit_name,true);
            if (f) { copystr(f->data,edit_buffer,sizeof(f->data)); put_line("[saved in RAM]"); }
            return;
        }
        if (sc==0x01) { editing=false; put_line("Returned to RIVEN shell."); return; }
        const char *k= sc<128 ? keymap[sc] : NULL;
        if (!k) return;
        if (*k=='\b') { if (edit_len) edit_buffer[--edit_len]=0; }
        else if (*k=='\n') append_char(edit_buffer,&edit_len,sizeof(edit_buffer),'\n');
        else if (*k=='\t') append_char(edit_buffer,&edit_len,sizeof(edit_buffer),' ');
        else { char ch=*k; if (shift_down && ch>='a' && ch<='z') ch=(char)(ch-'a'+'A'); append_char(edit_buffer,&edit_len,sizeof(edit_buffer),ch); }
        redraw();
        return;
    }
    const char *k= sc<128 ? keymap[sc] : NULL;
    if (!k) return;
    if (*k=='\b') { if (input_len) input_line[--input_len]=0; }
    else if (*k=='\n') {
        put_line(input_line);
        command(input_line);
        input_len=0; input_line[0]=0;
    } else if (*k!='\t') { char ch=*k; if (shift_down && ch>='a' && ch<='z') ch=(char)(ch-'a'+'A'); append_char(input_line,&input_len,sizeof(input_line),ch); }
    redraw();
}


void _start(void) {
    if (fb_request.response && fb_request.response->framebuffer_count) {
        struct limine_framebuffer *f=fb_request.response->framebuffers[0];
        if (f->bpp == 32 && f->memory_model == 1) {
            fb=(volatile uint32_t *)f->address; fb_w=(uint32_t)f->width; fb_h=(uint32_t)f->height;
            fb_pitch=(uint32_t)f->pitch; cols=fb_w/8; rows=(fb_h>60 ? (fb_h-60)/18 : 1);
            if (cols>MAX_COLS) cols=MAX_COLS;
            if (rows>MAX_ROWS) rows=MAX_ROWS;
        }
    }
    clear_lines(); redraw();
    put_line_color("============================================================", COL_DIM);
    put_line_color("                    RIVEN OS", COL_ACC);
    put_line_color("               TEXT SERVER EDITION", COL_PURPLE);
    put_line_color("============================================================", COL_DIM);
    put_line("System: RIVEN OS  |  Architecture: x86_64");
    put_line("Boot: Legacy BIOS / UEFI (Limine)");
    put_line("Input: PS/2 polling  |  Storage: volatile RAM");
    put_line_color("Status: EXPERIMENTAL", COL_WARN);
    put_line("Type 'help' to list commands.");
    input_len=0; input_line[0]=0;
    for (;;) { keyboard_poll(); __asm__ volatile("pause"); }
}
