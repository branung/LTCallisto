// The disk image window's background: one line of text in the system font, centered on plain white.
// Run by bundle_mac.sh with the Swift that comes with the command line tools:
//
//   swift dmg_background.swift <out.png> <width> <height> <text center y, from the top> <scale> <text>
//
// Sizes are in points, and the picture is <scale> times as many pixels.
// bundle_mac.sh joins a 1x and a 2x picture, and Finder takes the one the screen needs.
import AppKit

let a = CommandLine.arguments
guard a.count == 7, let w = Double(a[2]), let h = Double(a[3]), let y = Double(a[4]),
      let scale = Double(a[5]) else {
    FileHandle.standardError.write("usage: dmg_background.swift out.png width height text-y scale text\n".data(using: .utf8)!)
    exit(2)
}
let text = a[6]

guard let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(w * scale), pixelsHigh: Int(h * scale),
                                 bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                 colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0) else { exit(1) }
rep.size = NSSize(width: w, height: h)  // In points, so the file says 72 dpi at 1x and 144 at 2x

NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
NSColor.white.setFill()
NSRect(x: 0, y: 0, width: w, height: h).fill()

let attrs: [NSAttributedString.Key: Any] = [
    .font: NSFont.systemFont(ofSize: 14),
    .foregroundColor: NSColor(calibratedWhite: 0.25, alpha: 1),
]
let s = NSAttributedString(string: text, attributes: attrs)
let size = s.size()
// AppKit's y runs up from the bottom, and the caller's runs down from the top, as Finder's icon positions do
s.draw(at: NSPoint(x: (w - size.width) / 2, y: h - y - size.height / 2))
NSGraphicsContext.restoreGraphicsState()

guard let png = rep.representation(using: .png, properties: [:]) else { exit(1) }
do { try png.write(to: URL(fileURLWithPath: a[1])) } catch { print(error); exit(1) }
