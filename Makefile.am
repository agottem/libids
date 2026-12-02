AM_CFLAGS = -std=c23                    \
            -I$(top_srcdir)/include     \
            -DNDEBUG                    \
            -O2                         \
            -g                          \
            -Wall                       \
            -Wextra                     \
            -pedantic                   \
            -Wconversion                \
            -Wsign-conversion           \
            -Wshadow                    \
            -Wundef                     \
            -Wformat=2                  \
            -Wstrict-prototypes         \
            -Wmissing-prototypes        \
            -Wimplicit-fallthrough      \
            -Wnull-dereference          \
            -Wconditional-uninitialized \
            -Wunreachable-code          \
            -Wno-unused-parameter

lib_LTLIBRARIES = libids.la

libids_la_SOURCES = source/alg.c        \
                    source/arr.c        \
                    source/clist.c      \
                    source/hash.c       \
                    source/heap.c       \
                    source/mpmr_ring.c  \
                    source/mpsc_ring.c  \
                    source/mpsc_stack.c \
                    source/rbtree.c     \
                    source/ring.c       \
                    source/slist.c      \
                    source/spmc_ring.c  \
                    source/spmr_ring.c  \
                    source/spsc_ring.c

libids_la_LDFLAGS = -static

libidsdir = $(includedir)/ids

libids_HEADERS = include/ids/alg.h            \
                 include/ids/alg_inl.h        \
                 include/ids/arith.h          \
                 include/ids/arr.h            \
                 include/ids/arr_inl.h        \
                 include/ids/clist.h          \
                 include/ids/clist_inl.h      \
                 include/ids/cont_of.h        \
		 include/ids/err.h            \
                 include/ids/hash.h           \
                 include/ids/hash_inl.h       \
                 include/ids/heap.h           \
                 include/ids/heap_inl.h       \
                 include/ids/mpmr_ring.h      \
                 include/ids/mpmr_ring_inl.h  \
                 include/ids/mpsc_ring.h      \
                 include/ids/mpsc_ring_inl.h  \
                 include/ids/mpsc_stack.h     \
                 include/ids/mpsc_stack_inl.h \
                 include/ids/rbtree.h         \
                 include/ids/rbtree_inl.h     \
                 include/ids/ring.h           \
                 include/ids/ring_inl.h       \
                 include/ids/slist.h          \
                 include/ids/slist_inl.h      \
                 include/ids/spmc_ring.h      \
                 include/ids/spmc_ring_inl.h  \
                 include/ids/spmr_ring.h      \
                 include/ids/spmr_ring_inl.h  \
                 include/ids/spsc_ring.h      \
                 include/ids/spsc_ring_inl.h  \
                 include/ids/sys.h

TESTS = tests/test_alg        \
        tests/test_arr        \
        tests/test_clist      \
        tests/test_hash       \
        tests/test_heap       \
        tests/test_mpmr_ring  \
        tests/test_mpsc_ring  \
        tests/test_mpsc_stack \
        tests/test_rbtree     \
        tests/test_ring       \
        tests/test_slist      \
        tests/test_spmc_ring  \
        tests/test_spmr_ring  \
        tests/test_spsc_ring

check_PROGRAMS = $(TESTS)

tests_test_alg_SOURCES        = tests/test_alg.c
tests_test_arr_SOURCES        = tests/test_arr.c
tests_test_clist_SOURCES      = tests/test_clist.c
tests_test_hash_SOURCES       = tests/test_hash.c
tests_test_heap_SOURCES       = tests/test_heap.c
tests_test_mpmr_ring_SOURCES  = tests/test_mpmr_ring.c
tests_test_mpsc_ring_SOURCES  = tests/test_mpsc_ring.c
tests_test_mpsc_stack_SOURCES = tests/test_mpsc_stack.c
tests_test_rbtree_SOURCES     = tests/test_rbtree.c
tests_test_ring_SOURCES       = tests/test_ring.c
tests_test_slist_SOURCES      = tests/test_slist.c
tests_test_spmc_ring_SOURCES  = tests/test_spmc_ring.c
tests_test_spmr_ring_SOURCES  = tests/test_spmr_ring.c
tests_test_spsc_ring_SOURCES  = tests/test_spsc_ring.c

LDADD = libids.la
