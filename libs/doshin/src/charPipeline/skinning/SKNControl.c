#include <charPipeline/GQRSetup.h>
#include <charPipeline/SKNControl.h>
#include <charPipeline/SKNMath.h>
#ifdef __MWERKS__
#include <dolphin/base/PPCArch.h>
// The console SDK's types.h predates the native pointer-width alias.
typedef unsigned long uaddr;
#endif
#include <dolphin/os/OSCache.h>

Ptr SKBuffers[4];
SKNAccBuffers SKAccBuffers[2];

static inline void SKNLCAccTouchData(u8 buffer, s16 *source, u16 *indices, u8 *weights, u32 count)
{
	u32 size = ((count * 3 * 2 * 2) + 31) >> 5;

	LCLoadBlocks(SKAccBuffers[buffer].source, source, size);
	size = ((count * 2) + 31) >> 5;
	LCLoadBlocks(SKAccBuffers[buffer].indices, indices, size);
	LCLoadBlocks(SKAccBuffers[buffer].weights, weights, (count + 31) >> 5);
}

static inline void SKNLC2Vecs16Norms16(ROMtx m0, ROMtx m1, u8 buffer, Ptr destination, u32 count, u8 offset, u32 size)
{
	SKN2Vecs16Norms16NoTouch(m0, m1, (u8 *)SKBuffers[buffer + 1], (s16 *)(offset + (uaddr)SKBuffers[buffer]),
	                        (s16 *)(offset + (uaddr)SKBuffers[buffer]), count);
	LCStoreBlocks(destination, SKBuffers[buffer], size);
}

static inline u32 SKNLC2TouchData(u8 buffer, void *data, u32 size)
{
	size = (size + 31) >> 5;
	LCLoadBlocks(SKBuffers[buffer], data, size);
	return size;
}

static inline void SKNLC1Vecs16Norms16(ROMtx m, Ptr destination, u32 count, u8 buffer, u8 offset, u32 size)
{
	SKN1Vecs16Norms16(m, (s16 *)(offset + (uaddr)SKBuffers[buffer]), (s16 *)(offset + (uaddr)SKBuffers[buffer]), count);
	LCStoreData(destination, SKBuffers[buffer], size);
}

static inline u32 SKNLCTouchData(u8 buffer, void *data, u32 size)
{
	LCLoadData(SKBuffers[buffer], data, size);
	return size;
}

#ifdef __MWERKS__
extern "C" {
static asm void SKNFlushByIndex(const u16 *indices, u32 count, void *base)
{
	nofralloc
	mtctr r4
	addi r3, r3, -2
loop:
	lhzu r6, 2(r3)
	add r7, r6, r6
	add r6, r7, r6
	add r6, r6, r6
	add r6, r6, r6
	dcbf r6, r5
	bdnz loop
	blr
}
}
#else
extern "C" void SKNFlushByIndex(const u16 *indices, u32 count, void *base);
#endif

// SKN files keep output offsets separate from the cached vertex data.
#define SKN_OUTPUT(offset, base) ((Ptr)((uaddr)(offset) + (uaddr)(base)))

void SKNIt(Mtx *matrices, SKNFile *file, Ptr vertices)
{
	u32 i;
	u32 size;
	u16 blocks[2];
	SKN1List *single;
	SKN2List *dual;
	SKNAccList *accumulate;

	GQRSetup7(file->quantization, 7, file->quantization, 7);

	if (file->singleCount != 0) {
		size = file->singles[0].offset + file->singles[0].count * 12;
		blocks[0] = SKNLCTouchData(0, file->singles->source, size);
		for (i = 0; i < ((u32)file->singleCount - 1); i++) {
			size = file->singles[i + 1].offset + file->singles[i + 1].count * 12;
			blocks[((i + 1) & 1)] = SKNLCTouchData(((i + 1) & 1) * 2, file->singles[i + 1].source, size);
			single = &file->singles[i];
			PSMTXReorder(matrices[single->bone], single->matrix);
			LCQueueWait(1);
			SKNLC1Vecs16Norms16(single->matrix, SKN_OUTPUT(single->destination, vertices),
			                  single->count, (i & 1) * 2, single->offset, blocks[i & 1]);
		}
		single = &file->singles[i];
		PSMTXReorder(matrices[single->bone], single->matrix);
		SKNLC1Vecs16Norms16(single->matrix, SKN_OUTPUT(single->destination, vertices),
		                  single->count, (i & 1) * 2, single->offset, blocks[i & 1]);
	}

	if (file->doubleCount > 0) {
		size = file->doubles[0].offset + file->doubles[0].count * 12;
		blocks[0] = SKNLC2TouchData(0, file->doubles[0].source, size);
		SKNLC2TouchData(1, file->doubles[0].weights, file->doubles[0].count * 2);
		for (i = 0; i < ((u32)file->doubleCount - 1); i++) {
			dual = &file->doubles[i];
			size = file->doubles[i + 1].offset + file->doubles[i + 1].count * 12;
			blocks[(i + 1) % 2] = SKNLC2TouchData((u8)(((i + 1) % 2) * 2), file->doubles[i + 1].source, size);
			SKNLC2TouchData((u8)(((i + 1) % 2) * 2) + 1, file->doubles[i + 1].weights, file->doubles[i + 1].count * 2);
			PSMTXReorder(matrices[dual->bones[0]], dual->matrix[0]);
			PSMTXReorder(matrices[dual->bones[1]], dual->matrix[1]);
			LCQueueWait(2);
			SKNLC2Vecs16Norms16(dual->matrix[0], dual->matrix[1], (i & 1) * 2,
			                  SKN_OUTPUT(dual->destination, vertices), dual->count, dual->offset, blocks[i & 1]);
		}
		dual = &file->doubles[i];
		PSMTXReorder(matrices[dual->bones[0]], dual->matrix[0]);
		PSMTXReorder(matrices[dual->bones[1]], dual->matrix[1]);
		LCQueueWait(0);
		SKNLC2Vecs16Norms16(dual->matrix[0], dual->matrix[1], (i & 1) * 2,
		                  SKN_OUTPUT(dual->destination, vertices), dual->count, dual->offset, blocks[i & 1]);
	}

	if (file->accumulateCount > 0) {
		if (file->clearSize) {
			SKNBzero32B(SKN_OUTPUT(file->clearBase, vertices), ((file->clearSize + 31) << 5) >> 5U);
		}
		SKNLCAccTouchData(0, (s16 *)file->accumulates[0].source, file->accumulates[0].indices, file->accumulates[0].weights,
		                  file->accumulates[0].count);
		LCQueueWait(0);
		for (i = 0; i < ((u32)file->accumulateCount - 1); i++) {
			SKNLCAccTouchData((u8)((i + 1) % 2), (s16 *)file->accumulates[i + 1].source, file->accumulates[i + 1].indices,
			                  file->accumulates[i + 1].weights, file->accumulates[i + 1].count);
			accumulate = &file->accumulates[i];
			PSMTXReorder(matrices[accumulate->bone], accumulate->matrix);
			LCQueueWait(3);
			SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, SKAccBuffers[(u8)(i % 2)].source,
			                       (s16 *)SKN_OUTPUT(accumulate->destination, vertices), SKAccBuffers[(u8)(i % 2)].indices,
			                       SKAccBuffers[(u8)(i % 2)].weights);
		}
		accumulate = &file->accumulates[i];
		PSMTXReorder(matrices[accumulate->bone], accumulate->matrix);
		LCQueueWait(0);
		SKNAccVecs16Norms16Iu16(accumulate->matrix, accumulate->count, SKAccBuffers[(u8)(i % 2)].source,
		                       (s16 *)SKN_OUTPUT(accumulate->destination, vertices), SKAccBuffers[(u8)(i % 2)].indices,
		                       SKAccBuffers[(u8)(i % 2)].weights);
		DCStoreRange(SKN_OUTPUT(file->clearBase, vertices), (file->clearSize + 31) << 5 >> 5);
		if (file->flushCount) {
			SKNFlushByIndex(file->flushIndices, file->flushCount, SKN_OUTPUT(file->accumulates[0].destination, vertices));
		}
	}
}

#ifdef __MWERKS__
void SKNInit(void)
{
	u32 i;
	Ptr base;

	if ((PPCMfhid2() & 0x10000000) == 0) {
		DCInvalidateRange((Ptr)0xE0000000, 16384);
		LCEnable();
	}
	base = (Ptr)0xE0000000;
	for (i = 0; i < 4; ++i) {
		SKBuffers[i] = base;
		base += 4096;
	}
	base = (Ptr)0xE0000000;
	for (i = 0; i < 2; ++i) {
		SKAccBuffers[i].source = (s16 *)base;
		SKAccBuffers[i].indices = (u16 *)(base + 4096);
		SKAccBuffers[i].weights = (u8 *)(base + 6144);
		base += 8192;
	}
	GQRSetup6(8, 4, 8, 4);
}

asm void SKNBzero32B(void *data, u32 size)
{
	nofralloc
	li r0, 0
	srwi r4, r4, 5
	mtctr r4
loop:
	dcbz 0, r3
	addi r3, r3, 32
	bdnz loop
	blr
}
#endif
