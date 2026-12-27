#include <pstdlib.h>
#include <pio.h>
#include <pmaths.h>

#ifdef _WIN32
	#include <windows.h>
#endif

int abs(int x) {
	if (x < 0) return x * -1;
	return x;
}

float sqrtf(float x) {
	return (float)sqrt((double)x);
}
float tanf(float x) {
	return (float)tan((double)x);
}

void ___chkstk_ms(void) {
	return;
}

// Internal
__attribute__((noreturn)) void __fortify_fail_abort(bool need_backtrace, const char* msg) {
	(void)need_backtrace;
 	fprints(s_stderr, "*** %s ***: %s terminated\n", msg, "<unknown>");
	abort();
}

__attribute__((noreturn)) void __fortify_fail(const char* msg) {
  	__fortify_fail_abort(true, msg);
}

__attribute__((noreturn)) void __stack_chk_fail(void) {
  	__fortify_fail_abort(false, "stack smashing detected");
}

__attribute__((noreturn)) void __assert_fail(const char* __assertion, const char* __file, unsigned int __line, const char* __function) {
	fprints(s_stderr, "%s:%u: %s: Assertion '%s' failed\n", __file, __line, __function, __assertion);
	abort();
}

__attribute__((noreturn)) void _assert(const char* expr, const char* file, unsigned line) {
	__assert_fail(expr, file, line, "<unknown>");
}

void* memset(void* ptr, int value, usize_t num) {
	if (!fillbuf(ptr, value, num)) return NULL;
	return ptr;
}

void* memcpy(void* dest, const void* src, usize_t n) {
	if (!copybuf(dest, src, n)) return NULL;
	return dest;
}

void* memmove(void* dest, const void* src, usize_t n) {
	if (!movebuf(dest, src, n)) return NULL;
	return dest;
}

int memcmp(const void* s1, const void* s2, usize_t n) {
	if (n < 1) return 0;
	if (!s1 || !s2) return INT_MIN;
	
	return cmpbuf(s1, s2, n);
}

#define CK_EXPORT __attribute__((visibility("default"), used))
#define CK_ALIGN 16
#define CK_PAGE 4096

typedef struct { void* base; usize_t size; } ck_hdr;
_Static_assert(sizeof(ck_hdr) == 16, "ck_hdr must be 16 bytes");
_Static_assert(sizeof(usize_t) == 8, "x86_64 only");

#define CK_HDR(p) ((ck_hdr*)(p) - 1)

static inline void* ck_finish(u8* raw, uptr_t user, usize_t size) {
    ck_hdr* h = CK_HDR((void*)user);
    h->base = raw;
    h->size = size;
    return (void*)user;
}

static void* ck_alloc(usize_t align, usize_t size) {
    if (align < CK_ALIGN) align = CK_ALIGN;
    if (align & (align - 1)) return NULL;
    if (size > USIZE_MAX - align - sizeof(ck_hdr)) return NULL;

    if (align == CK_ALIGN) {
        u8* raw = alloc(size + sizeof(ck_hdr));
        if (!raw) return NULL;

        if (((uptr_t)raw & (CK_ALIGN - 1)) == 0) return ck_finish(raw, (uptr_t)raw + sizeof(ck_hdr), size);
        dealloc(raw);
    }

    u8* raw = alloc(size + align + sizeof(ck_hdr));
    if (!raw) return NULL;

    uptr_t user = alignup((uptr_t)raw + sizeof(ck_hdr), align);
    return ck_finish(raw, user, size);
}

static inline int ck_is_fast(void* p) { return (u8*)p - (u8*)CK_HDR(p)->base == (ptr_t)sizeof(ck_hdr); }
CK_EXPORT void* malloc(usize_t size) { return ck_alloc(CK_ALIGN, size); }
CK_EXPORT void free(void* p) { if (p) dealloc(CK_HDR(p)->base); }

CK_EXPORT void* calloc(usize_t n, usize_t size) {
    if (size && n > USIZE_MAX / size) return NULL;
    usize_t total = n * size;
    void* p = ck_alloc(CK_ALIGN, total);

    if (p) fillbuf(p, 0, total);
    return p;
}

CK_EXPORT void* realloc(void* p, usize_t n) {
    if (!p) return malloc(n);
    if (n == 0) { free(p); return NULL; }

    usize_t old = CK_HDR(p)->size;

    if (ck_is_fast(p) && n <= USIZE_MAX - sizeof(ck_hdr)) {
        u8* raw = ralloc(CK_HDR(p)->base, n + sizeof(ck_hdr)); // may grow in place
        if (!raw) return NULL; // original still valid
        if (((uptr_t)raw & (CK_ALIGN - 1)) == 0) return ck_finish(raw, (uptr_t)raw + sizeof(ck_hdr), n);
		
        void* q = ck_alloc(CK_ALIGN, n);
        if (!q) { dealloc(raw); return NULL; }
        copybuf(q, raw + sizeof(ck_hdr), min(old, n));
        
		dealloc(raw);
        return q;
    }

    void* q = ck_alloc(CK_ALIGN, n);
    if (!q) return NULL;
    
	copybuf(q, p, min(old, n));
    
	free(p);
    return q;
}

CK_EXPORT void* reallocarray(void* p, usize_t n, usize_t size) {
    if (size && n > USIZE_MAX / size) return NULL;
    return realloc(p, n * size);
}

CK_EXPORT void* aligned_alloc(usize_t align, usize_t size) { return ck_alloc(align, size); }

CK_EXPORT int posix_memalign(void** out, usize_t align, usize_t size) {
    if (align < sizeof(void*) || (align & (align - 1))) return 22; // EINVAL
    
	void* p = ck_alloc(align, size);
    if (!p) return 12; // ENOMEM
    
	*out = p;
    return 0;
}

CK_EXPORT void* memalign(usize_t align, usize_t size) { return ck_alloc(align, size); }
CK_EXPORT void* valloc(usize_t size) { return ck_alloc(CK_PAGE, size); }

CK_EXPORT void* pvalloc(usize_t size) {
    if (size > USIZE_MAX - CK_PAGE) return NULL;
    return ck_alloc(CK_PAGE, alignup(size ? size : 1, CK_PAGE));
}

CK_EXPORT usize_t malloc_usable_size(void* p) { return p ? CK_HDR(p)->size : 0; }
CK_EXPORT void free_sized(void* p, usize_t size) { (void)size; free(p); }
CK_EXPORT void free_aligned_sized(void* p, usize_t a, usize_t size) { (void)a; (void)size; free(p); }
