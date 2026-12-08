import SwiftUI
#if os(macOS)
import AppKit
#endif

/// One entry of a panel pop-up menu (menu button, MIDI source display).
/// Built when the menu opens, so check marks are current.
enum PanelMenuItem {
    case button(String, checked: Bool = false, action: () -> Void)
    case submenu(String, [PanelMenuItem])
    case divider
}

/// A pop-up menu on `label`. iPad: a SwiftUI Menu. Mac: an NSMenu shown on
/// the click, ATTACHED TO NO VIEW (`popUp(positioning:at:in: nil)`, screen
/// coordinates). macOS 27.2: a submenu of a menu attached to the plugin's
/// view, opened then dismissed, freezes the editor (no redraw, sometimes no
/// input) when Logic hosts the AU out of process (AUHostingServiceXPC); the
/// menu window joins the plugin window's group and its teardown breaks it.
/// Unattached menus are Plogue Bidule's workaround (0.9793). SwiftUI's
/// Menu always attaches to its view, hence no SwiftUI Menu on the mac.
///
/// The click is SwiftUI's (a tap: the menu opens once the click is over);
/// the AppKit anchor only gives the label's screen frame and never takes the
/// mouse. An anchor that opened the menu in its own mouseDown kept the
/// window's last press: the click dismissing the menu is eaten by it, and
/// AppKit sends the next presses of a fast click series (clickCount > 1)
/// to that view without hit-testing, so quick clicks anywhere (logo, knobs)
/// reopened the main menu.
struct PanelMenu<Label: View>: View {
    let items: () -> [PanelMenuItem]
    @ViewBuilder let label: Label
    #if os(macOS)
    @State private var anchor = PanelMenuAnchor.Box()
    #endif

    var body: some View {
        #if os(macOS)
        label
            .background(PanelMenuAnchor(box: anchor))
            .contentShape(Rectangle())
            .onTapGesture {
                let items = items
                DispatchQueue.main.async { [anchor] in anchor.popUp(items()) }
            }
        #else
        Menu { PanelMenuContent(items: items()) } label: { label }
        #endif
    }
}

#if os(macOS)
private struct PanelMenuAnchor: NSViewRepresentable {
    final class Box {
        weak var view: NSView?

        /// Under the label, above it when the screen has no room below
        /// (AppKit would squeeze it into a scrolling menu); returns when the
        /// menu closes, after the picked item's action.
        func popUp(_ items: [PanelMenuItem]) {
            guard let view, let window = view.window else { return }
            let r = window.convertToScreen(view.convert(view.bounds, to: nil))
            let menu = NSMenu(panelItems: items)
            var top = r.minY
            if let screen = (window.screen ?? NSScreen.main)?.visibleFrame, top - menu.size.height < screen.minY {
                top = min(screen.maxY, r.maxY + menu.size.height)
            }
            menu.popUp(positioning: nil, at: NSPoint(x: r.minX, y: top), in: nil)
        }
    }

    final class AnchorView: NSView {
        override func hitTest(_ point: NSPoint) -> NSView? { nil }
    }

    let box: Box

    func makeNSView(context: Context) -> AnchorView {
        let view = AnchorView()
        box.view = view
        return view
    }

    func updateNSView(_ view: AnchorView, context: Context) { box.view = view }
}

private final class PanelMenuAction: NSObject {
    let run: () -> Void
    init(_ run: @escaping () -> Void) { self.run = run }
    @objc func fire() { run() }
}

private extension NSMenu {
    convenience init(panelItems: [PanelMenuItem]) {
        self.init()
        autoenablesItems = false
        for entry in panelItems {
            switch entry {
            case let .button(title, checked, action):
                let item = NSMenuItem(title: title, action: #selector(PanelMenuAction.fire), keyEquivalent: "")
                let target = PanelMenuAction(action)
                item.target = target
                item.representedObject = target // the item keeps its target alive
                item.state = checked ? .on : .off
                addItem(item)
            case let .submenu(title, children):
                let item = NSMenuItem(title: title, action: nil, keyEquivalent: "")
                item.submenu = NSMenu(panelItems: children)
                addItem(item)
            case .divider:
                addItem(.separator())
            }
        }
    }
}
#else
private struct PanelMenuContent: View {
    let items: [PanelMenuItem]

    var body: some View {
        ForEach(items.indices, id: \.self) { i in
            switch items[i] {
            case let .button(title, checked, action):
                if checked {
                    Toggle(title, isOn: Binding(get: { true }, set: { _ in action() }))
                } else {
                    Button(title, action: action)
                }
            case let .submenu(title, children):
                Menu(title) { PanelMenuContent(items: children) }
            case .divider:
                Divider()
            }
        }
    }
}
#endif
