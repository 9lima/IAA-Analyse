// #include <assert.h>
// #include <limits.h>
// #include <stdlib.h>
// #include <string.h>
// #include <stdio.h>

// #ifdef _OPENMP
// #include <omp.h>
// #endif

// #include "radix_sort_cpu.hpp"

// #define RSHIFT CHAR_BIT                                      /* number of bits per sort step */
// #define RADIX (1 << RSHIFT)                                  /* number of buckets */
// #define NSCRATCH (2 * RADIX)                                 /* number of scratch blocks */
// #define BLOCKSIZE 512                                        /* elements per block */
// #define NPERM(srt) ((srt)->n_scratch + (srt)->n / BLOCKSIZE) /* number of blocks in total */

// struct block
// {
//     uint32pair *start, *end;
// };

// struct partial
// {
//     size_t index;  /* block index */
//     size_t length; /* number of items in the partial block */
// };


// /*
//  * Per-thread structure.  Unused and uninitialised outside of sorter_step().
//  */
// struct thread {
// 	size_t		 i_start;	/* first block to be processed by this thread */
// 	size_t		 i_partial;	/* first partial bucket in the input */
// 	size_t		 fill;		/* end of allocated blocks */
// 	struct block	 buckets[RADIX]; /* buckets (output) */
// 	unsigned	 counts[RADIX];	/* number of blocks per output bucket */
// };


// /*
//  * The sorter structure represents the state of the sorting process.
//  * Between sorting iterations, the following invariants hold:
//  *
//  *  - n holds the number of pairs in pairs.
//  *  - perm[0] to perm[NSCRATCH - 1] and perm[fill] to perm[NPERM(N)]
//  *    refer to unallocated blocks
//  *  - perm[NSCRATCH] to perm[fill - 1] refer to allocated blocks
//  *    in the of the current sorting progress.
//  *  - counts[b] holds the number of allocated blocks of bucket[b] for each b
//  *  - For each bucket b, there may be one partial allocated block.  If such
//  *    a block exists, counts[b].start points to the first free element in the
//  *    block and counts[b].end to the end of the block.  Otherwise both are
//  *    null pointers.
//  *  - perm and perm2 as well as buckets and buckets2 point to distinct arrays
//  *    of the same length that can be swapped by the sorting step.
//  */
// struct sorter {
// 	uint32pair	 *pairs;	/* input array */
// 	size_t		  n;		/* number of input elements */
// 	int		  n_thread;	/* number of threads in use */
// 	size_t		  n_scratch;	/* number of scratch blocks */
// 	size_t		  n_partial;	/* number of partial blocks */
// 	size_t		  fill;		/* number of allocated blocks in perm */
// 	unsigned int	 *perm;		/* block permutation */
// 	unsigned int	 *perm2;	/* block permutation (auxillary) */
// 	unsigned char	 *assignments;	/* assignments of logical blocks to buckets */
// 	struct partial	 *partials;	/* partial blocks (input) */
// 	struct thread	 *threads;	/* per-thread structures */
// 	uint32pair	(*scratch)[BLOCKSIZE];
// };



// /*
//  * Retrieve the start address at index i from srt.
//  */
// static inline uint32pair *
// blockat(struct sorter *srt, size_t i)
// {
// 	return (i < srt->n_scratch ? srt->scratch[i] : srt->pairs + (i - srt->n_scratch) * BLOCKSIZE);
// }

// /*
//  * Get the bucket a given uint32pair belongs into according to shift.
//  */
// static inline unsigned
// bucketof(uint32pair p, int shift)
// {
// 	return ((unsigned)(p[0] >> shift & RADIX - 1));
// }