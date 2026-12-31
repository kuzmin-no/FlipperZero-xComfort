#include "xc_history.h"

void xc_history_reset(XcHistory* history) {
    history->start = 0;
    history->count = 0;
    history->index = 0;
}

const XcFrame* xc_history_get(const XcHistory* history, size_t position) {
    if(position >= history->count) return NULL;
    return &history->frames[(history->start + position) % XC_HISTORY_FRAMES];
}

bool xc_history_add(XcHistory* history, const XcFrame* frame) {
    const bool follow = !history->count || history->index == history->count - 1;
    bool moved = false;

    if(history->count == XC_HISTORY_FRAMES) {
        history->start = (history->start + 1) % XC_HISTORY_FRAMES;
        history->count--;
        if(history->index > 0) {
            history->index--;
        } else {
            moved = true;
        }
    }
    history->frames[(history->start + history->count) % XC_HISTORY_FRAMES] = *frame;
    history->count++;

    if(follow) {
        history->index = history->count - 1;
        moved = true;
    }
    return moved;
}
