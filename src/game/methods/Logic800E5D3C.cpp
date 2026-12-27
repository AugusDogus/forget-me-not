#include "game/ConsoleItem.h"
#include "game/MenuRenderer.h"
#ifdef AWL_HOST
#include "game/MenuCounters.h"
#endif

extern "C" Point lbl_8034CDD8, lbl_8034CDE0, lbl_8034CDE8, lbl_8034CDF0;

inline MenuTextLabel::MenuTextLabel(s32 font)
    : position(defaultMenuLabelPosition), offset(defaultMenuLabelOffset), depth(500.0f),
      renderer(font, labelWhite, labelTransparent), task(this) {
    SetColors(labelWhite, labelBlack);
    GetMenuFontSize(font, width, height);
}

inline MenuTextLabel::~MenuTextLabel() {}

#ifndef AWL_HOST
struct PairLabel : ConsoleElement {
    PairLabel(s32 font);
    virtual ~PairLabel();
    virtual bool Register(TaskManager*);
    virtual void GetPosition(Point*);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);

    MenuTextLabel first, second;
    u8 data138[0x14];
    s32 digits, firstNumber, secondNumber;
};
#endif

extern "C" {
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
s32 DrawOutlinedText(MenuRenderer*, const u8*, u32, u32, u32);
}

static inline void* GetMessages() {
    return gMessageBank;
}

static inline const u8* GetPageNumberFormat(void* messages, const PairLabel* self) {
    return GetMessageText(messages, 0x41, self->digits > 2 ? 0x32 : 0x2d);
}

static inline void SetPairNumber(MenuTextLabel& label, s32 value, MenuFormatter& formatter,
                                 TemporaryMenuText& format, TemporaryMenuText& text) {
    formatter.numbers[0] = value;
    formatter.Format(text, format);
    label.SetText(GetTextBufferData(&text));
}

extern "C" void SetMenuPageCount(PairLabel* self, s32 value) {
    void* messages = gMessageBank;
    MenuFormatter formatter;
    TemporaryMenuText format, text;
    AssignTemporaryTextMessage(&format, GetPageNumberFormat(messages, self));
    SetPairNumber(self->first, value, formatter, format, text);
    self->firstNumber = value;
}

extern "C" void SetMenuPageNumber(PairLabel* self, s32 value) {
    void* messages = gMessageBank;
    MenuFormatter formatter;
    TemporaryMenuText format, text;
    AssignTemporaryTextMessage(&format, GetPageNumberFormat(messages, self));
    SetPairNumber(self->second, value, formatter, format, text);
    self->secondNumber = value;
}

#ifdef AWL_HOST
#include "game/IconElement.h"
#else
struct IconElement : ConsoleElement {
    IconElement(s32, Agc*, u16, u16, u8, AgcFrame*);
    virtual ~IconElement();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 current, target;
    bool active, visible, selected;
    MenuDrawTask<IconElement> task;
};
#endif

extern "C" void ConfigureIconElement(IconElement*, Agc*, u16, u16, u8, AgcFrame*);
extern "C" void SetConsoleItemScale(ConsoleItem*, const Vec*);

IconElement::IconElement(s32 value, Agc* data, u16 root, u16 group, u8 frame, AgcFrame* source)
#ifdef AWL_HOST
    : item(NULL, 0, 0, 0, NULL), position(lbl_8034CDD8), depth(500.0f), frames(0), speed(value),
      fadeOut(false), visible(true), steady(false), task(this) {
#else
    : item(NULL, 0, 0, 0, NULL), position(lbl_8034CDD8), depth(500.0f), current(0), target(value),
      active(false), visible(true), selected(false), task(this) {
#endif
    if (data) {
        ConfigureIconElement(this, data, root, group, frame, source);
    }
    SetDepth(depth);
}

IconElement::~IconElement() {}

#ifdef AWL_HOST
void IconElement::SetPosition(const Point* point) {
    position = *point;
    item.SetPosition(point);
}

void IconElement::GetPosition(Point* point) {
    *point = position;
}
#endif

extern "C" void ConfigureIconElement(IconElement* self, Agc* data, u16 root, u16 group, u8 frame,
                            AgcFrame* source) {
    self->item.icon = data;
    self->item.group.resource = data;
    self->item.animation.resource = data;
    self->item.group.Select(root, group);
    self->item.animation.Select(root);
    if (source) {
        source->entry = source->resource->Frame(root, group, frame);
        self->item.position.x = source->entry->x;
        self->item.position.y = source->entry->y;
    }
    self->item.frame = frame;
    Vec scale = {1.0f, 1.0f, 1.0f};
    SetConsoleItemScale(&self->item, &scale);
}

#ifndef AWL_HOST
struct MoneyCounter : ConsoleElement {
    MoneyCounter(s32 icon, f32 depth);
    virtual ~MoneyCounter();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    ConsoleIcon icon;
    MenuRenderer renderer;
    Point position;
    f32 depth;
    bool visible;
    s32 value, target, step, frames;
    s32 digits, format;
    MenuDrawTask<MoneyCounter> iconTask;
    MenuDrawTask<MoneyCounter, 1> textTask;
};

struct NumberCounter : ConsoleElement {
    NumberCounter();
    virtual ~NumberCounter();
    virtual bool Register(TaskManager*);
    virtual DrawTask* MarkerPass();
    virtual DrawTask* TextPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    MenuRenderer renderer;
    ConsoleItem* icon;
    Point position;
    f32 depth;
    s32 value, target, step, frames;
    MenuDrawTask<NumberCounter> iconTask;
    MenuDrawTask<NumberCounter, 1> textTask;
};
#endif

extern "C" void SetMoneyCounterColors(MoneyCounter*, u32, u32);
extern "C" void SetMoneyCounterDigits(MoneyCounter*, s32);

MoneyCounter::MoneyCounter(s32 id, f32 z)
    : icon(id, z), renderer(3, labelWhite, labelTransparent), position(lbl_8034CDE0), depth(z),
      visible(true), value(0), target(0), step(0), frames(0), digits(8), format(0x20),
      iconTask(this), textTask(this) {
    SetMoneyCounterColors(this, labelBlack, labelWhite);
    SetMoneyCounterDigits(this, 8);
}

MoneyCounter::~MoneyCounter() {}

#ifdef AWL_HOST
void MoneyCounter::SetPosition(const Point* point) {
    position = *point;
    icon.SetPosition(point);
    renderer.SetPosition(point->x, point->y);
}
#endif

static inline s32 LimitDigits(s32 digits) {
    return digits < 8 ? digits : 8;
}

extern "C" void SetMoneyCounterDigits(MoneyCounter* self, s32 digits) {
    self->digits = LimitDigits(digits) < 5 ? 5 : LimitDigits(digits);
    switch (self->digits) {
    case 8:
        self->format = 0x20;
        break;
    case 7:
        self->format = 0x21;
        break;
    case 6:
        self->format = 0x22;
        break;
    case 5:
        self->format = 0x23;
        break;
    }
}

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#else
struct AudioManager {
    u8 data[0x54];
    void* player;
};

extern "C" {
extern AudioManager* gSoundManager;
u32 FindNextSoundEffectVoice(void*, u32, u32);
void PlaySoundEffect(AudioManager*, u32, u32);
}
#endif

static inline void DrawValue(MoneyCounter* self) {
    MenuFormatter formatter;
    TemporaryMenuText format(GetMessageText(gMessageBank, 0x41, self->format));
    if (self->frames > 0) {
        self->value += self->step;
        --self->frames;
#ifdef AWL_HOST
        if (self->frames == 0 && !FindNextSoundEffectVoice(gSoundManager->voices, 0xcd, NULL)) {
#else
        if (self->frames == 0 && !FindNextSoundEffectVoice(gSoundManager->player, 0xcd, 0)) {
#endif
            PlaySoundEffect(gSoundManager, 0xcd, 0);
        }
    } else {
        self->value = self->target;
    }
    formatter.numbers[0] = self->value;
    TemporaryMenuText text(MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
    DrawOutlinedText(&self->renderer, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&text), GetTextBufferData(&format)),
                0, 0, 0);
}

template <> s32 MenuDrawTask<MoneyCounter, 1>::Draw(u32) {
    DrawValue(owner);
    return 0;
}

NumberCounter::NumberCounter()
    : renderer(3, labelWhite, labelTransparent), icon(NULL), position(lbl_8034CDE8), depth(500.0f),
      value(0), target(0), step(0), frames(0), iconTask(this), textTask(this) {}

NumberCounter::~NumberCounter() {}

static inline void DrawValue(NumberCounter* self) {
    MenuFormatter formatter;
    TemporaryMenuText format(GetMessageText(gMessageBank, 0x41, 0x24));
    if (self->frames > 0) {
        self->value += self->step;
        --self->frames;
    } else {
        self->value = self->target;
    }
    formatter.numbers[0] = self->value;
    TemporaryMenuText text(MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
    DrawOutlinedText(&self->renderer, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&text), GetTextBufferData(&format)),
                0, 0, 0);
}

template <> s32 MenuDrawTask<NumberCounter, 1>::Draw(u32) {
    DrawValue(owner);
    return 0;
}

#ifdef AWL_HOST
#include "game/ClockLabel.h"
#else
struct ClockLabel : ConsoleElement {
    ClockLabel(s32, s32);
    virtual ~ClockLabel();
    virtual bool Register(TaskManager*);
    virtual DrawTask* TextPass();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    MenuTextLabel periodLabel, hourLabel, minuteLabel;
    Point position;
    f32 depth;
    bool morning;
    u32 hour, minute;
    MenuDrawTask<ClockLabel> task;
    const u8 *am, *pm, *digits;
};
#endif

ClockLabel::ClockLabel(s32 periodFont, s32 numberFont)
    : periodLabel(periodFont), hourLabel(numberFont), minuteLabel(numberFont),
      position(lbl_8034CDF0), depth(500.0f), morning(false), hour(0), minute(0), task(this) {
    periodLabel.SetColors(0x240000ff, labelWhite);
    hourLabel.SetColors(labelWhite, labelBlack);
    minuteLabel.SetColors(labelWhite, labelBlack);
    void* messages = GetMessages();
    am = GetMessageText(messages, 0x41, 0x2f);
    pm = GetMessageText(messages, 0x41, 0x30);
    digits = GetMessageText(messages, 0x41, 0x31);
}

ClockLabel::~ClockLabel() {}
