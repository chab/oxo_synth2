import SwiftUI

// MARK: - 3D rack hardware skin (rendered procedurally on the exact same 770x560 grid)

/// Full-canvas rack housing drawn behind controls. All geometry is expressed
/// in the original 770 x 560 design grid, multiplied by the live scale, so
/// controls stay at their exact 2D positions.
struct HardwareBackdrop: View {
    @Environment(\.scale) private var scale

    var body: some View {
        Canvas { ctx, size in
            let s = scale
            let w = 770 * s, h = 560 * s
            let full = CGRect(x: 0, y: 0, width: w, height: h)

            // Matte dark charcoal powder-coated metal faceplate, top-down light.
            ctx.fill(Path(full), with: .linearGradient(
                Gradient(colors: [Color.hw(59, 62, 67), Color.hw(36, 38, 43), Color.hw(22, 24, 27)]),
                startPoint: CGPoint(x: 0, y: 0), endPoint: CGPoint(x: 0, y: h)))

            // Powder-coat / brushed-metal micro-streaks.
            for i in 0..<96 {
                let y = (CGFloat(i) * 5.9 + 1.0) * s
                let alpha = 0.012 + 0.020 * abs(sin(CGFloat(i) * 1.73))
                var p = Path()
                p.move(to: CGPoint(x: 10 * s, y: y))
                p.addLine(to: CGPoint(x: 760 * s, y: y))
                ctx.stroke(p, with: .color(.white.opacity(alpha)), lineWidth: 0.55 * s)
            }
            for i in 0..<64 {
                let y = (CGFloat(i) * 8.9 + 3.0) * s
                let alpha = 0.010 + 0.016 * abs(cos(CGFloat(i) * 2.17))
                var p = Path()
                p.move(to: CGPoint(x: 10 * s, y: y))
                p.addLine(to: CGPoint(x: 760 * s, y: y))
                ctx.stroke(p, with: .color(.black.opacity(alpha)), lineWidth: 0.6 * s)
            }

            // Outer chassis shadow visible around the recessed faceplate.
            let plate = CGRect(x: 10 * s, y: 2 * s, width: 750 * s, height: 556 * s)
            ctx.fill(Path(roundedRect: plate, cornerRadius: 2.5 * s), with: .linearGradient(
                Gradient(colors: [Color.hw(48, 51, 56), Color.hw(32, 34, 38), Color.hw(19, 20, 23)]),
                startPoint: CGPoint(x: plate.midX, y: 0), endPoint: CGPoint(x: plate.midX, y: h)))

            // Warm natural wood side cheeks framing the metal chassis.
            drawWoodCheek(&ctx, x: 0, width: 10.0, height: 560, s: s, mirrored: false)
            drawWoodCheek(&ctx, x: 760, width: 10.0, height: 560, s: s, mirrored: true)

            // Beveled seams where the metal faceplate meets the wood cheeks.
            for (x, innerLight) in [(10.0, true), (760.0, false)] {
                var seam = Path()
                seam.move(to: CGPoint(x: x * s, y: 0))
                seam.addLine(to: CGPoint(x: x * s, y: h))
                ctx.stroke(seam, with: .color(.black.opacity(0.85)), lineWidth: 1.3 * s)
                var hi = Path()
                let hx = (x + (innerLight ? 1.0 : -1.0)) * s
                hi.move(to: CGPoint(x: hx, y: 0))
                hi.addLine(to: CGPoint(x: hx, y: h))
                ctx.stroke(hi, with: .color(.white.opacity(innerLight ? 0.18 : 0.10)), lineWidth: 0.7 * s)
            }

            // Top / bottom chassis rails + crisp specular edge highlights.
            ctx.fill(Path(CGRect(x: 10 * s, y: 0, width: 750 * s, height: 3.4 * s)), with: .linearGradient(
                Gradient(colors: [Color.hw(88, 92, 98), Color.hw(34, 36, 40)]),
                startPoint: CGPoint(x: 0, y: 0), endPoint: CGPoint(x: 0, y: 3.4 * s)))
            ctx.fill(Path(CGRect(x: 10 * s, y: 556.6 * s, width: 750 * s, height: 3.4 * s)), with: .linearGradient(
                Gradient(colors: [Color.hw(25, 26, 29), Color.hw(61, 64, 69)]),
                startPoint: CGPoint(x: 0, y: 556.6 * s), endPoint: CGPoint(x: 0, y: h)))
            var topLight = Path()
            topLight.move(to: CGPoint(x: 10 * s, y: 1.1 * s))
            topLight.addLine(to: CGPoint(x: 760 * s, y: 1.1 * s))
            ctx.stroke(topLight, with: .color(.white.opacity(0.25)), lineWidth: 0.7 * s)

            // Four slotted 19-inch rack-mount screws with washers.
            drawScrew(&ctx, center: CGPoint(x: 34 * s, y: 15.5 * s), radius: 4.0 * s, scale: s, angle: 0.25)
            drawScrew(&ctx, center: CGPoint(x: 736 * s, y: 15.5 * s), radius: 4.0 * s, scale: s, angle: -0.35)
            drawScrew(&ctx, center: CGPoint(x: 34 * s, y: 544.5 * s), radius: 4.0 * s, scale: s, angle: -0.25)
            drawScrew(&ctx, center: CGPoint(x: 736 * s, y: 544.5 * s), radius: 4.0 * s, scale: s, angle: 0.35)

            // Top-down studio lighting sweep + soft lower ambient falloff.
            ctx.fill(Path(full), with: .linearGradient(
                Gradient(stops: [
                    .init(color: .white.opacity(0.10), location: 0),
                    .init(color: .white.opacity(0.015), location: 0.26),
                    .init(color: .clear, location: 0.60),
                    .init(color: .black.opacity(0.24), location: 1),
                ]),
                startPoint: CGPoint(x: 0, y: 0), endPoint: CGPoint(x: 0, y: h)))
        }
        .frame(width: 770 * scale, height: 560 * scale)
        .allowsHitTesting(false)
    }

    private func drawWoodCheek(_ ctx: inout GraphicsContext, x: CGFloat, width: CGFloat,
                               height: CGFloat, s: CGFloat, mirrored: Bool) {
        let rect = CGRect(x: x * s, y: 0, width: width * s, height: height * s)
        ctx.fill(Path(rect), with: .linearGradient(
            Gradient(colors: [
                Color.hw(108, 60, 29), Color.hw(158, 96, 46), Color.hw(120, 68, 32), Color.hw(80, 43, 20),
            ]),
            startPoint: CGPoint(x: rect.minX, y: 0), endPoint: CGPoint(x: rect.maxX, y: 0)))
        // Natural vertical wood grain.
        for i in 0..<12 {
            let t = CGFloat(i) / 11
            let gx = rect.minX + (mirrored ? 1 - t : t) * rect.width
            var p = Path()
            p.move(to: CGPoint(x: gx, y: 0))
            let wob = sin(CGFloat(i) * 1.9) * 0.9 * s
            p.addCurve(to: CGPoint(x: gx, y: rect.maxY),
                       control1: CGPoint(x: gx + wob, y: rect.height * 0.33),
                       control2: CGPoint(x: gx - wob, y: rect.height * 0.66))
            ctx.stroke(p, with: .color(i % 2 == 0 ? Color.hw(55, 28, 12, 0.34) : Color.hw(222, 160, 94, 0.23)),
                       lineWidth: (i % 3 == 0 ? 0.85 : 0.45) * s)
        }
        // Specular highlight on the inner lit edge.
        var lit = Path()
        let lx = (mirrored ? rect.minX + 1.1 * s : rect.maxX - 1.1 * s)
        lit.move(to: CGPoint(x: lx, y: 0))
        lit.addLine(to: CGPoint(x: lx, y: rect.maxY))
        ctx.stroke(lit, with: .color(.white.opacity(0.17)), lineWidth: 1.0 * s)
        var outer = Path()
        outer.move(to: CGPoint(x: rect.minX, y: 0))
        outer.addLine(to: CGPoint(x: rect.minX, y: rect.maxY))
        outer.move(to: CGPoint(x: rect.maxX, y: 0))
        outer.addLine(to: CGPoint(x: rect.maxX, y: rect.maxY))
        ctx.stroke(outer, with: .color(.black.opacity(0.68)), lineWidth: 1.2 * s)
    }

    private func drawScrew(_ ctx: inout GraphicsContext, center: CGPoint, radius: CGFloat,
                           scale s: CGFloat, angle: CGFloat) {
        let outer = CGRect(x: center.x - radius - 1.1 * s, y: center.y - radius - 1.1 * s,
                           width: 2 * (radius + 1.1 * s), height: 2 * (radius + 1.1 * s))
        ctx.fill(Path(ellipseIn: outer), with: .color(.black.opacity(0.62)))
        ctx.fill(Path(ellipseIn: CGRect(x: center.x - radius, y: center.y - radius,
                                        width: 2 * radius, height: 2 * radius)),
                  with: .radialGradient(
                    Gradient(colors: [Color.hw(196, 200, 204), Color.hw(94, 98, 104), Color.hw(35, 38, 42)]),
                    center: CGPoint(x: center.x - radius * 0.35, y: center.y - radius * 0.4),
                    startRadius: 0, endRadius: radius * 1.15))
        ctx.stroke(Path(ellipseIn: CGRect(x: center.x - radius, y: center.y - radius,
                                          width: 2 * radius, height: 2 * radius)),
                   with: .color(.black.opacity(0.78)), lineWidth: 0.65 * s)
        var slot = Path()
        let dx = cos(angle) * radius * 0.72, dy = sin(angle) * radius * 0.72
        slot.move(to: CGPoint(x: center.x - dx, y: center.y - dy))
        slot.addLine(to: CGPoint(x: center.x + dx, y: center.y + dy))
        ctx.stroke(slot, with: .color(.black.opacity(0.85)), lineWidth: 1.0 * s)
    }
}

/// Knurled rotary potentiometer for the 3D hardware skin: graphite body,
/// metallic rim, rubberized knurl ticks, specular sheen and drop shadow.
struct HardwareKnobFace: View {
    let theme: Theme
    let size: CGFloat
    let frac: Double
    @Environment(\.scale) private var scale

    var body: some View {
        let sz = size * scale
        let side = (sz * 0.68 + 4 * scale) * 2
        Canvas { ctx, box in
            let c = CGPoint(x: box.width / 2, y: box.height / 2)
            let r = sz / 2

            // Indicator tick ring (silkscreened, catches top light).
            let tick = sz * 0.68 - 1.2 * scale
            let dot = 1.7 * scale
            for i in 0..<11 {
                let a = (-140 + 28 * Double(i)) * .pi / 180
                let p = CGPoint(x: c.x + tick * sin(a), y: c.y - tick * cos(a))
                ctx.fill(Path(ellipseIn: CGRect(x: p.x - dot / 2, y: p.y - dot / 2, width: dot, height: dot)),
                         with: .color(theme.knobTicks))
            }

            // Ambient occlusion shadow cast onto the faceplate.
            ctx.drawLayer { sh in
                sh.addFilter(.shadow(color: .black.opacity(0.62), radius: 2.6 * scale, x: 1.0 * scale, y: 2.0 * scale))
                sh.fill(Path(ellipseIn: CGRect(x: c.x - r, y: c.y - r, width: sz, height: sz)), with: .color(.black))
            }

            // Machined metal outer collar / skirt.
            let collar = CGRect(x: c.x - r * 0.94, y: c.y - r * 0.94, width: sz * 0.94, height: sz * 0.94)
            ctx.fill(Path(ellipseIn: collar), with: .linearGradient(
                Gradient(colors: [Color.hw(152, 156, 162), Color.hw(80, 84, 90), Color.hw(25, 27, 30), Color.hw(104, 108, 114)]),
                startPoint: CGPoint(x: collar.minX, y: collar.minY),
                endPoint: CGPoint(x: collar.maxX, y: collar.maxY)))
            // Knurled radial ridges.
            let ridges = 32
            for i in 0..<ridges {
                let a = Double(i) * 2 * .pi / Double(ridges)
                let p1 = CGPoint(x: c.x + cos(a) * r * 0.78, y: c.y + sin(a) * r * 0.78)
                let p2 = CGPoint(x: c.x + cos(a) * r * 0.90, y: c.y + sin(a) * r * 0.90)
                var p = Path()
                p.move(to: p1); p.addLine(to: p2)
                ctx.stroke(p, with: .color(i % 2 == 0 ? Color.black.opacity(0.35) : Color.white.opacity(0.13)),
                           lineWidth: 0.65 * scale)
            }

            // Body: rubberized dark charcoal with top-left metallic sheen.
            let body = CGRect(x: c.x - r * 0.76, y: c.y - r * 0.76, width: sz * 0.76, height: sz * 0.76)
            ctx.fill(Path(ellipseIn: body), with: .radialGradient(
                Gradient(colors: [Color.hw(74, 78, 84), Color.hw(34, 36, 40), Color.hw(14, 15, 17)]),
                center: CGPoint(x: body.minX + 0.32 * sz, y: body.minY + 0.28 * sz),
                startRadius: 0, endRadius: sz * 0.52))
            // Top-down specular highlight crescent.
            var glint = Path()
            glint.addArc(center: c, radius: r * 0.64, startAngle: .degrees(205), endAngle: .degrees(305), clockwise: false)
            ctx.stroke(glint, with: .color(.white.opacity(0.24)), lineWidth: 1.1 * scale)
            ctx.stroke(Path(ellipseIn: body), with: .color(.black.opacity(0.72)), lineWidth: 0.8 * scale)

            // Rotating pointer groove + ivory line.
            var dial = ctx
            dial.translateBy(x: c.x, y: c.y)
            dial.rotate(by: .degrees(-140 + 280 * frac))
            let h = sz * 0.31
            let groove = Path(roundedRect: CGRect(x: -1.9 * scale, y: -sz * 0.25 - h / 2,
                                                  width: 3.8 * scale, height: h), cornerRadius: 1.9 * scale)
            dial.fill(groove, with: .color(.black.opacity(0.78)))
            dial.fill(Path(roundedRect: CGRect(x: -0.85 * scale, y: -sz * 0.25 - h / 2 + 0.6 * scale,
                                               width: 1.7 * scale, height: h - 1.2 * scale), cornerRadius: 0.85 * scale),
                      with: .color(theme.knobDial))
        }
        .frame(width: side, height: side)
        .frame(width: sz, height: sz)
    }
}

/// Hardware push-button face: beveled powder-coated metal with backlit edge.
struct HardwareButtonFace: View {
    var fill: Color?
    var lit: Bool = false
    var litColor: Color = Color.hw(255, 176, 76)
    @Environment(\.theme) private var theme

    var body: some View {
        let base = fill ?? theme.button
        RoundedRectangle(cornerRadius: 2.6)
            .fill(LinearGradient(colors: [
                lit ? base.opacity(0.75) : base.opacity(0.95),
                lit ? base : base.opacity(0.8),
            ], startPoint: .top, endPoint: .bottom))
            .overlay(RoundedRectangle(cornerRadius: 2.6).strokeBorder(
                LinearGradient(colors: lit ? [litColor.opacity(0.9), Color.black.opacity(0.65)]
                                            : [Color.white.opacity(0.18), Color.black.opacity(0.8)],
                               startPoint: .top, endPoint: .bottom), lineWidth: 1))
            .overlay(RoundedRectangle(cornerRadius: 2.6).inset(by: 2)
                .strokeBorder(Color.black.opacity(lit ? 0.15 : 0.38), lineWidth: 0.7))
            .shadow(color: .black.opacity(0.55), radius: 1.2, x: 0.6, y: 1.4)
    }
}
