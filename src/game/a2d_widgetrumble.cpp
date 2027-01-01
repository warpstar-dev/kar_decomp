#include "types.h"
#include "msl/ansi_files.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "game/heap.h"
#include "dolphin/gxcolor.h"
#include "game/a2d_vec3.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "game/a2d_color.h"
#include "game/a2d_linearcurve.h"
#include "game/a2d_widgetrumble.h"
#include "game/a2d_rumble.h"
WidgetRumble::WidgetRumble(LinearCurveCP* keys, s32 n) : curve(keys, n), length(120.0f), time(0.0f), envelope(curve, &length, &time), playing(0), xMinNum(1), xMaxNum(3), rumble(0)
{
    envelope.SetParent(this);
    xMinNum.SetParent(this);
    xMaxNum.SetParent(this);
    length = 10.0f + curve[curve.GetKeyCount() - 1].x;
    xMinNum.value = 0.0f;
    xMaxNum.value = length;
    xMinNum.font.scale = 0.75f;
    xMaxNum.font.scale = 0.75f;
    tex.set("carve");
}
void WidgetRumble::CalcSize()
{
    s32 h;

    this->envelope.w = 0x1E0 - this->envelope.left() - this->envelope.right();
    this->envelope.h = 0x80 - this->envelope.top() - this->envelope.bottom();
    this->xMinNum.y = this->envelope.y + this->envelope.outerH();
    this->xMaxNum.y = this->envelope.y + this->envelope.outerH();
    this->xMaxNum.x = this->envelope.x + (this->envelope.outerW() - this->xMaxNum.outerW());
    h = this->envelope.outerH() + this->xMinNum.outerH();
    this->w = this->envelope.outerW();
    this->dirty = 1;
    this->h = h;
    this->dirty = 1;
}
static inline const f32& fmin_ref(const f32& a, const f32& b)
{
    return (b < a) ? b : a;
}

void WidgetRumble::Update(Window* window, s32, s32)
{
    WinStdBase* ctl = dynamic_cast<WinStdBase*>(window);

    this->xMaxNum.value = this->length;
    if (this->playing == 0) {
        this->envelope.editing = 1;
        if (ctl->IsButtonRepeated(2) && 1.0f <= this->length) {
            this->length -= 1.0f;
        }
        if (ctl->IsButtonRepeated(3) && this->length <= 480.0f) {
            this->length += 1.0f;
        }
        if (ctl->IsButtonTriggered(0)) {
            this->rumble.reset();
            this->playing = 1;
            this->time = 0.0f;
            this->envelope.editing = 0;
        }
    } else {
        this->rumble.setPower(this->curve.Eval(this->time));
        this->time += 1.0f;
        if (ctl->IsButtonTriggered(0)) {
            this->playing = 0;
            this->envelope.editing = 1;
            this->time = 0.0f;
            this->rumble.reset();
        } else {
            int n = this->curve.GetKeyCount() - 1;
            if (this->curve[n].x <= this->time) {
                if (!ctl->IsButtonHeld(0)) {
                    this->playing = 0;
                    this->envelope.editing = 1;
                }
                this->time = 0.0f;
                this->rumble.reset();
            }
        }
        this->time = fmin_ref(this->time, 480.0f);
    }
}
void WidgetRumble::Draw(WindowMgr* mgr) const
{
    char buf[0x88];
    LinearCurveCP* key;
    WinFontLayout text;
    WinFontHandle col;

    col.scale = 0.75f;
    text.setPos(0x30, this->h - 0x12);
    key = &this->curve.curve[this->envelope.sel];
    (s32)sprintf(buf, "\x8e\x9e\x8d\x8f=%3d[f] \x90U\x93\xae\x83\x8a\x83X\x83g\x83T\x83" "C\x83Y=%3d[bytes]" /* Shift-JIS: "<time>=%3d[f] <vibration list size>=%3d[bytes]" */, (u32)key->x, RumbleCurve_GetListSize(&this->curve));
    FontLayout_Print(&text, &col, buf);
}
WidgetRumble::Envelope::Envelope(LinearCurve& c, f32* l, f32* t) : length(l), time(t), editing(0), sel(0), curve(c) {}
static inline const f32& fmax_ref(const f32& a, const f32& b)
{
    return (a < b) ? b : a;
}

void WidgetRumble::Envelope::Update(Window* window, s32, s32)
{
    LinearCurveCP* k;
    WinStdBase* ctl;

    this->xMin = 0.0f;
    this->xMax = *this->length;
    this->yMin = 0.0f;
    this->yMax = 1.0f;
    if (window->nextT() != 0 || this->editing == 0) {
        return;
    }
    ctl = dynamic_cast<WinStdBase*>(window);
    if (ctl->IsButtonRepeated(0xD) && this->sel != 0) {
        this->sel--;
    }
    if (ctl->IsButtonRepeated(0xE) && this->sel < this->curve.GetKeyCount() - 1) {
        this->sel++;
    }
    k = &this->curve.curve[this->sel];
    if (ctl->IsButtonRepeated(0xF)) {
        k->y += 0.05f;
    }
    if (ctl->IsButtonRepeated(0x10)) {
        k->y -= 0.05f;
    }
    if (ctl->IsButtonRepeated(0x11)) {
        if (this->sel == 0 || this->curve[this->sel - 1].x < k->x - 1.0f) {
            k->x -= 1.0f;
        }
    }
    if (ctl->IsButtonRepeated(0x12)) {
        if (this->sel == this->curve.GetKeyCount() - 1 ||
            1.0f + k->x < this->curve[this->sel + 1].x) {
            k->x += 1.0f;
        }
    }
    k->y = fmax_ref(k->y, 0.0f);
    k->y = fmin_ref(k->y, 1.0f);
    k->x = fmax_ref(k->x, 0.0f);
    k->x = fmin_ref(k->x, 480.0f);
    if (ctl->IsButtonTriggered(0xA) && this->sel < this->curve.GetKeyCount() - 1) {
        LinearCurveCP nk;
        nk.x = 0.5f * (k->x + k[1].x);
        nk.y = this->curve.Eval(nk.x);
        if (LinearCurve_InsertKey(&this->curve, &nk)) {
            this->sel++;
        }
    } else if (ctl->IsButtonTriggered(9) && this->sel != 0) {
        LinearCurveCP nk;
        nk.x = 0.5f * (k->x + k[-1].x);
        nk.y = this->curve.Eval(nk.x);
        LinearCurve_InsertKey(&this->curve, &nk);
    } else if (ctl->IsButtonTriggered(8)) {
        if (this->sel != 0 && this->sel < this->curve.GetKeyCount() - 1) {
            LinearCurve_RemoveKey(&this->curve, this->sel);
        }
    } else if (ctl->IsButtonTriggered(7)) {
        LinearCurve_RestoreKey(&this->curve);
    }
}

inline const LinearCurveCP& back(const LinearCurve* v)
{
    u32 count = v->GetKeyCount();
    return (*v)[count - 1];
}
void WidgetRumble::Envelope::Draw(WindowMgr* mgr) const
{
    const WidgetRumble::Envelope* const g = this;
    u32 i;

    WidgetGraph::Draw(mgr);
    if (g->editing) {
        GXSetTevColor(1, RGBA(0xFF, 0, 0, 0xFF));
        GXSetPointSize(0x18, 0);
        GXBegin(0xB8, 0, g->curve.GetKeyCount());
        for (i = 0; i < g->curve.GetKeyCount(); i++) {
            SendVertexPos(Vec(g->screenX(g->curve[i].x), g->screenY(g->curve[i].y), 0.0f));
        }
        GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0xFF));
        GXSetPointSize(0x30, 0);
        GXBegin(0xB8, 0, 1);
        {
            const LinearCurveCP& p = g->curve[g->sel];
            SendVertexPos(Vec(g->screenX(p.x), g->screenY(p.y), 0.0f));
        }
    }
    if (0.0f < *g->time) {
        f32 t = 0.0f;
        for (i = 0; i < (u32)*g->time; i++) {
            u32 r;
            f32 x1;
            r = RumbleMgr_StepLevel(&t, g->curve.Eval((f32)i));
            if (r != 1) {
                if (r == 0) {
                    GXSetTevColor(1, RGBA(0xFF, 0, 0, 0x80));
                } else {
                    GXSetTevColor(1, RGBA(0xFF, 0xFF, 0, 0x80));
                }
                GXBegin(0x80, 0, 4);
                SendVertexPos(Vec(g->screenX((f32)i), g->screenY(0.0f), 0.0f));
                SendVertexPos(Vec(g->screenX((f32)i), g->screenY(1.0f), 0.0f));
                SendVertexPos(Vec(g->screenX(x1 = 1.0f + (f32)i), g->screenY(1.0f), 0.0f));
                SendVertexPos(Vec(g->screenX(x1), g->screenY(0.0f), 0.0f));
            }
        }
    }
    GXSetTevColor(1, RGBA(0, 0, 0, 0x40));
    GXBegin(0x80, 0, 4);
    SendVertexPos(Vec(g->screenX(back(&g->curve).x), g->screenY(0.0f), 0.0f));
    SendVertexPos(Vec(g->screenX(back(&g->curve).x), g->screenY(1.0f), 0.0f));
    SendVertexPos(Vec(g->screenX(*g->length), g->screenY(1.0f), 0.0f));
    SendVertexPos(Vec(g->screenX(*g->length), g->screenY(0.0f), 0.0f));
    GXSetLineWidth(0x18, 0);
    GXSetTevColor(1, RGBA(0, 0, 0, 0xFF));
    GXBegin(0xA8, 0, 2);
    SendVertexPos(Vec(g->screenX(*g->time), g->screenY(0.0f), 0.0f));
    SendVertexPos(Vec(g->screenX(*g->time), g->screenY(1.0f), 0.0f));
}
void WidgetRumble::Envelope::Plot(const GXColor& color, s32 width) const
{
    u32 i;

    GXSetTevColor(1, RGBA(0, 0, 0xFF, 0x40));
    GXBegin(0x80, 0, 404);
    for (i = 0; i < 101; i++) {
        f32 x0 = ((f32)i * w) / 100.0f;
        f32 y0 = ((f32)i * *length) / 100.0f; /* the time first, then the level there, then the pixel row */
        y0 = Eval(y0);
        y0 = h - y0 * h;
        f32 x1 = ((f32)(i + 1) * w) / 100.0f;
        f32 y1 = ((f32)(i + 1) * *length) / 100.0f;
        y1 = Eval(y1);
        y1 = h - y1 * h;
        SendVertexPos(Vec(x0, h, 0.0f));
        SendVertexPos(Vec(x0, y0, 0.0f));
        SendVertexPos(Vec(x1, y1, 0.0f));
        SendVertexPos(Vec(x1, h, 0.0f));
    }
    WidgetGraph::Plot(color, width);
}
