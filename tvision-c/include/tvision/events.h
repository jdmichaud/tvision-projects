#ifndef TVISION_EVENTS_H
#define TVISION_EVENTS_H

#include <tvision/ttypes.h>
#include <tvision/tkeys.h>

/* Event codes */
enum {
    evMouseDown  = 0x0001,
    evMouseUp    = 0x0002,
    evMouseMove  = 0x0004,
    evMouseAuto  = 0x0008,
    evMouseWheel = 0x0020,
    evKeyDown    = 0x0010,
    evCommand    = 0x0100,
    evBroadcast  = 0x0200
};

/* Event masks */
enum {
    evNothing  = 0x0000,
    evMouse    = 0x002f,
    evKeyboard = 0x0010,
    evMessage  = 0xFF00
};

/* Mouse button state masks */
enum {
    mbLeftButton   = 0x01,
    mbRightButton  = 0x02,
    mbMiddleButton = 0x04
};

/* Mouse wheel state masks */
enum {
    mwUp    = 0x01,
    mwDown  = 0x02,
    mwLeft  = 0x04,
    mwRight = 0x08
};

/* Mouse event flags */
enum {
    meMouseMoved  = 0x01,
    meDoubleClick = 0x02,
    meTripleClick = 0x04
};

/* MouseEventType */
typedef struct MouseEventType {
    TPoint where;
    ushort eventFlags;
    ushort controlKeyState;
    uchar buttons;
    uchar wheel;
} MouseEventType;

/* CharScanType (aliasing with keyCode) */
typedef struct CharScanType {
    uchar charCode;
    uchar scanCode;
} CharScanType;

/* KeyDownEvent */
typedef struct KeyDownEvent {
    union {
        ushort keyCode;
        CharScanType charScan;
    };
    ushort controlKeyState;
    char text[maxCharSize]; /* NOT null-terminated */
    uchar textLength;
} KeyDownEvent;

static inline TStringView keydown_get_text(const KeyDownEvent *kd) {
    return tv_svn(kd->text, kd->textLength);
}

/* MessageEvent */
typedef struct MessageEvent {
    ushort command;
    union {
        void *infoPtr;
        int32_t infoLong;
        ushort infoWord;
        short infoInt;
        uchar infoByte;
        char infoChar;
    };
} MessageEvent;

/* TEvent */
typedef struct TEvent {
    ushort what;
    union {
        MouseEventType mouse;
        KeyDownEvent keyDown;
        MessageEvent message;
    };
} TEvent;

#endif /* TVISION_EVENTS_H */
