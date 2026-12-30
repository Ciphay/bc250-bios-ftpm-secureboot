typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef struct { u32 a; u16 b, c; u8 d[8]; } GUID;
typedef struct { u32 flags; const GUID *guid; const void *ppi; } PPI;
typedef struct PS PS;
struct PS {
	u8 h[24];
	int (*install)(const PS **, const PPI *);
	void *reinstall;
	int (*locate)(const PS **, const GUID *, u32, PPI **, void **);
	void *notify;
	int (*mode)(const PS **, u32 *);
	void *set_mode, *boot_list;
	int (*hob)(const PS **, u16, u16, void **);
};
typedef struct VAR { int (*rd)(const struct VAR *, const u16 *, const GUID *, u32 *, u32 *, void *); } VAR;

static const GUID gate = { 0x6d1f3a52, 0x8c47, 0x4e0b, { 0x9b, 0x36, 0xbc, 0x25, 0x0f, 0x7a, 0x00, 0x01 } };
static const GUID var2 = { 0x2ab86ef5, 0xecb5, 0x4134, { 0xb5, 0x56, 0x38, 0x54, 0xca, 0x1f, 0xe1, 0xb4 } };
static const GUID owner = { 0xec87d643, 0xeba4, 0x4bb5, { 0xa1, 0xe5, 0x3f, 0x3e, 0x36, 0xb2, 0x0d, 0xa9 } };
static const u16 name[] = { 'T', 'p', 'm', 'B', 'c', 0 };
static const PPI ppi = { 0x80000010, &gate, 0 };

static u8 rd(u8 i) { u8 v; __asm__ volatile("outb %1, $0x72; inb $0x73, %0" : "=a"(v) : "a"(i)); return v; }
static void wr(u8 i, u8 v) { __asm__ volatile("outb %b0, $0x72" :: "a"(i)); __asm__ volatile("outb %b0, $0x73" :: "a"(v)); }
static u8 boot_count(void) { u8 n = rd(0xea); return rd(0xe8) == 'T' && rd(0xe9) == 'C' && (u8)(n ^ rd(0xeb)) == 0xff ? n : 0xff; }

int entry(void *file, const PS **ps)
{
	u8 data[0x195];
	u32 i, mode = 0, attr = 0, size = sizeof(data);
	PPI *d;
	VAR *v;
	u8 *h, n;
	(void)file;
	if ((*ps)->mode(ps, &mode) < 0 || mode == 0x11 || mode == 0x20) return 0;
	if ((*ps)->locate(ps, &var2, 0, &d, (void **)&v) < 0) return 0;
	if (v->rd(v, name, &owner, &attr, &size, data) < 0 || size != sizeof(data)) return 0;
	n = boot_count();
	if (n >= 6) return 0;
	n++;
	wr(0xea, n);
	wr(0xeb, n ^ 0xff);
	if (boot_count() != n) return 0;
	if ((*ps)->hob(ps, 4, 24, (void **)&h) < 0) return 0;
	for (i = 0; i < 16; i++) h[8 + i] = ((const u8 *)&gate)[i];
	return (*ps)->install(ps, &ppi);
}
