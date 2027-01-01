#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/axfx.h"

static f32 rsmpTab12khz[512] = {
    0.09750366f, 0.8022156f, 0.10159302f, -0.0009765625f,
    0.09350586f, 0.8020325f, 0.10580444f, -0.0010375977f,
    0.08959961f, 0.8016968f, 0.11010742f, -0.001159668f,
    0.08578491f, 0.801178f, 0.114471436f, -0.0012817383f,
    0.08203125f, 0.8004761f, 0.118927f, -0.0014038086f,
    0.07836914f, 0.7996216f, 0.12347412f, -0.0015258789f,
    0.074798584f, 0.7986145f, 0.12814331f, -0.0016479492f,
    0.0713501f, 0.7974243f, 0.13287354f, -0.0017700195f,
    0.06796265f, 0.796051f, 0.13769531f, -0.0019226074f,
    0.064697266f, 0.79452515f, 0.14260864f, -0.0020446777f,
    0.06149292f, 0.7928467f, 0.14761353f, -0.0021972656f,
    0.05834961f, 0.7909851f, 0.15270996f, -0.002319336f,
    0.05532837f, 0.7889404f, 0.15789795f, -0.0024719238f,
    0.052368164f, 0.78674316f, 0.16317749f, -0.0026550293f,
    0.04949951f, 0.7844238f, 0.16851807f, -0.0028076172f,
    0.046722412f, 0.78189087f, 0.17398071f, -0.0029907227f,
    0.044006348f, 0.7792053f, 0.1795044f, -0.0031433105f,
    0.041412354f, 0.7763672f, 0.18511963f, -0.003326416f,
    0.038879395f, 0.77337646f, 0.19082642f, -0.0035095215f,
    0.03640747f, 0.77023315f, 0.19659424f, -0.003692627f,
    0.0340271f, 0.76693726f, 0.20248413f, -0.0038757324f,
    0.03173828f, 0.76348877f, 0.20843506f, -0.004058838f,
    0.029510498f, 0.7598572f, 0.21444702f, -0.004272461f,
    0.027374268f, 0.7561035f, 0.22055054f, -0.0044555664f,
    0.025299072f, 0.75219727f, 0.2267456f, -0.0046691895f,
    0.02331543f, 0.74816895f, 0.23300171f, -0.004852295f,
    0.021392822f, 0.74398804f, 0.23931885f, -0.005065918f,
    0.019561768f, 0.73965454f, 0.24572754f, -0.0053100586f,
    0.017791748f, 0.735199f, 0.25219727f, -0.0055236816f,
    0.016052246f, 0.7305908f, 0.25872803f, -0.005706787f,
    0.014404297f, 0.7258606f, 0.26535034f, -0.00592041f,
    0.012817383f, 0.7210083f, 0.2720337f, -0.006164551f,
    0.0113220215f, 0.7160034f, 0.27877808f, -0.006378174f,
    0.009887695f, 0.710907f, 0.2855835f, -0.0065612793f,
    0.008514404f, 0.70565796f, 0.29244995f, -0.0067749023f,
    0.0072021484f, 0.7003174f, 0.29934692f, -0.007019043f,
    0.00592041f, 0.69485474f, 0.30633545f, -0.007232666f,
    0.004699707f, 0.68927f, 0.313385f, -0.0074157715f,
    0.0035705566f, 0.68356323f, 0.3204651f, -0.0076293945f,
    0.0024719238f, 0.6777344f, 0.3276062f, -0.007873535f,
    0.0014343262f, 0.6718445f, 0.33477783f, -0.008087158f,
    0.00045776367f, 0.6658325f, 0.34197998f, -0.008270264f,
    -0.00048828125f, 0.659729f, 0.34924316f, -0.008453369f,
    -0.0013427734f, 0.65353394f, 0.35656738f, -0.008636475f,
    -0.002166748f, 0.6472168f, 0.3638916f, -0.008850098f,
    -0.002960205f, 0.6408386f, 0.37127686f, -0.009033203f,
    -0.003692627f, 0.6343384f, 0.37869263f, -0.009216309f,
    -0.0043640137f, 0.6277771f, 0.38613892f, -0.009338379f,
    -0.0049743652f, 0.6211548f, 0.39361572f, -0.009490967f,
    -0.005584717f, 0.6144409f, 0.40109253f, -0.009643555f,
    -0.006134033f, 0.6076355f, 0.40859985f, -0.009796143f,
    -0.006652832f, 0.60076904f, 0.41610718f, -0.009918213f,
    -0.0071411133f, 0.59384155f, 0.42364502f, -0.010009766f,
    -0.0075683594f, 0.586853f, 0.43121338f, -0.010131836f,
    -0.007965088f, 0.57977295f, 0.43875122f, -0.010223389f,
    -0.008331299f, 0.57266235f, 0.44631958f, -0.010284424f,
    -0.008666992f, 0.56552124f, 0.45388794f, -0.010345459f,
    -0.008972168f, 0.5583191f, 0.4614563f, -0.010406494f,
    -0.009216309f, 0.5510559f, 0.46902466f, -0.010406494f,
    -0.009460449f, 0.5437317f, 0.47659302f, -0.010406494f,
    -0.009674072f, 0.5364075f, 0.48413086f, -0.010375977f,
    -0.009857178f, 0.5290222f, 0.4916687f, -0.010375977f,
    -0.010009766f, 0.52160645f, 0.49917603f, -0.010314941f,
    -0.010131836f, 0.51416016f, 0.50668335f, -0.010253906f,
    -0.010253906f, 0.50668335f, 0.51416016f, -0.010131836f,
    -0.010314941f, 0.49917603f, 0.52160645f, -0.010009766f,
    -0.010375977f, 0.4916687f, 0.5290222f, -0.009857178f,
    -0.010375977f, 0.48413086f, 0.5364075f, -0.009674072f,
    -0.010406494f, 0.47659302f, 0.5437317f, -0.009460449f,
    -0.010406494f, 0.46902466f, 0.5510559f, -0.009216309f,
    -0.010406494f, 0.4614563f, 0.5583191f, -0.008972168f,
    -0.010345459f, 0.45388794f, 0.56552124f, -0.008666992f,
    -0.010284424f, 0.44631958f, 0.57266235f, -0.008331299f,
    -0.010223389f, 0.43875122f, 0.57977295f, -0.007965088f,
    -0.010131836f, 0.43121338f, 0.586853f, -0.0075683594f,
    -0.010009766f, 0.42364502f, 0.59384155f, -0.0071411133f,
    -0.009918213f, 0.41610718f, 0.60076904f, -0.006652832f,
    -0.009796143f, 0.40859985f, 0.6076355f, -0.006134033f,
    -0.009643555f, 0.40109253f, 0.6144409f, -0.005584717f,
    -0.009490967f, 0.39361572f, 0.6211548f, -0.0049743652f,
    -0.009338379f, 0.38613892f, 0.6277771f, -0.0043640137f,
    -0.009216309f, 0.37869263f, 0.6343384f, -0.003692627f,
    -0.009033203f, 0.37127686f, 0.6408386f, -0.002960205f,
    -0.008850098f, 0.3638916f, 0.6472168f, -0.002166748f,
    -0.008636475f, 0.35656738f, 0.65353394f, -0.0013427734f,
    -0.008453369f, 0.34924316f, 0.659729f, -0.00048828125f,
    -0.008270264f, 0.34197998f, 0.6658325f, 0.00045776367f,
    -0.008087158f, 0.33477783f, 0.6718445f, 0.0014343262f,
    -0.007873535f, 0.3276062f, 0.6777344f, 0.0024719238f,
    -0.0076293945f, 0.3204651f, 0.68356323f, 0.0035705566f,
    -0.0074157715f, 0.313385f, 0.68927f, 0.004699707f,
    -0.007232666f, 0.30633545f, 0.69485474f, 0.00592041f,
    -0.007019043f, 0.29934692f, 0.7003174f, 0.0072021484f,
    -0.0067749023f, 0.29244995f, 0.70565796f, 0.008514404f,
    -0.0065612793f, 0.2855835f, 0.710907f, 0.009887695f,
    -0.006378174f, 0.27877808f, 0.7160034f, 0.0113220215f,
    -0.006164551f, 0.2720337f, 0.7210083f, 0.012817383f,
    -0.00592041f, 0.26535034f, 0.7258606f, 0.014404297f,
    -0.005706787f, 0.25872803f, 0.7305908f, 0.016052246f,
    -0.0055236816f, 0.25219727f, 0.735199f, 0.017791748f,
    -0.0053100586f, 0.24572754f, 0.73965454f, 0.019561768f,
    -0.005065918f, 0.23931885f, 0.74398804f, 0.021392822f,
    -0.004852295f, 0.23300171f, 0.74816895f, 0.02331543f,
    -0.0046691895f, 0.2267456f, 0.75219727f, 0.025299072f,
    -0.0044555664f, 0.22055054f, 0.7561035f, 0.027374268f,
    -0.004272461f, 0.21444702f, 0.7598572f, 0.029510498f,
    -0.004058838f, 0.20843506f, 0.76348877f, 0.03173828f,
    -0.0038757324f, 0.20248413f, 0.76693726f, 0.0340271f,
    -0.003692627f, 0.19659424f, 0.77023315f, 0.03640747f,
    -0.0035095215f, 0.19082642f, 0.77337646f, 0.038879395f,
    -0.003326416f, 0.18511963f, 0.7763672f, 0.041412354f,
    -0.0031433105f, 0.1795044f, 0.7792053f, 0.044006348f,
    -0.0029907227f, 0.17398071f, 0.78189087f, 0.046722412f,
    -0.0028076172f, 0.16851807f, 0.7844238f, 0.04949951f,
    -0.0026550293f, 0.16317749f, 0.78674316f, 0.052368164f,
    -0.0024719238f, 0.15789795f, 0.7889404f, 0.05532837f,
    -0.002319336f, 0.15270996f, 0.7909851f, 0.05834961f,
    -0.0021972656f, 0.14761353f, 0.7928467f, 0.06149292f,
    -0.0020446777f, 0.14260864f, 0.79452515f, 0.064697266f,
    -0.0019226074f, 0.13769531f, 0.796051f, 0.06796265f,
    -0.0017700195f, 0.13287354f, 0.7974243f, 0.0713501f,
    -0.0016479492f, 0.12814331f, 0.7986145f, 0.074798584f,
    -0.0015258789f, 0.12347412f, 0.7996216f, 0.07836914f,
    -0.0014038086f, 0.118927f, 0.8004761f, 0.08203125f,
    -0.0012817383f, 0.114471436f, 0.801178f, 0.08578491f,
    -0.001159668f, 0.11010742f, 0.8016968f, 0.08959961f,
    -0.0010375977f, 0.10580444f, 0.8020325f, 0.09350586f,
    -0.0009765625f, 0.10159302f, 0.8022156f, 0.09750366f,
};
static const f64 STRUCT_DOUBLE_COUNT_1805E59C0 = 4503601774854144.0;

static asm void do_src1(register struct AXFX_CHORUS_SRCINFO* src)
{
    // clang-format off
    nofralloc
	stwu r1, -64(r1)
	stmw r26, 40(r1)
	lwz r4,  AXFX_CHORUS_SRCINFO.posLo(src)
	lwz r5,  AXFX_CHORUS_SRCINFO.posHi(src)
	lwz r6,  AXFX_CHORUS_SRCINFO.pitchLo(src)
	lwz r8,  AXFX_CHORUS_SRCINFO.trigger(src)
	lwz r7,  AXFX_CHORUS_SRCINFO.target(src)
	lwz r31, AXFX_CHORUS_SRCINFO.smpBase(src)
	lwz r30, AXFX_CHORUS_SRCINFO.dest(src)
	lwz r9,  AXFX_CHORUS_SRCINFO.old(src)
	lis r10, 0x4330
	stw r10, 8(r1)
	stw r10, 16(r1)
	stw r10, 24(r1)
	stw r10, 32(r1)
	lis r10, STRUCT_DOUBLE_COUNT_1805E59C0@ha
	lfd f9, STRUCT_DOUBLE_COUNT_1805E59C0@l(r10)
	slwi r10, r5, 2
	lwz r11, 0(r9)
	lwz r29, 4(r9)
	lwz r28, 8(r9)
	lwzx r27, r31, r10
	xoris r11, r11, 0x8000
	xoris r29, r29, 0x8000
	stw r11, 12(r1)
	xoris r28, r28, 0x8000
	stw r29, 20(r1)
	xoris r27, r27, 0x8000
	stw r28, 28(r1)
	lfd f1, 8(r1)
	stw r27, 36(r1)
	lfd f2, 16(r1)
	fsubs f1, f1, f9
	lfd f3, 24(r1)
	fsubs f2, f2, f9
	lfd f4, 32(r1)
	fsubs f3, f3, f9
	fsubs f4, f4, f9
	li r26, -4
	lis r12, rsmpTab12khz@ha
	addi r12, r12, rsmpTab12khz@l
	li r9, 160
	mtctr r9
L_000000AC:
	rlwinm r10, r4, 7, 21, 27
	addc r4, r4, r6
	add r10, r10, r12
	mcrxr cr0
	lfs f5, 0(r10)
	beq L_000000F4
	lfs f6, 4(r10)
	fmuls f10, f1, f5
	lfs f7, 8(r10)
	fmadds f10, f2, f6, f10
	lfs f8, 12(r10)
	fmadds f10, f3, f7, f10
	addi r30, r30, 4
	fmadds f10, f4, f8, f10
	fctiwz f10, f10
	stfiwx f10, r26, r30
	bdnz L_000000AC
	b L_00000160
L_000000F4:
	addi r5, r5, 1
	lfs f6, 4(r10)
	fmuls f10, f1, f5
	cmpw r5, r8
	fmr f1, f2
	lfs f7, 8(r10)
	fmadds f10, f2, f6, f10
	fmr f2, f3
	lfs f8, 12(r10)
	fmadds f10, f3, f7, f10
	addi r30, r30, 4
	fmr f3, f4
	bne+ L_0000012C
	mr r5, r7
L_0000012C:
	fmadds f10, f4, f8, f10
	slwi r9, r5, 2
	bdz L_00000158
	lwzx r10, r9, r31
	fctiwz f10, f10
	xoris r10, r10, 0x8000
	stw r10, 12(r1)
	stfiwx f10, r26, r30
	lfd f4, 8(r1)
	fsubs f4, f4, f9
	b L_000000AC
L_00000158:
	fctiwz f10, f10
	stfiwx f10, r26, r30
L_00000160:
	lwz r9, AXFX_CHORUS_SRCINFO.old(src)
	fctiwz f1, f1
	fctiwz f2, f2
	fctiwz f3, f3
	stfiwx f1, r0, r9
	addi r10, r9, 4
	stfiwx f2, r0, r10
	addi r10, r9, 8
	stfiwx f3, r0, r10
	stw r4, AXFX_CHORUS_SRCINFO.posLo(src)
	stw r5, AXFX_CHORUS_SRCINFO.posHi(src)
	lmw r26, 40(r1)
	addi r1, r1, 64
    blr
    // clang-format on
}

static // REVHI Structs

asm void do_src2(register struct AXFX_CHORUS_SRCINFO* src)
{
    // clang-format off
    nofralloc
	stwu r1, -64(r1)
	stmw r26, 40(r1)
	lwz r4,  AXFX_CHORUS_SRCINFO.posLo(src)
	lwz r5,  AXFX_CHORUS_SRCINFO.posHi(src)
	lwz r6,  AXFX_CHORUS_SRCINFO.pitchLo(src)
	lwz r8,  AXFX_CHORUS_SRCINFO.trigger(src)
	lwz r7,  AXFX_CHORUS_SRCINFO.target(src)
	lwz r31, AXFX_CHORUS_SRCINFO.smpBase(src)
	lwz r30, AXFX_CHORUS_SRCINFO.dest(src)
	lwz r9,  AXFX_CHORUS_SRCINFO.old(src)
	lis r10, 0x4330
	stw r10, 8(r1)
	stw r10, 16(r1)
	stw r10, 24(r1)
	stw r10, 32(r1)
	lis r10, STRUCT_DOUBLE_COUNT_1805E59C0@ha
	lfd f9, STRUCT_DOUBLE_COUNT_1805E59C0@l(r10)
	slwi r10, r5, 2
	lwz r11, 0(r9)
	lwz r29, 4(r9)
	lwz r28, 8(r9)
	lwzx r27, r31, r10
	xoris r11, r11, 0x8000
	xoris r29, r29, 0x8000
	stw r11, 12(r1)
	xoris r28, r28, 0x8000
	stw r29, 20(r1)
	xoris r27, r27, 0x8000
	stw r28, 28(r1)
	lfd f1, 8(r1)
	stw r27, 36(r1)
	lfd f2, 16(r1)
	fsubs f1, f1, f9
	lfd f3, 24(r1)
	fsubs f2, f2, f9
	lfd f4, 32(r1)
	fsubs f3, f3, f9
	fsubs f4, f4, f9
	li r26, -4
	lis r12, rsmpTab12khz@ha
	addi r12, r12, rsmpTab12khz@l
	li r9, 160
	mtctr r9
L_00000244:
	rlwinm r10, r4, 7, 21, 27
	addc r4, r4, r6
	add r10, r10, r12
	mcrxr cr0
	addi r5, r5, 1
	lfs f5, 0(r10)
	beq L_000002C0
	lfs f6, 4(r10)
	fmuls f10, f1, f5
	cmpw r5, r8
	fmr f1, f2
	lfs f7, 8(r10)
	fmadds f10, f2, f6, f10
	fmr f2, f3
	lfs f8, 12(r10)
	fmadds f10, f3, f7, f10
	addi r30, r30, 4
	fmr f3, f4
	bne+ L_00000294
	mr r5, r7
L_00000294:
	fmadds f10, f4, f8, f10
	slwi r9, r5, 2
	bdz L_00000344
	lwzx r10, r9, r31
	fctiwz f10, f10
	xoris r10, r10, 0x8000
	stw r10, 12(r1)
	stfiwx f10, r26, r30
	lfd f4, 8(r1)
	fsubs f4, f4, f9
	b L_00000244
L_000002C0:
	cmpw r5, r8
	lfs f6, 4(r10)
	bne+ L_000002D0
	mr r5, r7
L_000002D0:
	slwi r11, r5, 2
	addi r5, r5, 1
	lwzx r29, r11, r31
	fmuls f10, f1, f5
	cmpw r5, r8
	xoris r29, r29, 0x8000
	fmr f1, f3
	lfs f7, 8(r10)
	stw r29, 12(r1)
	fmadds f10, f2, f6, f10
	lfs f8, 12(r10)
	fmadds f10, f3, f7, f10
	lfd f3, 8(r1)
	fmr f2, f4
	addi r30, r30, 4
	fsubs f3, f3, f9
	bne+ L_00000318
	mr r5, r7
L_00000318:
	fmadds f10, f4, f8, f10
	slwi r9, r5, 2
	bdz L_00000344
	lwzx r10, r9, r31
	fctiwz f10, f10
	xoris r10, r10, 0x8000
	stw r10, 12(r1)
	stfiwx f10, r26, r30
	lfd f4, 8(r1)
	fsubs f4, f4, f9
	b L_00000244
L_00000344:
	fctiwz f10, f10
	stfiwx f10, r26, r30
	lwz r9, AXFX_CHORUS_SRCINFO.old(src)
	fctiwz f1, f1
	fctiwz f2, f2
	fctiwz f3, f3
	stfiwx f1, r0, r9
	addi r10, r9, 4
	stfiwx f2, r0, r10
	addi r10, r9, 8
	stfiwx f3, r0, r10
	stw r4, AXFX_CHORUS_SRCINFO.posLo(src)
	stw r5, AXFX_CHORUS_SRCINFO.posHi(src)
	lmw r26, 40(r1)
	addi r1, r1, 64
	blr
    // clang-format on
}


// REVHI Structs



int AXFXChorusInit(struct AXFX_CHORUS* c)
{
    long* left;
    long* right;
    long* sur;
    u32 i;
    int old;

    old = (int)OSDisableInterrupts();
    c->work.lastLeft[0] = __AXFXAlloc(0x1680);
    if (c->work.lastLeft[0] != NULL) {
        c->work.lastRight[0] = (void*) (c->work.lastLeft[0] + 0x1E0);
        c->work.lastSur[0] = (void*) (c->work.lastRight[0] + 0x1E0);
        for (i = 1; i < 3; i++) {
            c->work.lastLeft[i] = (void*) &c->work.lastLeft[0][i * 0xA0];
            c->work.lastRight[i] = (void*) &c->work.lastRight[0][i * 0xA0];
            c->work.lastSur[i] = (void*) &c->work.lastSur[0][i * 0xA0];
        }
        left = c->work.lastLeft[0];
        right = c->work.lastRight[0];
        sur = c->work.lastSur[0];
        for (i = 0; i < 0x140; i++) {
            *left++ = 0;
            *right++ = 0;
            *sur++ = 0;
        }
        c->work.currentLast = 1;
        c->work.oldLeft[0] = c->work.oldLeft[1] = c->work.oldLeft[2] =
            c->work.oldLeft[3] = 0;
        c->work.oldRight[0] = c->work.oldRight[1] = c->work.oldRight[2] =
            c->work.oldRight[3] = 0;
        c->work.oldSur[0] = c->work.oldSur[1] = c->work.oldSur[2] =
            c->work.oldSur[3] = 0;
        c->work.src.trigger = 0x1E0;
        c->work.src.target = 0;
        (int)OSRestoreInterrupts(old);
        return AXFXChorusSettings(c);
    }
    (int)OSRestoreInterrupts(old);
    return 0;
}


int AXFXChorusShutdown(struct AXFX_CHORUS* c)
{
    int old;

    old = (int)OSDisableInterrupts();
    __AXFXFree(c->work.lastLeft[0]);
    (int)OSRestoreInterrupts(old);
    return 1;
}


int AXFXChorusSettings(struct AXFX_CHORUS* c)
{
    int old;

    old = (int)OSDisableInterrupts();
    c->work.currentPosHi = 0x140 - ((c->baseDelay - 5) << 5);
    c->work.currentPosLo = 0;
    c->work.currentPosHi =
        (c->work.currentPosHi + ((c->work.currentLast - 1) * 0xA0 / 1)) % 480;
    c->work.pitchOffsetPeriod = ((c->period / 5) + 1) & ~(1);
    c->work.pitchOffsetPeriodCount = c->work.pitchOffsetPeriod >> 1;
    c->work.pitchOffset =
        (c->variation << 0x10) / (c->work.pitchOffsetPeriod * 5);
    (int)OSRestoreInterrupts(old);
    return 1;
}


void AXFXChorusCallback(struct AXFX_BUFFERUPDATE* bufferUpdate,
                        struct AXFX_CHORUS* chorus)
{
    long* leftD;
    long* rightD;
    long* surD;
    long* leftS;
    long* rightS;
    long* surS;
    u32 i;
    u8 nextCurrentLast;

    nextCurrentLast = (chorus->work.currentLast + 1) % 3;
    leftD = chorus->work.lastLeft[nextCurrentLast];
    rightD = chorus->work.lastRight[nextCurrentLast];
    surD = chorus->work.lastSur[nextCurrentLast];
    leftS = bufferUpdate->left;
    rightS = bufferUpdate->right;
    surS = bufferUpdate->surround;
    for (i = 0; i < 0xA0; i++) {
        *leftD++ = *leftS++;
        *rightD++ = *rightS++;
        *surD++ = *surS++;
    }
    chorus->work.src.pitchHi = (chorus->work.pitchOffset >> 0x10) + 1;
    chorus->work.src.pitchLo = (chorus->work.pitchOffset & 0xFFFF) << 0x10;
    if (--chorus->work.pitchOffsetPeriodCount == 0) {
        chorus->work.pitchOffsetPeriodCount = chorus->work.pitchOffsetPeriod;
        chorus->work.pitchOffset = -chorus->work.pitchOffset;
    }
    for (i = 0; i < 3; i++) {
        chorus->work.src.posHi = chorus->work.currentPosHi;
        chorus->work.src.posLo = chorus->work.currentPosLo;
        switch (i) {
        case 0:
            chorus->work.src.smpBase = chorus->work.lastLeft[0];
            chorus->work.src.dest = bufferUpdate->left;
            chorus->work.src.old = &chorus->work.oldLeft[0];
            break;
        case 1:
            chorus->work.src.smpBase = chorus->work.lastRight[0];
            chorus->work.src.dest = bufferUpdate->right;
            chorus->work.src.old = &chorus->work.oldRight[0];
            break;
        case 2:
            chorus->work.src.smpBase = chorus->work.lastSur[0];
            chorus->work.src.dest = bufferUpdate->surround;
            chorus->work.src.old = &chorus->work.oldSur[0];
            break;
        }
        switch (chorus->work.src.pitchHi) {
        case 0:
            do_src1(&chorus->work.src);
            break;
        case 1:
            do_src2(&chorus->work.src);
            break;
        }
    }
    chorus->work.currentPosHi = (chorus->work.src.posHi % 480);
    chorus->work.currentPosLo = chorus->work.src.posLo;
    chorus->work.currentLast = nextCurrentLast;
}

