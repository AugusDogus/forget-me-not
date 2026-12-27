#include "dolphin/mtx.h"

struct ScorePosition {
    f32 x, y;
};

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"
typedef MessageLayout ScoreText;
typedef BoardScore ScorePanel;
#else
struct ScoreText {
    virtual ~ScoreText();
    Vec origin, position;
    f32 spacing;
    u32 color, outline, foreground;
    u32 column, count, line;
    f32 glyphWidth, glyphHeight;
    u8 field40[12];

    void SetColor(u32 value) {
        color = value;
        foreground = value;
    }

    void SetPosition(f32 x, f32 y) {
        origin.x = x;
        origin.y = y;
    }
};

struct ScorePanel {
    u8 sprite[0x90];
    f32 depth;
    bool enabled;
    ScoreText text;
    s32 label[2];
    u32 color[2];
    u8 points[2];
    u8 seconds[2];
};
#endif
extern "C" {
extern const ScorePosition boardScorePositions[2] = {{-300.0f, -208.0f}, {120.0f, -208.0f}};
extern const u32 labelBlack;
const u8* GetPersonName(s32);
u8* WriteMessageNumber(u8*, s32);
s32 DrawOutlinedText(ScoreText*, const u8*, u32, u32, u32);

void DrawBoardScoreText(ScorePanel* self) {
    u8 buffer[100];
    int i;
    self->text.origin.z = self->depth - 1.0f;
    for (i = 0; i < 2; ++i) {
        self->text.SetColor(labelBlack);
        self->text.SetPosition(10.0f + boardScorePositions[i].x, 5.0f + boardScorePositions[i].y);
        DrawOutlinedText(&self->text, GetPersonName(self->label[i]), 0, 0, 0);
    }
    for (i = 0; i < 2; ++i) {
        self->text.SetColor(labelBlack);
        int offset = 0;
        if (self->points[i] < 10) {
            self->text.SetPosition(112.0f + boardScorePositions[i].x, 30.0f + boardScorePositions[i].y);
            DrawOutlinedText(&self->text, WriteMessageNumber(buffer, 0), 0, 0, 0);
            ++offset;
        }
        self->text.SetPosition(112.0f + boardScorePositions[i].x + offset * 24,
                               30.0f + boardScorePositions[i].y);
        DrawOutlinedText(&self->text, WriteMessageNumber(buffer, self->points[i]), 0, 0, 0);
    }
    for (i = 0; i < 2; ++i) {
        self->text.SetColor(self->color[i]);
        int offset = 0;
        if (self->seconds[i] < 10) {
            self->text.SetPosition(112.0f + boardScorePositions[i].x, 55.0f + boardScorePositions[i].y);
            DrawOutlinedText(&self->text, WriteMessageNumber(buffer, 0), 0, 0, 0);
            ++offset;
        }
        self->text.SetPosition(112.0f + boardScorePositions[i].x + offset * 24,
                               55.0f + boardScorePositions[i].y);
        DrawOutlinedText(&self->text, WriteMessageNumber(buffer, self->seconds[i]), 0, 0, 0);
    }
}
}
