// Android JPEG memory backend. Keep the legacy libjpeg API in C linkage while
// routing allocations through the game's memory manager.
#include "RwStuff/MemoryMgr.h"

extern "C" {
#include "jinclude.h"
#include "jpeglib.h"
#include "jmemsys.h"

GLOBAL(void *)
jpeg_get_small(j_common_ptr, size_t size) {
    return CMemoryMgr::Malloc(size, 0);
}

GLOBAL(void)
jpeg_free_small(j_common_ptr, void *object, size_t) {
    CMemoryMgr::Free(object);
}

GLOBAL(void FAR *)
jpeg_get_large(j_common_ptr, size_t size) {
    return (void FAR *)CMemoryMgr::Malloc(size, 0);
}

GLOBAL(void)
jpeg_free_large(j_common_ptr, void FAR *object, size_t) {
    CMemoryMgr::Free(object);
}

GLOBAL(long)
jpeg_mem_available(j_common_ptr, long, long max_bytes_needed, long) {
    return max_bytes_needed;
}

GLOBAL(void)
jpeg_open_backing_store(j_common_ptr cinfo, backing_store_ptr, long) {
    ERREXIT(cinfo, JERR_NO_BACKING_STORE);
}

GLOBAL(long)
jpeg_mem_init(j_common_ptr) {
    return 0;
}

GLOBAL(void)
jpeg_mem_term(j_common_ptr) {
}
}
