import SwiftUI
#if os(macOS)
import AppKit
#endif

/// Synth1's panel palette and widget vocabulary, redrawn (khaki panel, black
/// knobs, dark buttons with LEDs, red radio LEDs, cyan value displays).
/// Instance members come from the instance's palette (`SynthModel.palette`,
/// menu > Themes…), handed down as `\.theme` by the panel root; statics are
/// fixed colours / fonts.
struct Theme {
    private let p: ThemePalette
    private let hw: ThemePalette
    let skin: SynthSkin
    init(_ palette: ThemePalette, skin: SynthSkin = .classic2D) {
        p = palette
        hw = palette.hardware
        self.skin = skin
    }
    var isHardware: Bool { skin == .hardware3D }
    /// The palette in effect for the active skin: the user's own 13 colours
    /// in 2D, the derived rack-hardware palette in 3D.
    var palette: ThemePalette { isHardware ? hw : p }

    var panel: Color { palette[.panel].color }
    var header: Color { palette[.header].color }
    var headerText: Color { palette[.headerText].color }
    var ink: Color { palette[.label].color }
    var dimInk: Color { palette[.label].color.opacity(isHardware ? 0.82 : 0.7) }
    var edge: Color { isHardware ? palette[.panel].scaled(0.42) : p[.panel].scaled(0.36) }
    var knobBody: Color { palette[.knobBody].color }
    var knobDial: Color { palette[.knobDial].color }
    /// Radial gradient colour (upper-left highlight fading into body).
    var knobGradient: Color { palette[.knobGradient].color }
    var knobRim: Color { isHardware ? palette[.knobGradient].mixed(RGB(r8: 152, g8: 156, b8: 162), 0.35).color
                                    : p[.panel].scaled(0.5) }
    var knobTicks: Color { palette[.label].color.opacity(isHardware ? 0.72 : 0.3) }
    var button: Color { palette[.button].color }
    static let buttonText = Color(white: 0.93)
    var ledOn: Color { palette[.led].color }
    var ledOff: Color { palette[.led].scaled(isHardware ? 0.28 : 0.3) }
    var radioOn: Color { palette[.radio].color }
    var radioOff: Color { palette[.radio].scaled(isHardware ? 0.4 : 0.42) }
    var displayText: Color { palette[.displayText].color }
    var lcdTop: Color { palette[.displayTop].color }
    var lcdBottom: Color { palette[.displayBottom].color }
    var display: Color { isHardware ? palette[.displayBottom].mixed(RGB.black, 0.35).color : p[.displayBottom].color }
    var displayFill: LinearGradient { LinearGradient(colors: [lcdTop, lcdBottom], startPoint: .top, endPoint: .bottom) }
    static let lcdText = Color(red: 0.88, green: 1.0, blue: 1.0)
    var waveOn: Color { palette[.displayText].color }
    static let red = Color(red: 0.68, green: 0.06, blue: 0.05)
    static let learn = Color(red: 0.35, green: 0.65, blue: 0.91)

    // MARK: 3D rack hardware surface colours (derived from `palette`)

    var hwBackdropTop: Color { palette[.panel].mixed(RGB(r8: 72, g8: 76, b8: 82), 0.35).color }
    var hwBackdropMid: Color { palette[.panel].mixed(RGB(r8: 40, g8: 43, b8: 47), 0.45).color }
    var hwBackdropBottom: Color { palette[.panel].multiplied(0.62).mixed(RGB(r8: 18, g8: 20, b8: 23), 0.5).color }
    var hwPlateTop: Color { palette[.panel].mixed(RGB(r8: 58, g8: 62, b8: 68), 0.6).color }
    var hwPlateMid: Color { palette[.panel].mixed(RGB(r8: 38, g8: 41, b8: 46), 0.6).color }
    var hwPlateBottom: Color { palette[.panel].multiplied(0.55).mixed(RGB(r8: 18, g8: 19, b8: 22), 0.5).color }
    var hwRailTop: Color { palette[.panel].mixed(RGB(r8: 104, g8: 108, b8: 114), 0.6).color }
    var hwRailBottom: Color { palette[.panel].mixed(RGB(r8: 38, g8: 41, b8: 46), 0.6).color }
    var hwRailLow: Color { palette[.panel].mixed(RGB(r8: 26, g8: 28, b8: 31), 0.6).color }
    var hwRailLowHi: Color { palette[.panel].mixed(RGB(r8: 72, g8: 75, b8: 81), 0.6).color }
    var hwScrewHi: Color { palette[.panel].mixed(RGB(r8: 205, g8: 209, b8: 213), 0.82).color }
    var hwScrew: Color { palette[.panel].mixed(RGB(r8: 104, g8: 108, b8: 114), 0.7).color }
    var hwScrewLo: Color { palette[.panel].multiplied(0.75).mixed(RGB(r8: 36, g8: 39, b8: 44), 0.6).color }
    var hwCollarHi: Color { palette[.knobGradient].mixed(RGB(r8: 166, g8: 170, b8: 176), 0.55).color }
    var hwCollar: Color { palette[.knobGradient].mixed(RGB(r8: 88, g8: 92, b8: 98), 0.55).color }
    var hwCollarLo: Color { palette[.knobBody].mixed(RGB(r8: 24, g8: 26, b8: 30), 0.5).color }
    var hwCollarMid: Color { palette[.knobGradient].mixed(RGB(r8: 112, g8: 116, b8: 122), 0.5).color }
    var hwKnobBodyHi: Color { palette[.knobGradient].mixed(RGB(r8: 98, g8: 102, b8: 110), 0.45).color }
    var hwKnobBody: Color { palette[.knobBody].mixed(RGB(r8: 40, g8: 42, b8: 46), 0.35).color }
    var hwKnobBodyLo: Color { palette[.knobBody].mixed(RGB(r8: 12, g8: 13, b8: 15), 0.5).color }
    var hwBezelTop: Color { palette[.knobGradient].mixed(RGB(r8: 84, g8: 88, b8: 94), 0.55).color }
    var hwBezelMid: Color { palette[.panel].multiplied(0.72).mixed(RGB(r8: 26, g8: 28, b8: 32), 0.5).color }
    var hwBezelBottom: Color { palette[.knobGradient].mixed(RGB(r8: 56, g8: 60, b8: 65), 0.55).color }
    var hwSectionTop: Color { palette[.panel].mixed(RGB(r8: 44, g8: 48, b8: 53), 0.55).color }
    var hwSectionBottom: Color { palette[.panel].multiplied(0.78).mixed(RGB(r8: 22, g8: 24, b8: 28), 0.5).color }
    var hwHeaderTop: Color { palette[.header].multiplied(0.75).mixed(RGB(r8: 24, g8: 26, b8: 30), 0.5).color }
    var hwHeaderBottom: Color { palette[.header].multiplied(0.5).mixed(RGB(r8: 11, g8: 12, b8: 15), 0.55).color }
    var hwKeyOnTop: Color { palette[.displayText].multiplied(0.48).mixed(RGB(r8: 48, g8: 30, b8: 12), 0.35).color }
    var hwKeyOnBottom: Color { palette[.displayText].multiplied(0.25).mixed(RGB(r8: 22, g8: 14, b8: 6), 0.35).color }
    var hwKeyOffTop: Color { palette[.panel].mixed(RGB(r8: 66, g8: 70, b8: 76), 0.55).color }
    var hwKeyOffBottom: Color { palette[.panel].multiplied(0.72).mixed(RGB(r8: 20, g8: 22, b8: 26), 0.5).color }
    var hwKeyOnInk: Color { palette[.displayText].mixed(RGB(r8: 255, g8: 228, b8: 170), 0.45).color }
    var hwKeyOnStroke: Color { palette[.displayText].mixed(RGB(r8: 255, g8: 190, b8: 96), 0.45).color }
    var hwKeyOffInk: Color { palette[.label].mixed(RGB(r8: 170, g8: 170, b8: 170), 0.35).color }
    var hwKeyFace: Color { palette[.panel].mixed(RGB(r8: 46, g8: 49, b8: 54), 0.55).color }
    var hwKnobLabel: Color { palette[.label].color }
    var hwBadgeOn: Color { palette[.knobBody].mixed(RGB(r8: 26, g8: 29, b8: 32), 0.5).color }
    var hwBadgeOff: Color { palette[.panel].mixed(RGB(r8: 66, g8: 70, b8: 76), 0.55).color }
    var hwBadgeOnInk: Color { palette[.displayText].color }
    var hwBadgeOffInk: Color { palette[.label].color.opacity(0.45) }
    var hwWaveFace: Color { hwKeyFace }
    var hwWaveInk: Color { palette[.label].mixed(RGB(r8: 205, g8: 200, b8: 185), 0.4).color }
    var hwWaveOnFace: Color { palette[.displayText].multiplied(0.42).mixed(RGB(r8: 44, g8: 33, b8: 19), 0.3).color }
    var hwWaveOnInk: Color { palette[.displayText].mixed(RGB(r8: 255, g8: 179, b8: 71), 0.4).color }
    var hwWoodLo: Color { RGB(r8: 72, g8: 40, b8: 20).mixed(palette[.panel], 0.16).color }
    var hwWoodMid: Color { RGB(r8: 152, g8: 93, b8: 45).mixed(palette[.panel], 0.16).color }
}

extension Color {
    static func hw(_ r: Double, _ g: Double, _ b: Double, _ a: Double = 1) -> Color {
        Color(.sRGB, red: r / 255, green: g / 255, blue: b / 255, opacity: a)
    }
}

private struct ThemeKey: EnvironmentKey {
    static let defaultValue = Theme(.synth2)
}

/// The panel's live scale (view points per design point, 1 = 100 %). Set
/// once by `SynthPanelView.panel(scale:)`; every size and font the panel
/// draws multiplies by it, so text is laid out at the FINAL size and stays
/// crisp (a `.scaleEffect` would rasterise at design size and upsample).
private struct ScaleKey: EnvironmentKey {
    static let defaultValue: CGFloat = 1
}

extension EnvironmentValues {
    var theme: Theme {
        get { self[ThemeKey.self] }
        set { self[ThemeKey.self] = newValue }
    }

    var scale: CGFloat {
        get { self[ScaleKey.self] }
        set { self[ScaleKey.self] = newValue }
    }
}

/// A text style at the panel's scale (see `\.scale`).
private struct ScaledFont: ViewModifier {
    @Environment(\.scale) private var scale
    let size: CGFloat
    let weight: Font.Weight
    let design: Font.Design

    func body(content: Content) -> some View {
        content.font(.system(size: size * scale, weight: weight, design: design))
    }
}

/// A height in design points at the panel's scale (see `\.scale`).
private struct ScaledHeight: ViewModifier {
    @Environment(\.scale) private var scale
    let height: CGFloat

    func body(content: Content) -> some View {
        content.frame(height: height * scale)
    }
}

/// A `.frame(width:height:)` in design points, at the panel's scale.
private struct ScaledFrame: ViewModifier {
    @Environment(\.scale) private var scale
    let width: CGFloat
    let height: CGFloat

    func body(content: Content) -> some View {
        content.frame(width: width * scale, height: height * scale)
    }
}

extension View {
    /// `.frame(width:height:)` in design points, scaled to the live UI size.
    func scaleForPanel(_ width: CGFloat, _ height: CGFloat) -> some View {
        modifier(ScaledFrame(width: width, height: height))
    }

    /// `.oxoFont()` in design points, scaled to the live UI size.
    func oxoFont(_ size: CGFloat, _ weight: Font.Weight = .regular, design: Font.Design = .default) -> some View {
        modifier(ScaledFont(size: size, weight: weight, design: design))
    }

    /// `.frame(height:)` in design points, scaled to the live UI size.
    func oxoHeight(_ height: CGFloat) -> some View {
        modifier(ScaledHeight(height: height))
    }
}

private func shiftHeld() -> Bool {
    #if os(macOS)
    return NSEvent.modifierFlags.contains(.shift)
    #else
    return false
    #endif
}

// MARK: - MIDI learn hotspots

/// In learn mode a control stops taking input and wears a hotspot instead
/// (Oxo Simple's look): dim border = not learned, bright 2 pt border = armed
/// and waiting for a CC, learn-colour fill + CC badge = learned. Tap arms,
/// double-tap unlearns.
private struct Learnable: ViewModifier {
    @ObservedObject var model: SynthModel
    let id: Int
    /// This control's last arming press.
    @State private var lastPress: Date?
    @State private var pressing = false

    private static var doubleClickInterval: TimeInterval {
        #if os(macOS)
        return NSEvent.doubleClickInterval
        #else
        return 0.35
        #endif
    }

    func body(content: Content) -> some View {
        content
            .allowsHitTesting(!model.learnActive)
            .overlay {
                if model.learnActive && id < SynthModel.paramCount {
                    let cc = model.learnTable[id]
                    let selected = model.learnSelection == id
                    ZStack {
                        RoundedRectangle(cornerRadius: 4).fill(cc != 0 ? Theme.learn.opacity(0.4) : Color.clear)
                        RoundedRectangle(cornerRadius: 4)
                            .strokeBorder(Theme.learn.opacity(selected ? 1 : 0.6), lineWidth: selected ? 2 : 1)
                        if cc != 0 {
                            Text("\(cc)").oxoFont(9, .bold).foregroundColor(.white)
                                .padding(.horizontal, 3).padding(.vertical, 1)
                                .background(RoundedRectangle(cornerRadius: 2.4).fill(Theme.learn)
                                    .overlay(RoundedRectangle(cornerRadius: 2.4).strokeBorder(.white.opacity(0.75), lineWidth: 1)))
                        }
                    }
                    .padding(-3)
                    .contentShape(Rectangle())
                    .gesture(DragGesture(minimumDistance: 0)
                        .onChanged { _ in
                            guard !pressing else { return }
                            pressing = true
                            press()
                        }
                        .onEnded { _ in pressing = false })
                }
            }
    }

    private func press() {
        let now = Date()
        model.learnSelect(id)
        if let last = lastPress, now.timeIntervalSince(last) < Self.doubleClickInterval {
            lastPress = nil
            model.learnUnlearn(id)
        } else {
            lastPress = now
        }
    }
}

extension View {
    func learnable(_ model: SynthModel, _ id: Int) -> some View { modifier(Learnable(model: model, id: id)) }

    /// Wheel over a stepped control (displays, radios): 33 pt per step.
    func displayWheel(_ model: SynthModel, _ id: Int, remainder: Binding<Double>, enabled: Bool = true) -> some View {
        #if os(macOS)
        return onMouseWheel { event in
            guard enabled, !model.showBrowser, !model.learnActive else { return false }
            var r = remainder.wrappedValue
            let steps = WheelFeel.displaySteps(deltaY: Double(event.deviceDeltaY), remainder: &r)
            remainder.wrappedValue = r
            model.wheel(id, steps: steps)
            return true
        }
        #else
        return self
        #endif
    }
}

// MARK: - Knob

struct KnobView: View {
    /// Bipolar knobs: native value of the "zero" position.
    static let centres: [Int: Int] = [2: 64, 3: 64, 9: 0, 11: 64, 21: 64, 50: 64, 51: 64, 55: 64, 60: 64, 62: 64,
                                      72: 64, 83: 64, 84: 64, 85: 24, 90: 64, 98: 64]
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let id: Int
    let label: String
    var size: CGFloat = 24
    @Environment(\.scale) private var scale
    @State private var dragStart: Int?
    @State private var dragAccum: CGFloat = 0
    @State private var lastY: CGFloat = 0
    /// A double-tap reset landed during this touch: the drag's later changes
    /// (finger jitter, touch-up) must not put the old value back (iPad).
    @State private var resetHeld = false
    @State private var wheelRemainder: Double = 0

    var body: some View {
        let r = model.host.range(id)
        let v = model.values[id]
        let frac = Double(v - r.min) / Double(max(1, r.max - r.min))
        VStack(spacing: 1 * scale) {
            Group {
                if theme.isHardware {
                    HardwareKnobFace(theme: theme, size: size, frac: frac)
                } else {
                    KnobFace(theme: theme, size: size, frac: frac)
                }
            }
                .contentShape(Circle().scale(1.3))
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { g in
                    guard !resetHeld else { return }
                    // The live value, not the body's `v`: right after a
                    // double-tap reset the closure may still hold the old one.
                    let current = model.values[id]
                    if dragStart == nil {
                        dragStart = current
                        dragAccum = 0
                        lastY = g.translation.height
                        model.begin(id)
                        model.show(id)
                    }
                    let dy = lastY - g.translation.height
                    lastY = g.translation.height
                    let span = CGFloat(max(1, r.max - r.min))
                    dragAccum += dy * span / (shiftHeld() ? 900 : 180)
                    model.set(id, (dragStart ?? current) + Int(dragAccum.rounded()))
                }
                .onEnded { _ in
                    dragStart = nil
                    resetHeld = false
                    model.end(id)
                })
            .simultaneousGesture(TapGesture(count: 2).onEnded {
                model.setOnce(id, r.def)
                if dragStart != nil { resetHeld = true }
            })
            #if os(macOS)
            .onMouseWheel { event in
                guard !model.showBrowser, !model.learnActive else { return false }
                let steps = WheelFeel.knobSteps(deltaY: Double(event.deviceDeltaY), span: r.max - r.min,
                                                shift: event.modifierFlags.contains(.shift), remainder: &wheelRemainder)
                model.wheel(id, steps: steps)
                return true
            }
            #endif
            Text(label).oxoFont(9.5, .medium).foregroundColor(theme.ink).lineLimit(1).fixedSize()
                .frame(height: 12 * scale)
        }
        .learnable(model, id)
    }
}

// MARK: - Flat drawing

/// ONE `Canvas` per widget. SwiftUI `.blur` / `.shadow` each become a live
/// CoreAnimation filter on their own layer (even with a clear colour);
/// Logic's out-of-process editor host composites all of them again on every
/// panel change (the voice grid while playing), so Logic's own UI lagged.
/// `Canvas`'s `GraphicsContext` filters rasterise with the widget instead.
/// `bleed` = room the glow may draw past the frame on each side; `draw`
/// receives the frame's own rect.
struct FlatCanvas: View {
    let bleed: CGFloat
    let draw: (inout GraphicsContext, CGRect) -> Void

    var body: some View {
        Canvas { ctx, size in
            draw(&ctx, CGRect(origin: .zero, size: size).insetBy(dx: bleed, dy: bleed))
        }
        .padding(-bleed)
    }
}

extension GraphicsContext {
    /// SwiftUI's `.shadow(color:radius:)` glow under `path`.
    func glow(_ path: Path, _ color: Color, radius: CGFloat) {
        var g = self
        g.addFilter(.shadow(color: color, radius: radius))
        g.fill(path, with: .color(color))
    }

    /// `strokeBorder` for a rounded rectangle: the line sits inside `r`.
    func strokeBorder(_ r: CGRect, cornerRadius: CGFloat, _ color: Color, lineWidth: CGFloat) {
        let h = lineWidth / 2
        stroke(Path(roundedRect: r.insetBy(dx: h, dy: h), cornerRadius: max(0, cornerRadius - h)),
               with: .color(color), lineWidth: lineWidth)
    }
}

/// Knob body + tick ring + pointer, in ONE Canvas (see FlatCanvas):
/// the body's shadow and the rim's blur would otherwise be live layers.
private struct KnobFace: View {
    let theme: Theme
    let size: CGFloat
    let frac: Double
    @Environment(\.scale) private var scale

    var body: some View {
        let sz = size * scale
        // ticks reach 0.65 x size from the centre, the shadow ~3 pt past the body
        let side = (sz * 0.65 + 3 * scale) * 2
        Canvas { ctx, box in
            let c = CGPoint(x: box.width / 2, y: box.height / 2)
            // Oxo Simple's 11-dot ring over the -140..+140 travel, at
            // 1.3 x the body radius, pulled in 1.5 pt.
            let tick = sz * 0.65 - 1.5 * scale
            let dot = 1.6 * scale
            for i in 0..<11 {
                let a = (-140 + 28 * Double(i)) * .pi / 180
                let p = CGPoint(x: c.x + tick * sin(a), y: c.y - tick * cos(a))
                ctx.fill(Path(ellipseIn: CGRect(x: p.x - dot / 2, y: p.y - dot / 2, width: dot, height: dot)),
                         with: .color(theme.knobTicks))
            }
            let body = CGRect(x: c.x - sz / 2, y: c.y - sz / 2, width: sz, height: sz)
            ctx.drawLayer { k in
                k.addFilter(.shadow(color: .black.opacity(0.3), radius: scale, x: scale, y: scale))
                k.fill(Path(ellipseIn: body), with: .radialGradient(
                    Gradient(colors: [theme.knobGradient, theme.knobBody]),
                    center: CGPoint(x: body.minX + 0.35 * sz, y: body.minY + 0.3 * sz),
                    startRadius: 0, endRadius: sz * 0.6))
                // soft rim: dim, slightly blurred edge instead of a hard ring
                k.drawLayer { rim in
                    rim.addFilter(.blur(radius: 0.7 * scale))
                    rim.stroke(Path(ellipseIn: body.insetBy(dx: 0.8 * scale, dy: 0.8 * scale)),
                               with: .color(theme.knobRim.opacity(0.45)), lineWidth: 1.6 * scale)
                }
                var dial = k
                dial.translateBy(x: c.x, y: c.y)
                dial.rotate(by: .degrees(-140 + 280 * frac))
                let h = sz * 0.36
                // A 1-2 px dial steps visibly while it turns above 100 %:
                // feather it about halfway to the old stretched look.
                let feather = Self.dialFeather(scale)
                if feather > 0 { dial.addFilter(.blur(radius: feather)) }
                dial.fill(Path(roundedRect: CGRect(x: -1 * scale, y: -sz * 0.24 - h / 2,
                                                   width: 2 * scale, height: h), cornerRadius: 1 * scale),
                          with: .color(theme.knobDial))
            }
        }
        .frame(width: side, height: side)
        .frame(width: sz, height: sz)
    }

    /// 0 at 100 %, 0.10 at 150 %, 0.12 at 200 %: about half the stretched
    /// edge's softness (0.15 ~ all of it at 200 %).
    static func dialFeather(_ scale: CGFloat) -> CGFloat {
        scale > 1 ? 0.14 * (scale * scale - 1).squareRoot() / scale : 0
    }
}

// MARK: - Buttons

/// Dark push button with a LED: a parameter switch (on / off).
struct ToggleButton: View {
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let id: Int
    let title: String
    var width: CGFloat = 40

    @Environment(\.scale) private var scale

    var body: some View {
        let on = model.values[id] != 0
        HStack(spacing: 3 * scale) {
            FlatCanvas(bleed: 4 * scale) { ctx, r in
                let led = Path(roundedRect: r, cornerRadius: 1 * scale)
                if on { ctx.glow(led, theme.ledOn.opacity(0.9), radius: 2 * scale) }
                ctx.fill(led, with: .color(on ? theme.ledOn : theme.ledOff))
            }
            .frame(width: 5 * scale, height: 5 * scale)
            Text(title).oxoFont(10, .semibold).foregroundColor(Theme.buttonText).lineLimit(1).fixedSize()
        }
        .frame(width: width * scale, height: 17 * scale)
        .background(ButtonFace(lit: on, litColor: theme.isHardware ? theme.ledOn : nil))
        .contentShape(Rectangle())
        .onTapGesture { model.setOnce(id, on ? 0 : 1) }
        .learnable(model, id)
    }
}

/// Dark push button stepping a choice parameter (Synth1's "type", "dst",
/// "range" buttons); Shift-click steps back. The LEDs / display next to it
/// show the value.
struct CycleButton: View {
    @ObservedObject var model: SynthModel
    let id: Int
    let title: String
    var width: CGFloat = 40
    @Environment(\.scale) private var scale

    var body: some View {
        Text(title).oxoFont(10, .semibold).foregroundColor(Theme.buttonText).lineLimit(1).fixedSize()
            .frame(width: width * scale, height: 17 * scale)
            .background(ButtonFace())
            .contentShape(Rectangle())
            .onTapGesture { model.cycle(id, shiftHeld() ? -1 : 1) }
            .learnable(model, id)
    }
}

struct ButtonFace: View {
    var fill: Color?
    var lit: Bool = false
    var litColor: Color?
    @Environment(\.theme) private var theme
    var body: some View {
        if theme.isHardware {
            HardwareButtonFace(fill: fill ?? theme.button, lit: lit, litColor: litColor)
        } else {
            RoundedRectangle(cornerRadius: 3)
                .fill(LinearGradient(colors: [(fill ?? theme.button).opacity(0.85), fill ?? theme.button], startPoint: .top, endPoint: .bottom))
                .overlay(RoundedRectangle(cornerRadius: 3).strokeBorder(Color.black.opacity(0.6), lineWidth: 1))
                .shadow(color: .black.opacity(0.3), radius: 0.5, x: 1, y: 1)
        }
    }
}

/// Plain (non-parameter) push button: write / opt / arrows.
struct PanelButton: View {
    let title: String
    var width: CGFloat = 50
    var height: CGFloat = 22
    var fill: Color?
    var icon: String?
    let action: () -> Void
    @Environment(\.scale) private var scale

    var body: some View {
        Button(action: action) {
            HStack(spacing: 4 * scale) {
                if let icon { Image(systemName: icon).oxoFont(9, .bold) }
                Text(title).oxoFont(11, .semibold)
            }
            .foregroundColor(Theme.buttonText)
            .frame(width: width * scale, height: height * scale)
            .background(ButtonFace(fill: fill))
        }
        .buttonStyle(.plain)
    }
}

/// Synth1's black number badge ("1", "2"). With an id it is the LFO's
/// on / off switch (lit digit = on).
struct Badge: View {
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let text: String
    var id: Int?
    @Environment(\.scale) private var scale

    var body: some View {
        let on = id.map { model.values[$0] != 0 } ?? true
        let ink: Color = theme.isHardware
            ? (on ? (id == nil ? theme.ink : theme.hwBadgeOnInk) : theme.hwBadgeOffInk)
            : (on ? (id == nil ? .white : Color(red: 1, green: 0.85, blue: 0.35)) : Color(white: 0.45))
        let faceFill: Color = theme.isHardware
            ? (on ? theme.hwBadgeOn : theme.hwBadgeOff)
            : (on ? Color.black : Color(white: 0.22))
        let face = Text(text).oxoFont(12, .heavy)
            .foregroundColor(ink)
            .frame(width: 16 * scale, height: 18 * scale)
            .background(RoundedRectangle(cornerRadius: 2).fill(faceFill))
            .overlay(RoundedRectangle(cornerRadius: 2).strokeBorder(Color(white: 0.5), lineWidth: 1))
        if let id {
            face.contentShape(Rectangle())
                .onTapGesture { model.setOnce(id, on ? 0 : 1) }
                .learnable(model, id)
        } else {
            face
        }
    }
}

// MARK: - Radio LEDs

/// Red LED radio list (filter type, LFO dest, arp type, ...). `ledTrailing`
/// puts the LED right of its label (LFO 2's half of the shared dest column).
struct LedRadio: View {
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let id: Int
    let options: [(value: Int, label: String)]
    var horizontal = false
    var ledTrailing = false
    var showLabels = true
    var rowHeight: CGFloat = 13
    @Environment(\.scale) private var scale
    @State private var wheelRemainder: Double = 0

    var body: some View {
        let layout = horizontal ? AnyLayout(HStackLayout(spacing: 8 * scale)) : AnyLayout(VStackLayout(alignment: ledTrailing ? .trailing : .leading, spacing: 0))
        layout {
            ForEach(options, id: \.value) { option in
                let on = model.values[id] == option.value
                HStack(spacing: 3 * scale) {
                    if !ledTrailing { led(on) }
                    if showLabels { Text(option.label).oxoFont(9.5, .medium).foregroundColor(theme.ink).fixedSize() }
                    if ledTrailing { led(on) }
                }
                .frame(height: rowHeight * scale)
                .contentShape(Rectangle())
                .onTapGesture { model.setOnce(id, option.value) }
            }
        }
        .displayWheel(model, id, remainder: $wheelRemainder, enabled: horizontal)
        .learnable(model, id)
    }

    private func led(_ on: Bool) -> some View {
        FlatCanvas(bleed: 5 * scale) { ctx, r in
            let led = Path(ellipseIn: r)
            if on { ctx.glow(led, theme.radioOn.opacity(0.9), radius: 2.5 * scale) }
            ctx.fill(led, with: .color(on ? theme.radioOn : theme.radioOff))
            ctx.stroke(Path(ellipseIn: r.insetBy(dx: 0.25 * scale, dy: 0.25 * scale)),
                       with: .color(.black.opacity(0.5)), lineWidth: 0.5 * scale)
        }
        .frame(width: 7 * scale, height: 7 * scale)
    }
}

// MARK: - Waveform buttons

enum WaveIcon {
    case sine, saw, sawDown, pulse, square, tri, noise, sampleHold, smooth

    func path(in r: CGRect) -> Path {
        var p = Path()
        let x0 = r.minX, x1 = r.maxX, y0 = r.minY, y1 = r.maxY, w = r.width, h = r.height
        switch self {
        case .sine:
            p.move(to: CGPoint(x: x0, y: r.midY))
            for i in 1...24 {
                let t = Double(i) / 24
                p.addLine(to: CGPoint(x: x0 + w * t, y: r.midY - h / 2 * sin(2 * .pi * t)))
            }
        case .saw, .sawDown:
            // Synth1's two-stroke falling saw: edge up, ramp down
            p.move(to: CGPoint(x: x0, y: y1))
            p.addLine(to: CGPoint(x: x0, y: y0))
            p.addLine(to: CGPoint(x: x1, y: y1))
        case .pulse, .square:
            let duty = self == .pulse ? 0.3 : 0.5
            p.move(to: CGPoint(x: x0, y: y1))
            p.addLine(to: CGPoint(x: x0, y: y0))
            p.addLine(to: CGPoint(x: x0 + w * duty, y: y0))
            p.addLine(to: CGPoint(x: x0 + w * duty, y: y1))
            p.addLine(to: CGPoint(x: x1, y: y1))
            p.addLine(to: CGPoint(x: x1, y: y0))
        case .tri:
            p.move(to: CGPoint(x: x0, y: y1))
            p.addLine(to: CGPoint(x: r.midX, y: y0))
            p.addLine(to: CGPoint(x: x1, y: y1))
        case .noise:
            let ys: [Double] = [0.5, 0.1, 0.8, 0.3, 0.95, 0.2, 0.6, 0.0, 0.7, 0.4, 0.9, 0.25, 0.55]
            for (i, y) in ys.enumerated() {
                let pt = CGPoint(x: x0 + w * Double(i) / Double(ys.count - 1), y: y0 + h * y)
                if i == 0 { p.move(to: pt) } else { p.addLine(to: pt) }
            }
        case .sampleHold, .smooth:
            // smooth = the S&H steps with rounded edges (smooth random)
            let ys: [Double] = [0.6, 0.1, 0.8, 0.35, 0.95]
            let step = w / Double(ys.count), round = self == .smooth ? step * 0.35 : 0
            p.move(to: CGPoint(x: x0, y: y0 + h * ys[0]))
            for (i, y) in ys.enumerated() {
                let edge = x0 + step * Double(i), level = y0 + h * y
                if i > 0 {
                    let prev = y0 + h * ys[i - 1]
                    if round > 0 {
                        p.addCurve(to: CGPoint(x: edge + round, y: level),
                                   control1: CGPoint(x: edge, y: prev), control2: CGPoint(x: edge, y: level))
                    } else {
                        p.addLine(to: CGPoint(x: edge, y: level))
                    }
                }
                p.addLine(to: CGPoint(x: x0 + step * Double(i + 1) - (i < ys.count - 1 ? round : 0), y: level))
            }
        }
        return p
    }
}

private struct WaveCell: View {
    @Environment(\.theme) private var theme
    let icon: WaveIcon
    let on: Bool
    var width: CGFloat = 22
    var height: CGFloat = 14
    @Environment(\.scale) private var scale

    var body: some View {
        FlatCanvas(bleed: 4 * scale) { ctx, cell in
            let face = Path(roundedRect: cell, cornerRadius: 2 * scale)
            if theme.isHardware {
                // recessed backlit hardware key: dark bevel + theme glow when lit
                ctx.fill(face, with: .linearGradient(
                    Gradient(colors: on ? [theme.hwKeyOnTop, theme.hwKeyOnBottom]
                                        : [theme.hwKeyOffTop, theme.hwKeyOffBottom]),
                    startPoint: CGPoint(x: 0, y: cell.minY), endPoint: CGPoint(x: 0, y: cell.maxY)))
                if on { ctx.glow(face, theme.waveOn.opacity(0.45), radius: 2.4 * scale) }
                ctx.strokeBorder(cell, cornerRadius: 2 * scale, Color.black.opacity(0.82), lineWidth: 1)
                ctx.stroke(Path(roundedRect: cell.insetBy(dx: 1.5 * scale, dy: 1.5 * scale), cornerRadius: 1.4 * scale),
                           with: .color(on ? theme.hwKeyOnStroke.opacity(0.7) : Color.white.opacity(0.13)), lineWidth: 0.7 * scale)
                ctx.stroke(icon.path(in: cell.insetBy(dx: 4 * scale, dy: 3.5 * scale)),
                           with: .color(on ? theme.hwKeyOnInk : theme.hwKeyOffInk),
                           style: StrokeStyle(lineWidth: 1.3 * scale, lineCap: .round, lineJoin: .round))
            } else {
                if on { ctx.glow(face, theme.waveOn.opacity(0.6), radius: 2 * scale) }
                ctx.fill(face, with: .color(on ? theme.waveOn : theme.button))
                ctx.strokeBorder(cell, cornerRadius: 2 * scale, .black.opacity(0.6), lineWidth: 1)
                ctx.stroke(icon.path(in: cell.insetBy(dx: 4 * scale, dy: 3.5 * scale)),
                           with: .color(on ? Color.black : Color(white: 0.85)),
                           style: StrokeStyle(lineWidth: 1.3 * scale, lineCap: .round, lineJoin: .round))
            }
        }
        .frame(width: width * scale, height: height * scale)
    }
}

/// Waveform radio grid (oscillator / sub shapes), row-major in value order.
struct WaveRadio: View {
    @ObservedObject var model: SynthModel
    let id: Int
    let shapes: [(value: Int, icon: WaveIcon)]
    var columns = 2
    @Environment(\.scale) private var scale
    @State private var wheelRemainder: Double = 0

    var body: some View {
        Grid(horizontalSpacing: 2 * scale, verticalSpacing: 2 * scale) {
            ForEach(Array(stride(from: 0, to: shapes.count, by: columns)), id: \.self) { row in
                GridRow {
                    ForEach(row..<min(row + columns, shapes.count), id: \.self) { i in
                        WaveCell(icon: shapes[i].icon, on: model.values[id] == shapes[i].value)
                            .contentShape(Rectangle())
                            .onTapGesture { model.setOnce(id, shapes[i].value) }
                    }
                }
            }
        }
        .displayWheel(model, id, remainder: $wheelRemainder)
        .learnable(model, id)
    }
}

/// One button showing the current wave; click opens the wave grid.
struct WaveDisplay: View {
    @ObservedObject var model: SynthModel
    let id: Int
    let icons: [WaveIcon] // index = value - min
    @State private var wheelRemainder: Double = 0

    var body: some View {
        let r = model.host.range(id)
        let i = min(max(model.values[id] - r.min, 0), icons.count - 1)
        WaveCell(icon: icons[i], on: true, width: 26, height: 17)
            .contentShape(Rectangle())
            .onTapGesture { model.typeMenu = id }
            .displayWheel(model, id, remainder: $wheelRemainder)
            .learnable(model, id)
    }
}

// MARK: - Value displays

/// Small cyan-on-dark display ("00" key shift, "16" poly, "ST" delay type):
/// drag vertically / wheel to change, double-click = default; `tapCycles`
/// = a click steps to the next value (type displays).
struct ValueDisplay: View {
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let id: Int
    var width: CGFloat = 30
    var tapCycles = false
    var text: ((Int) -> String)?
    /// A click (no drag) calls this instead of cycling (effect type menu).
    var onTap: (() -> Void)?
    @Environment(\.scale) private var scale
    @State private var dragStart: Int?
    @State private var moved = false
    @State private var wheelRemainder: Double = 0

    var body: some View {
        let v = model.values[id]
        // A Text VALUE (not a modifier chain) so the Canvas can resolve it.
        let label = Text(text?(v) ?? model.host.format(id, v))
            .font(.system(size: 11 * scale, weight: .bold, design: .monospaced))
            .foregroundColor(theme.displayText)
        FlatCanvas(bleed: 0) { ctx, r in
            if theme.isHardware {
                // Recessed bezel + glass display with subtle reflection.
                let bezel = r.insetBy(dx: -1.2 * scale, dy: -1.2 * scale)
                ctx.fill(Path(roundedRect: bezel, cornerRadius: 3 * scale), with: .linearGradient(
                    Gradient(colors: [theme.hwBezelTop, theme.hwBezelMid, theme.hwBezelBottom]),
                    startPoint: CGPoint(x: 0, y: bezel.minY), endPoint: CGPoint(x: 0, y: bezel.maxY)))
                ctx.fill(Path(roundedRect: r, cornerRadius: 2 * scale), with: .linearGradient(
                    Gradient(colors: [theme.lcdTop, theme.lcdBottom]),
                    startPoint: CGPoint(x: 0, y: r.minY), endPoint: CGPoint(x: 0, y: r.maxY)))
                // diagonal glass reflection
                var glass = ctx
                glass.clip(to: Path(roundedRect: r, cornerRadius: 2 * scale))
                var sheen = Path()
                sheen.move(to: CGPoint(x: r.minX, y: r.minY))
                sheen.addLine(to: CGPoint(x: r.maxX, y: r.minY))
                sheen.addLine(to: CGPoint(x: r.minX, y: r.maxY))
                sheen.closeSubpath()
                glass.fill(sheen, with: .color(.white.opacity(0.055)))
                ctx.strokeBorder(r, cornerRadius: 2 * scale, .black.opacity(0.85), lineWidth: 1)
            } else {
                ctx.fill(Path(roundedRect: r, cornerRadius: 2 * scale), with: .linearGradient(
                    Gradient(colors: [theme.lcdTop, theme.lcdBottom]),
                    startPoint: CGPoint(x: 0, y: r.minY), endPoint: CGPoint(x: 0, y: r.maxY)))
                ctx.strokeBorder(r, cornerRadius: 2 * scale, .black.opacity(0.7), lineWidth: 1)
            }
            // the text's glow; long values shrink to fit (down to 60 %)
            let t = ctx.resolve(label)
            let w = t.measure(in: CGSize(width: CGFloat.infinity, height: .infinity)).width
            let k = min(1, max(0.6, r.width / max(1, w)))
            var g = ctx
            g.addFilter(.shadow(color: theme.displayText.opacity(theme.isHardware ? 0.75 : 0.5), radius: 2 * scale))
            g.translateBy(x: r.midX, y: r.midY)
            g.scaleBy(x: k, y: k)
            g.draw(t, at: .zero, anchor: .center)
        }
        .frame(width: width * scale, height: 17 * scale)
        .contentShape(Rectangle())
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { g in
                    if dragStart == nil {
                        dragStart = v
                        moved = false
                        model.begin(id)
                        model.show(id)
                    }
                    let steps = Int((-g.translation.height / WheelFeel.displayTravelPerStep).rounded())
                    if steps != 0 { moved = true }
                    if moved { model.set(id, (dragStart ?? v) + steps) }
                }
                .onEnded { _ in
                    if !moved, let onTap { onTap() }
                    else if !moved && tapCycles { model.cycle(id, shiftHeld() ? -1 : 1, gesture: false) }
                    dragStart = nil
                    model.end(id)
                })
            .simultaneousGesture(TapGesture(count: 2).onEnded { if !tapCycles { model.setOnce(id, model.host.range(id).def) } })
            .displayWheel(model, id, remainder: $wheelRemainder)
            .learnable(model, id)
    }
}

/// Display-styled pop-up menu (MIDI ctrl source / assign).
struct MenuDisplay: View {
    @ObservedObject var model: SynthModel
    @Environment(\.theme) private var theme
    let id: Int
    let width: CGFloat
    let label: String
    let groups: [(title: String, items: [(value: Int, label: String)])]
    @Environment(\.scale) private var scale

    var body: some View {
        Menu {
            ForEach(groups.indices, id: \.self) { g in
                if groups[g].title.isEmpty {
                    items(groups[g].items)
                } else {
                    Menu(groups[g].title) { items(groups[g].items) }
                }
            }
        } label: {
            // Inline font, not .oxoFont: a ViewModifier (extra @Environment +
            // wrapper) inside a Menu label perturbs its layout even at scale 1.
            Text(label).font(.system(size: 10 * scale, weight: .bold, design: .monospaced))
                .foregroundColor(theme.displayText).lineLimit(1)
                .frame(width: width * scale - 8 * scale, alignment: .leading)
        }
        .menuStyle(.borderlessButton)
        .menuIndicator(.hidden)
        .padding(.horizontal, 4 * scale)
        .frame(width: width * scale, height: 16 * scale)
        .background(RoundedRectangle(cornerRadius: 2).fill(theme.displayFill))
        .overlay(RoundedRectangle(cornerRadius: 2).strokeBorder(Color.black.opacity(0.7), lineWidth: 1))
    }

    private func items(_ list: [(value: Int, label: String)]) -> some View {
        ForEach(list, id: \.value) { item in
            Button(item.label) { model.setOnce(id, item.value) }
        }
    }
}

// MARK: - Section box

/// Framed section with Synth1's title strip. Children are placed with
/// `.position` in the box's own coordinates (title strip = top 16 pt).
struct SectionBox<Content: View>: View {
    @Environment(\.theme) private var theme
    let title: String
    let width: CGFloat
    let height: CGFloat
    @ViewBuilder let content: Content
    @Environment(\.scale) private var scale

    var body: some View {
        ZStack(alignment: .topLeading) {
            if theme.isHardware {
                RoundedRectangle(cornerRadius: 3 * scale)
                    .fill(LinearGradient(colors: [theme.hwSectionTop, theme.hwSectionBottom],
                                         startPoint: .top, endPoint: .bottom))
                RoundedRectangle(cornerRadius: 3 * scale)
                    .strokeBorder(LinearGradient(colors: [Color.white.opacity(0.16), Color.black.opacity(0.82)],
                                                 startPoint: .top, endPoint: .bottom),
                                  lineWidth: 1.1 * scale)
                RoundedRectangle(cornerRadius: 2.4 * scale)
                    .inset(by: 1.4 * scale)
                    .strokeBorder(Color.black.opacity(0.45), lineWidth: 0.6 * scale)
                // Crisp silkscreened header strip on the metal plate.
                HStack(spacing: 0) {
                    Text(title).oxoFont(12, .semibold).foregroundColor(theme.headerText)
                        .padding(.leading, 6 * scale)
                    Spacer(minLength: 0)
                }
                .frame(width: width * scale, height: 16 * scale, alignment: .leading)
                .background(LinearGradient(colors: [theme.hwHeaderTop, theme.hwHeaderBottom],
                                           startPoint: .top, endPoint: .bottom))
                .overlay(alignment: .bottom) {
                    Rectangle().fill(Color.white.opacity(0.09)).frame(height: 0.7 * scale)
                }
            } else {
                Rectangle().fill(theme.panel)
                Text(title).oxoFont(12, .semibold).foregroundColor(theme.headerText)
                    .padding(.leading, 5 * scale)
                    .frame(width: width * scale, height: 16 * scale, alignment: .leading)
                    .background(theme.header)
            }
            content.frame(width: width * scale, height: height * scale)
        }
        .frame(width: width * scale, height: height * scale)
        .clipShape(RoundedRectangle(cornerRadius: theme.isHardware ? 3 * scale : 0))
        .overlay {
            if !theme.isHardware {
                Rectangle().strokeBorder(theme.edge, lineWidth: 1)
            }
        }
    }
}

/// A patch's colour, which Synth1 stores in the .sy1 itself (`color=`), so
/// it travels with the file through copy / export / import. The menu of the
/// browser's patch context menu.
struct PatchColorEdit {
    let current: String
    let set: (String) -> Void

    /// The names real Synth1 / Synth2 libraries use. Anything else (an old
    /// or foreign value) reads as untinted and stays untouched.
    static let names = ["default", "blue", "red", "yellow", "green", "magenta"]

    /// nil = "default" and unknown values: the cell stays as it is.
    static func tint(_ name: String) -> Color? {
        switch name {
        case "blue": return Color(red: 0.29, green: 0.55, blue: 1.00)
        case "red": return Color(red: 1.00, green: 0.33, blue: 0.33)
        case "yellow": return Color(red: 0.96, green: 0.80, blue: 0.20)
        case "green": return Color(red: 0.28, green: 0.85, blue: 0.44)
        case "magenta": return Color(red: 0.96, green: 0.38, blue: 0.96)
        default: return nil
        }
    }

    static func displayName(_ name: String) -> String {
        name.isEmpty ? "Default" : name.prefix(1).uppercased() + name.dropFirst()
    }

    /// A submenu with the current one ticked (a Picker: that is what draws
    /// the tick on both platforms; a Toggle would draw a switch on iPad).
    var menu: some View {
        Menu("Colour: " + Self.displayName(current)) {
            Picker("", selection: Binding(get: { current }, set: { set($0) })) {
                ForEach(Self.names, id: \.self) { Text(Self.displayName($0)).tag($0) }
            }
            .pickerStyle(.inline).labelsHidden()
        }
    }
}
