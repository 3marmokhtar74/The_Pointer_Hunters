#include "GUI.h"
#include "Counter.h"
#include "Customer.h"
#include "Product.h"
#include "SortedProducts.h"
#include "Transaction.h"
#include <iostream>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <string>
#include <cstdio>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")

using namespace Gdiplus;

// Control IDs
enum GuiControlId {
    ID_BTN_PLAY = 1001,
    ID_BTN_PAUSE = 1002,
    ID_BTN_STEP = 1003,
    ID_TRACK_SPEED = 1004,
    ID_TIMER_STEP = 2001
};

// Per-window state (stored via GWLP_USERDATA - NO global variables)
struct GuiWindowState {
    GuiCallbacks callbacks;
    string inputFileName;
    bool isPlaying;
    int stepIntervalMs;
    HWND hwnd;
    HWND btnPlay;
    HWND btnPause;
    HWND btnStep;
    HWND trackSpeed;

    GuiWindowState()
        : isPlaying(false),
          stepIntervalMs(600),
          hwnd(nullptr),
          btnPlay(nullptr),
          btnPause(nullptr),
          btnStep(nullptr),
          trackSpeed(nullptr) {
        callbacks.engineContext = nullptr;
        callbacks.stepFunc = nullptr;
        callbacks.isFinishedFunc = nullptr;
        callbacks.fillViewFunc = nullptr;
    }
};

static wstring toWide(const string& s) {
    if (s.empty()) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (needed <= 0) return L"";
    wchar_t* buf = new wchar_t[needed];
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, buf, needed);
    wstring result(buf);
    delete[] buf;
    return result;
}

static void drawRoundedRect(Graphics& g, float x, float y, float w, float h, float r,
                            const Brush* fill, const Pen* border) {
    GraphicsPath path;
    float d = r * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    if (fill != nullptr) g.FillPath(fill, &path);
    if (border != nullptr) g.DrawPath(border, &path);
}

static void drawTextLeft(Graphics& g, const wstring& text, Font& font, const Brush& brush,
                         float x, float y, float w, float h) {
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentNear);
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    RectF rc(x, y, w, h);
    g.DrawString(text.c_str(), -1, &font, rc, &fmt, &brush);
}

static void drawTextRight(Graphics& g, const wstring& text, Font& font, const Brush& brush,
                          float x, float y, float w, float h) {
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentFar);
    fmt.SetLineAlignment(StringAlignmentCenter);
    RectF rc(x, y, w, h);
    g.DrawString(text.c_str(), -1, &font, rc, &fmt, &brush);
}

// Callback context for drawing regular queue items without copying
struct RegQueueDrawCtx {
    Graphics* g;
    Font* font;
    float x;
    float y;
    float cardW;
    float cardH;
    float maxY;
    int drawn;
    int totalWaiting;
    Brush* cardFill;
    Pen* cardBorder;
    Brush* textBrush;
};

static void drawRegQueueCustomer(Customer* c, void* ctxPtr) {
    RegQueueDrawCtx* ctx = static_cast<RegQueueDrawCtx*>(ctxPtr);
    if (ctx == nullptr || c == nullptr || c->get_status() != waiting) return;
    ctx->totalWaiting++;
    float cy = ctx->y + ctx->drawn * (ctx->cardH + 5.0f);
    if (cy + ctx->cardH > ctx->maxY) return;
    drawRoundedRect(*ctx->g, ctx->x, cy, ctx->cardW, ctx->cardH, 4.0f, ctx->cardFill, ctx->cardBorder);
    wchar_t buf[64];
    swprintf(buf, 64, L"#%d  \u00B7  %d item%s", c->get_id(), c->get_num_items(),
             c->get_num_items() == 1 ? L"" : L"s");
    drawTextLeft(*ctx->g, buf, *ctx->font, *ctx->textBrush, ctx->x + 6.0f, cy, ctx->cardW - 10.0f, ctx->cardH);
    ctx->drawn++;
}

// Callback context for drawing Express priority queue horizontally
struct ExpQueueDrawCtx {
    Graphics* g;
    Font* font;
    float x;
    float y;
    float cardW;
    float cardH;
    float maxX;
    int drawn;
    int totalWaiting;
    Brush* cardFill;
    Pen* cardBorder;
    Brush* textBrush;
};

static void drawExpQueueCustomer(Customer* c, void* ctxPtr) {
    ExpQueueDrawCtx* ctx = static_cast<ExpQueueDrawCtx*>(ctxPtr);
    if (ctx == nullptr || c == nullptr || c->get_status() != waiting) return;
    ctx->totalWaiting++;
    float cx = ctx->x + ctx->drawn * (ctx->cardW + 8.0f);
    if (cx + ctx->cardW > ctx->maxX) return;
    drawRoundedRect(*ctx->g, cx, ctx->y, ctx->cardW, ctx->cardH, 5.0f, ctx->cardFill, ctx->cardBorder);
    wchar_t buf[64];
    swprintf(buf, 64, L"#%d  \u00B7  %d item%s", c->get_id(), c->get_num_items(),
             c->get_num_items() == 1 ? L"" : L"s");
    drawTextLeft(*ctx->g, buf, *ctx->font, *ctx->textBrush, cx + 8.0f, ctx->y, ctx->cardW - 12.0f, ctx->cardH);
    ctx->drawn++;
}

static void renderGui(HWND hwnd, HDC hdc, GuiWindowState* state) {
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;
    if (width <= 0 || height <= 0) return;

    // Double buffer to prevent flicker
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    Graphics g(memDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);

    // Clear background
    SolidBrush bgBrush(Color(255, 245, 247, 250));
    g.FillRectangle(&bgBrush, 0, 0, width, height);

    if (state == nullptr || state->callbacks.fillViewFunc == nullptr) {
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        return;
    }

    GuiView view;
    state->callbacks.fillViewFunc(state->callbacks.engineContext, view);

    // Count waiting / in-service for header strip
    int expWaiting = (view.expressQueue != nullptr) ? view.expressQueue->size() : 0;
    int regWaiting = 0;
    int inServiceCount = 0;
    for (int i = 0; i < view.regCount; i++) {
        if (view.regularCounters[i] != nullptr && view.regularCounters[i]->get_queue() != nullptr) {
            regWaiting += view.regularCounters[i]->get_queue()->size();
        }
        if (view.regState[i] == 1 && view.regCurrent[i] != nullptr) inServiceCount++;
    }
    for (int i = 0; i < view.expCount; i++) {
        if (view.expState[i] == 1 && view.expressCounters[i] != nullptr &&
            view.expressCounters[i]->get_customerToServe() != nullptr) {
            inServiceCount++;
        }
    }

    // Fonts
    FontFamily fontFam(L"Segoe UI");
    Font titleFont(&fontFam, 16, FontStyleBold, UnitPixel);
    Font sectionFont(&fontFam, 13, FontStyleBold, UnitPixel);
    Font bodyFont(&fontFam, 12, FontStyleRegular, UnitPixel);
    Font boldSmall(&fontFam, 11, FontStyleBold, UnitPixel);
    Font smallFont(&fontFam, 11, FontStyleRegular, UnitPixel);
    Font tinyFont(&fontFam, 10, FontStyleBold, UnitPixel);

    // Palette
    SolidBrush headerBrush(Color(255, 62, 155, 184));
    SolidBrush whiteBrush(Color(255, 255, 255, 255));
    SolidBrush panelBrush(Color(255, 255, 255, 255));
    Pen panelBorder(Color(255, 210, 216, 224), 1.0f);
    SolidBrush darkText(Color(255, 38, 46, 56));
    SolidBrush mutedText(Color(255, 110, 120, 132));

    // Status Colors
    SolidBrush freeFill(Color(255, 218, 240, 222));
    Pen freeBorder(Color(255, 92, 165, 108), 1.5f);
    SolidBrush busyFill(Color(255, 249, 232, 200));
    Pen busyBorder(Color(255, 214, 150, 62), 1.5f);
    SolidBrush breakFill(Color(255, 228, 233, 240));
    Pen breakBorder(Color(255, 130, 142, 160), 1.5f);
    SolidBrush closedFill(Color(255, 246, 247, 249));
    Pen closedBorder(Color(255, 188, 195, 205), 1.0f);

    SolidBrush expCardFill(Color(255, 252, 226, 228));
    Pen expCardBorder(Color(255, 212, 102, 112), 1.2f);
    SolidBrush expCardText(Color(255, 150, 48, 56));

    SolidBrush regCardFill(Color(255, 222, 236, 252));
    Pen regCardBorder(Color(255, 96, 142, 206), 1.2f);
    SolidBrush regCardText(Color(255, 42, 86, 150));

    SolidBrush stockOkBrush(Color(255, 112, 190, 142));
    SolidBrush stockLowBrush(Color(255, 238, 148, 56));
    SolidBrush stockOutBrush(Color(255, 214, 68, 62));
    SolidBrush stockTrackBrush(Color(255, 236, 240, 244));

    const float pad = 16.0f;
    float contentW = (float)width - pad * 2.0f;

    // 1. Header Bar
    g.FillRectangle(&headerBrush, 0.0f, 0.0f, (float)width, 46.0f);
    wchar_t titleBuf[160];
    swprintf(titleBuf, 160, L"Supermarket Rush \u2014 Timestep %d%s",
             view.currentTime,
             view.simulationFinished ? L"   [FINISHED]" : L"");
    drawTextLeft(g, titleBuf, titleFont, whiteBrush, pad, 4.0f, contentW - 180.0f, 38.0f);

    if (view.switchModeEnabled) {
        SolidBrush badgeFill(Color(255, 38, 98, 122));
        drawRoundedRect(g, (float)width - pad - 150.0f, 10.0f, 150.0f, 26.0f, 13.0f, &badgeFill, nullptr);
        wchar_t swBuf[64];
        swprintf(swBuf, 64, L"SMART SWITCH (%d)", view.switchedCount);
        drawTextLeft(g, swBuf, tinyFont, whiteBrush, (float)width - pad - 134.0f, 10.0f, 128.0f, 26.0f);
    }

    // 2. Stats Strip
    SolidBrush stripBg(Color(255, 238, 244, 248));
    g.FillRectangle(&stripBg, 0.0f, 46.0f, (float)width, 32.0f);
    wchar_t statsBuf[256];
    swprintf(statsBuf, 256,
             L"Express waiting: %d     Regular waiting: %d     In-Service: %d     Done: %d     Left: %d     Revenue: %d     Rejected units: %d",
             expWaiting, regWaiting, inServiceCount, view.doneCount, view.leftCount, view.revenue, view.rejectedUnits);
    drawTextLeft(g, statsBuf, bodyFont, darkText, pad, 48.0f, contentW, 28.0f);

    // 3. Checkout Counters Panel
    float countersY = 90.0f;
    float countersH = 260.0f;
    drawRoundedRect(g, pad, countersY, contentW, countersH, 8.0f, &panelBrush, &panelBorder);
    drawTextLeft(g, L"Checkout Counters", sectionFont, darkText, pad + 12.0f, countersY + 8.0f, 300.0f, 22.0f);

    int totalCounters = view.expCount + view.regCount;
    if (totalCounters > 0) {
        float gap = 12.0f;
        float availW = contentW - 24.0f - gap * (totalCounters - 1);
        float boxW = availW / totalCounters;
        if (boxW > 220.0f) boxW = 220.0f;
        float boxY = countersY + 36.0f;
        float boxH = 82.0f;

        for (int idx = 0; idx < totalCounters; idx++) {
            float bx = pad + 12.0f + idx * (boxW + gap);
            bool isExpress = (idx < view.expCount);
            int localIdx = isExpress ? idx : (idx - view.expCount);

            int st = isExpress ? view.expState[localIdx] : view.regState[localIdx];
            int breakEnd = isExpress ? view.expBreakEnd[localIdx] : view.regBreakEnd[localIdx];
            int openTime = isExpress ? view.expressCounters[localIdx]->get_open_time()
                                     : view.regularCounters[localIdx]->get_open_time();
            Customer* curCust = isExpress ? view.expressCounters[localIdx]->get_customerToServe()
                                          : view.regCurrent[localIdx];

            Brush* fill = &closedFill;
            Pen* border = &closedBorder;
            wstring statusLine1 = L"NOT OPEN";
            wchar_t statusLine2[64];
            swprintf(statusLine2, 64, L"opens at t = %d", openTime);

            if (st == 1 && curCust != nullptr) {
                fill = &busyFill;
                border = &busyBorder;
                wchar_t tmp[64];
                swprintf(tmp, 64, L"BUSY \u2014 customer %d", curCust->get_id());
                statusLine1 = tmp;
                swprintf(statusLine2, 64, L"until t = %d", curCust->get_finish_time());
            }
            else if (st == 1) {
                fill = &freeFill;
                border = &freeBorder;
                statusLine1 = L"FREE";
                swprintf(statusLine2, 64, L"ready for customer");
            }
            else if (st == 2) {
                fill = &breakFill;
                border = &breakBorder;
                statusLine1 = L"ON BREAK";
                swprintf(statusLine2, 64, L"until t = %d", breakEnd);
            }

            drawRoundedRect(g, bx, boxY, boxW, boxH, 6.0f, fill, border);

            wchar_t cTitle[64];
            swprintf(cTitle, 64, L"Counter %d (%s)", idx + 1, isExpress ? L"Express" : L"Standard");
            drawTextLeft(g, cTitle, boldSmall, darkText, bx + 8.0f, boxY + 6.0f, boxW - 14.0f, 20.0f);
            drawTextLeft(g, statusLine1, boldSmall, darkText, bx + 8.0f, boxY + 30.0f, boxW - 14.0f, 20.0f);
            drawTextLeft(g, statusLine2, smallFont, mutedText, bx + 8.0f, boxY + 50.0f, boxW - 14.0f, 20.0f);

            // Queue under counter
            float qLabelY = boxY + boxH + 10.0f;
            drawTextLeft(g, isExpress ? L"Shared Express" : L"Queue", boldSmall, mutedText,
                         bx + 2.0f, qLabelY, boxW, 18.0f);

            if (isExpress) {
                drawTextLeft(g, L"(see below)", smallFont, mutedText, bx + 2.0f, qLabelY + 20.0f, boxW, 20.0f);
            }
            else {
                RegularCounterQueue* q = view.regularCounters[localIdx]->get_queue();
                if (q == nullptr || q->isEmpty()) {
                    drawTextLeft(g, L"(empty)", smallFont, mutedText, bx + 2.0f, qLabelY + 20.0f, boxW, 20.0f);
                }
                else {
                    RegQueueDrawCtx rctx;
                    rctx.g = &g;
                    rctx.font = &smallFont;
                    rctx.x = bx;
                    rctx.y = qLabelY + 22.0f;
                    rctx.cardW = boxW;
                    rctx.cardH = 22.0f;
                    rctx.maxY = countersY + countersH - 8.0f;
                    rctx.drawn = 0;
                    rctx.totalWaiting = 0;
                    rctx.cardFill = &regCardFill;
                    rctx.cardBorder = &regCardBorder;
                    rctx.textBrush = &regCardText;
                    q->traverseInOrder(drawRegQueueCustomer, &rctx);
                    if (rctx.totalWaiting > rctx.drawn) {
                        wchar_t moreBuf[32];
                        swprintf(moreBuf, 32, L"+%d more...", rctx.totalWaiting - rctx.drawn);
                        drawTextLeft(g, moreBuf, tinyFont, mutedText, bx + 4.0f,
                                     countersY + countersH - 18.0f, boxW, 16.0f);
                    }
                }
            }
        }
    }

    // 4. Express Priority Queue Panel
    float expY = countersY + countersH + 12.0f;
    float expH = 74.0f;
    drawRoundedRect(g, pad, expY, contentW, expH, 8.0f, &panelBrush, &panelBorder);
    drawTextLeft(g, L"Express Priority Queue  (next customer to serve is on the left)",
                 sectionFont, darkText, pad + 12.0f, expY + 8.0f, contentW - 24.0f, 20.0f);

    if (view.expressQueue == nullptr || view.expressQueue->isEmpty()) {
        drawTextLeft(g, L"(empty)", smallFont, mutedText, pad + 14.0f, expY + 34.0f, 200.0f, 26.0f);
    }
    else {
        ExpQueueDrawCtx ectx;
        ectx.g = &g;
        ectx.font = &smallFont;
        ectx.x = pad + 12.0f;
        ectx.y = expY + 34.0f;
        ectx.cardW = 112.0f;
        ectx.cardH = 26.0f;
        ectx.maxX = pad + contentW - 14.0f;
        ectx.drawn = 0;
        ectx.totalWaiting = 0;
        ectx.cardFill = &expCardFill;
        ectx.cardBorder = &expCardBorder;
        ectx.textBrush = &expCardText;
        view.expressQueue->traverse(drawExpQueueCustomer, &ectx);
        if (ectx.totalWaiting == 0) {
            drawTextLeft(g, L"(empty)", smallFont, mutedText, pad + 14.0f, expY + 34.0f, 200.0f, 26.0f);
        }
    }

    // 5. Inventory & Transaction History Side-by-Side
    float midY = expY + expH + 12.0f;
    float footerSpace = 96.0f;
    float midH = (float)height - midY - footerSpace;
    if (midH < 120.0f) midH = 120.0f;

    float leftPanelW = (contentW - 12.0f) * 0.56f;
    float rightPanelX = pad + leftPanelW + 12.0f;
    float rightPanelW = contentW - leftPanelW - 12.0f;

    // 5a. Inventory Panel
    drawRoundedRect(g, pad, midY, leftPanelW, midH, 8.0f, &panelBrush, &panelBorder);
    drawTextLeft(g, L"Inventory", sectionFont, darkText, pad + 12.0f, midY + 8.0f, 200.0f, 22.0f);

    if (view.products != nullptr) {
        int pSize = view.products->Size();
        if (pSize > 0) {
            itemsToSort** arr = new itemsToSort*[pSize];
            view.products->ArrayTransform(arr, pSize);
            int maxStock = 100;
            for (int i = 0; i < pSize; i++) {
                if (arr[i] != nullptr && arr[i]->get_product() != nullptr) {
                    int s = arr[i]->get_product()->get_stock();
                    if (s > maxStock) maxStock = s;
                }
            }
            float rowH = 24.0f;
            float startY = midY + 36.0f;
            float barX = pad + 115.0f;
            float barMaxW = leftPanelW - 210.0f;
            if (barMaxW < 60.0f) barMaxW = 60.0f;

            for (int i = 0; i < pSize; i++) {
                float ry = startY + i * rowH;
                if (ry + rowH > midY + midH - 6.0f) break;
                if (arr[i] == nullptr || arr[i]->get_product() == nullptr) continue;
                Product* p = arr[i]->get_product();
                int stock = p->get_stock();

                wstring pName = toWide(p->get_name());
                drawTextLeft(g, pName, boldSmall, darkText, pad + 12.0f, ry, 98.0f, rowH);

                // Bar background
                drawRoundedRect(g, barX, ry + 5.0f, barMaxW, 13.0f, 4.0f, &stockTrackBrush, nullptr);

                Brush* barBrush = &stockOkBrush;
                wstring flag = L"";
                Brush* flagBrush = &mutedText;
                if (stock == 0) {
                    barBrush = &stockOutBrush;
                    flag = L"OUT";
                    flagBrush = &stockOutBrush;
                }
                else if (stock <= view.lowStockLimit) {
                    barBrush = &stockLowBrush;
                    flag = L"LOW";
                    flagBrush = &stockLowBrush;
                }

                float fillW = (barMaxW * (float)stock) / (float)maxStock;
                if (stock > 0 && fillW < 6.0f) fillW = 6.0f;
                if (fillW > 0.0f) {
                    drawRoundedRect(g, barX, ry + 5.0f, fillW, 13.0f, 4.0f, barBrush, nullptr);
                }

                wchar_t sBuf[32];
                swprintf(sBuf, 32, L"%d", stock);
                drawTextRight(g, sBuf, boldSmall, darkText, barX + barMaxW + 4.0f, ry, 34.0f, rowH);
                if (!flag.empty()) {
                    drawTextLeft(g, flag, tinyFont, *flagBrush, barX + barMaxW + 44.0f, ry, 42.0f, rowH);
                }
            }
            delete[] arr;
        }
    }

    // 5b. Transaction History Panel (latest first)
    drawRoundedRect(g, rightPanelX, midY, rightPanelW, midH, 8.0f, &panelBrush, &panelBorder);
    drawTextLeft(g, L"Transaction History  (latest first)", sectionFont, darkText,
                 rightPanelX + 12.0f, midY + 8.0f, rightPanelW - 24.0f, 22.0f);

    if (view.transactions == nullptr || view.transactions->isEmpty()) {
        drawTextLeft(g, L"(no completed transactions yet)", smallFont, mutedText,
                     rightPanelX + 12.0f, midY + 38.0f, rightPanelW - 24.0f, 24.0f);
    }
    else {
        Transaction* curr = view.transactions->get_tail();
        float ty = midY + 36.0f;
        float rowH = 26.0f;
        while (curr != nullptr && ty + rowH <= midY + midH - 6.0f) {
            bool isUndone = (curr->getStatus() == "Undone");
            SolidBrush rowBg(isUndone ? Color(255, 252, 234, 234) : Color(255, 246, 248, 251));
            drawRoundedRect(g, rightPanelX + 10.0f, ty, rightPanelW - 20.0f, rowH - 3.0f, 4.0f, &rowBg, nullptr);

            wchar_t tBuf[96];
            swprintf(tBuf, 96, L"T%d   cust %d \u00B7 C%d",
                     curr->getTransactionNo(), curr->getCustomerID(), curr->getCounterID() + 1);
            drawTextLeft(g, tBuf, boldSmall, darkText,
                         rightPanelX + 16.0f, ty, rightPanelW - 135.0f, rowH - 3.0f);

            wchar_t billBuf[64];
            if (isUndone) {
                swprintf(billBuf, 64, L"UNDONE (%d)", (int)curr->getBill());
                drawTextRight(g, billBuf, tinyFont, stockOutBrush,
                              rightPanelX + rightPanelW - 125.0f, ty, 108.0f, rowH - 3.0f);
            }
            else {
                swprintf(billBuf, 64, L"total %d", (int)curr->getBill());
                drawTextRight(g, billBuf, boldSmall, darkText,
                              rightPanelX + rightPanelW - 115.0f, ty, 98.0f, rowH - 3.0f);
            }

            ty += rowH;
            curr = curr->prev;
        }
    }

    // 6. Legend Bar
    float legY = midY + midH + 8.0f;
    drawRoundedRect(g, pad, legY, contentW, 30.0f, 6.0f, &panelBrush, &panelBorder);

    struct LegendItem {
        const wchar_t* label;
        Brush* fill;
        Pen* border;
    };
    LegendItem items[] = {
        { L"Free", &freeFill, &freeBorder },
        { L"Busy", &busyFill, &busyBorder },
        { L"On break", &breakFill, &breakBorder },
        { L"Not open", &closedFill, &closedBorder },
        { L"Express customer", &expCardFill, &expCardBorder },
        { L"Regular customer", &regCardFill, &regCardBorder },
        { L"Low stock", &stockLowBrush, nullptr },
        { L"Out of stock", &stockOutBrush, nullptr }
    };
    float lx = pad + 12.0f;
    for (int i = 0; i < 8; i++) {
        RectF sw(lx, legY + 9.0f, 12.0f, 12.0f);
        g.FillRectangle(items[i].fill, sw);
        if (items[i].border != nullptr) {
            g.DrawRectangle(items[i].border, sw);
        }
        float lw = (i == 4 || i == 5) ? 102.0f : 72.0f;
        drawTextLeft(g, items[i].label, smallFont, darkText, lx + 17.0f, legY, lw, 30.0f);
        lx += lw + 20.0f;
    }

    // 7. Speed label next to Win32 Trackbar
    wchar_t spdBuf[48];
    swprintf(spdBuf, 48, L"Speed: %d ms/step", state->stepIntervalMs);
    drawTextLeft(g, spdBuf, boldSmall, darkText, 305.0f, (float)height - 40.0f, 140.0f, 26.0f);

    // Blit to screen
    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static void layoutControls(HWND hwnd, GuiWindowState* state) {
    if (state == nullptr) return;
    RECT rc;
    GetClientRect(hwnd, &rc);
    int y = rc.bottom - 42;
    MoveWindow(state->btnPlay, 16, y, 80, 30, TRUE);
    MoveWindow(state->btnPause, 104, y, 80, 30, TRUE);
    MoveWindow(state->btnStep, 192, y, 80, 30, TRUE);
    MoveWindow(state->trackSpeed, 430, y, 220, 30, TRUE);
}

static void performSingleStep(GuiWindowState* state) {
    if (state == nullptr || state->callbacks.stepFunc == nullptr || state->callbacks.isFinishedFunc == nullptr) return;
    if (!state->callbacks.isFinishedFunc(state->callbacks.engineContext)) {
        state->callbacks.stepFunc(state->callbacks.engineContext);
    }
    if (state->callbacks.isFinishedFunc(state->callbacks.engineContext)) {
        state->isPlaying = false;
        KillTimer(state->hwnd, ID_TIMER_STEP);
    }
    InvalidateRect(state->hwnd, nullptr, FALSE);
}

static LRESULT CALLBACK GuiWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GuiWindowState* state = reinterpret_cast<GuiWindowState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        state = reinterpret_cast<GuiWindowState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        state->hwnd = hwnd;

        state->btnPlay = CreateWindowW(L"BUTTON", L"Play",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 16, 650, 80, 30,
            hwnd, (HMENU)ID_BTN_PLAY, cs->hInstance, nullptr);
        state->btnPause = CreateWindowW(L"BUTTON", L"Pause",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 104, 650, 80, 30,
            hwnd, (HMENU)ID_BTN_PAUSE, cs->hInstance, nullptr);
        state->btnStep = CreateWindowW(L"BUTTON", L"Step",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 192, 650, 80, 30,
            hwnd, (HMENU)ID_BTN_STEP, cs->hInstance, nullptr);
        state->trackSpeed = CreateWindowW(TRACKBAR_CLASSW, L"",
            WS_VISIBLE | WS_CHILD | TBS_HORZ | TBS_AUTOTICKS, 430, 650, 220, 30,
            hwnd, (HMENU)ID_TRACK_SPEED, cs->hInstance, nullptr);

        SendMessageW(state->trackSpeed, TBM_SETRANGE, TRUE, MAKELONG(100, 1500));
        SendMessageW(state->trackSpeed, TBM_SETTICFREQ, 200, 0);
        SendMessageW(state->trackSpeed, TBM_SETPOS, TRUE, state->stepIntervalMs);

        layoutControls(hwnd, state);
        return 0;
    }
    case WM_SIZE:
        layoutControls(hwnd, state);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_HSCROLL:
        if (state != nullptr && (HWND)lParam == state->trackSpeed) {
            int pos = (int)SendMessageW(state->trackSpeed, TBM_GETPOS, 0, 0);
            if (pos < 100) pos = 100;
            if (pos > 1500) pos = 1500;
            state->stepIntervalMs = pos;
            if (state->isPlaying) {
                SetTimer(hwnd, ID_TIMER_STEP, (UINT)state->stepIntervalMs, nullptr);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_COMMAND:
        if (state != nullptr) {
            int id = LOWORD(wParam);
            if (id == ID_BTN_PLAY) {
                if (!state->callbacks.isFinishedFunc(state->callbacks.engineContext)) {
                    state->isPlaying = true;
                    SetTimer(hwnd, ID_TIMER_STEP, (UINT)state->stepIntervalMs, nullptr);
                }
            }
            else if (id == ID_BTN_PAUSE) {
                state->isPlaying = false;
                KillTimer(hwnd, ID_TIMER_STEP);
            }
            else if (id == ID_BTN_STEP) {
                state->isPlaying = false;
                KillTimer(hwnd, ID_TIMER_STEP);
                performSingleStep(state);
            }
        }
        return 0;

    case WM_TIMER:
        if (wParam == ID_TIMER_STEP && state != nullptr && state->isPlaying) {
            performSingleStep(state);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        renderGui(hwnd, hdc, state);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1; // Double buffered

    case WM_DESTROY:
        if (state != nullptr) {
            KillTimer(hwnd, ID_TIMER_STEP);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool runSimulationGUI(const GuiCallbacks& callbacks, const string& inputFileName) {
    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);

    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    if (GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Ok) {
        cout << "Failed to initialize Windows GDI+." << endl;
        return false;
    }

    HINSTANCE hInstance = GetModuleHandleW(nullptr);
    const wchar_t* className = L"SupermarketRushGuiWindow";

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = GuiWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassExW(&wc);

    GuiWindowState state;
    state.callbacks = callbacks;
    state.inputFileName = inputFileName;

    wstring winTitle = L"Supermarket Rush GUI \u2014 " + toWide(inputFileName);
    HWND hwnd = CreateWindowExW(
        0, className, winTitle.c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1140, 740,
        nullptr, nullptr, hInstance, &state);

    if (hwnd == nullptr) {
        GdiplusShutdown(gdiplusToken);
        cout << "Failed to create GUI window." << endl;
        return false;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // If user closed window before simulation finished, finish silently so output.txt is always complete
    if (state.callbacks.isFinishedFunc != nullptr && state.callbacks.stepFunc != nullptr) {
        while (!state.callbacks.isFinishedFunc(state.callbacks.engineContext)) {
            state.callbacks.stepFunc(state.callbacks.engineContext);
        }
    }

    GdiplusShutdown(gdiplusToken);
    return true;
}

#else

bool runSimulationGUI(const GuiCallbacks& callbacks, const string& inputFileName) {
    (void)callbacks;
    (void)inputFileName;
    cout << "GUI mode uses Windows GDI+ and must be compiled/run on Windows (Visual Studio 2022)." << endl;
    cout << "Running in Silent Console Mode instead so output.txt is still generated." << endl;
    return false;
}

#endif
