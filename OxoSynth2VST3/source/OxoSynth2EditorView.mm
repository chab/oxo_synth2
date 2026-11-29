#include "OxoSynth2EditorView.h"

#include "OxoSynth2Controller.h"
#include "EditorCore/OxoSynth2Bridge.h"
#include "pluginterfaces/gui/iplugview.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>

using namespace Steinberg;

namespace oxo {

namespace {
constexpr int kDefaultWidth = 700; // 100 % = SynthPanelView.unitWidth (Synth1 at 150 %)
constexpr int kMinWidth = 525;     // 75 %, the smallest UI size step
NSString *const kWidthKey = @"oxo.synth2.editorWidth";

constexpr double kSettleSeconds = 1.0; // host resizes right after opening are the host's own

int HeightFor(int width) { return (int)std::lround(width * OxoSynth2EditorAspect()); }
double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
} // namespace

OxoSynth2EditorView::OxoSynth2EditorView(OxoSynth2Controller *controller)
    : CPluginView(nullptr), controller_(controller) {
    if (controller_) hooks_ = controller_->MakeHooks();
    // Like the palette: the session's size, else the last one the user
    // picked (NSUserDefaults), pinned to the session.
    const int32_t session = hooks_.editorZoom ? hooks_.editorZoom(hooks_.ctx) : 0;
    int width = kDefaultWidth;
    if (session > 0) {
        width = std::max(kMinWidth, (int)std::lround(double(kDefaultWidth) * session / OXO_EDITOR_ZOOM_100));
    } else {
        const NSInteger saved = [[NSUserDefaults standardUserDefaults] integerForKey:kWidthKey];
        if (saved >= kMinWidth) width = (int)saved;
        if (hooks_.setEditorZoom) hooks_.setEditorZoom(hooks_.ctx, SessionZoom(width));
    }
    rect = ViewRect(0, 0, width, HeightFor(width));
}

int32_t OxoSynth2EditorView::SessionZoom(int width) {
    return (int32_t)std::lround(double(width) * OXO_EDITOR_ZOOM_100 / kDefaultWidth);
}

// A user resize: this instance's size (session) + the user's last one
// (where a new instance starts).
void OxoSynth2EditorView::rememberWidth(int width) {
    [[NSUserDefaults standardUserDefaults] setInteger:width forKey:kWidthKey];
    if (hooks_.setEditorZoom) hooks_.setEditorZoom(hooks_.ctx, SessionZoom(width));
}

OxoSynth2EditorView::~OxoSynth2EditorView() { removedFromParent(); }

tresult PLUGIN_API OxoSynth2EditorView::isPlatformTypeSupported(FIDString type) {
    return type && strcmp(type, kPlatformTypeNSView) == 0 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API OxoSynth2EditorView::checkSizeConstraint(ViewRect *r) {
    if (!r) return kInvalidArgument;
    const int width = std::max(r->getWidth(), kMinWidth);
    r->right = r->left + width;
    r->bottom = r->top + HeightFor(width);
    return kResultTrue;
}

tresult PLUGIN_API OxoSynth2EditorView::onSize(ViewRect *newSize) {
    if (!newSize) return kInvalidArgument;
    const bool changed = newSize->getWidth() != rect.getWidth();
    rect = *newSize;
    // Our menu's resize, or the host's frame dragged once the editor has
    // settled (opening sizes are the host's own; hosts may round ours by a
    // pixel). Other sizes the host imposes change neither.
    if (requestedWidth_ >= 0 && std::abs(requestedWidth_ - rect.getWidth()) <= 1) {
        requestedWidth_ = -1;
        rememberWidth(rect.getWidth());
    } else if (changed && nsView_ && Now() >= settledAt_) {
        rememberWidth(rect.getWidth());
    }
    if (nsView_) {
        NSView *view = (__bridge NSView *)nsView_;
        [view setFrame:NSMakeRect(0, 0, rect.getWidth(), rect.getHeight())];
    }
    return kResultTrue;
}

void OxoSynth2EditorView::attachedToParent() {
    NSView *parent = (__bridge NSView *)systemWindow;
    if (!parent || !controller_ || nsView_) return;
    OxoSynth2Hooks hooks = controller_->MakeHooks();
    void *created = OxoSynth2EditorCreate(&hooks, rect.getWidth(), rect.getHeight(), this, [](void *ctx, double width) {
        static_cast<OxoSynth2EditorView *>(ctx)->requestHostResize(width);
    });
    if (!created) return;
    NSView *view = (__bridge NSView *)created;
    view.frame = parent.bounds;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [parent addSubview:view];
    nsView_ = created;
    settledAt_ = Now() + kSettleSeconds;
}

void OxoSynth2EditorView::removedFromParent() {
    if (nsView_) {
        OxoSynth2EditorRelease(nsView_);
        nsView_ = nullptr;
    }
}

void OxoSynth2EditorView::requestHostResize(double width) {
    if (!plugFrame) return;
    ViewRect r(0, 0, (int32)std::lround(width), 0);
    checkSizeConstraint(&r);
    requestedWidth_ = r.getWidth();
    if (plugFrame->resizeView(this, &r) != kResultOk) requestedWidth_ = -1;
}

} // namespace oxo
