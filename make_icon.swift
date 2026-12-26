import Cocoa

let size = 1024
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: size, pixelsHigh: size,
                             bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                             colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
let ctx = NSGraphicsContext.current!.cgContext

// 1. Fond châssis noir arrondi macOS
let rect = CGRect(x: 64, y: 64, width: 896, height: 896)
let path = CGPath(roundedRect: rect, cornerWidth: 190, cornerHeight: 190, transform: nil)
ctx.addPath(path)
ctx.setFillColor(NSColor(calibratedRed: 0.09, green: 0.10, blue: 0.12, alpha: 1.0).cgColor)
ctx.fillPath()

ctx.addPath(path)
ctx.setStrokeColor(NSColor(calibratedWhite: 0.90, alpha: 1.0).cgColor)
ctx.setLineWidth(14)
ctx.strokePath()

// 2. Grille d'ondes sinusoïdales blanches
ctx.saveGState()
ctx.addPath(path)
ctx.clip()
ctx.setStrokeColor(NSColor(calibratedWhite: 1.0, alpha: 0.22).cgColor)
ctx.setLineWidth(5)
for w in 0..<7 {
    let yc = CGFloat(540 + w * 46)
    ctx.beginPath()
    for x in stride(from: 90, through: 934, by: 6) {
        let y = yc + sin(CGFloat(x - 90) * 0.025 + CGFloat(w) * 0.4) * 28.0
        if x == 90 { ctx.move(to: CGPoint(x: CGFloat(x), y: y)) }
        else { ctx.addLine(to: CGPoint(x: CGFloat(x), y: y)) }
    }
    ctx.strokePath()
}
ctx.restoreGState()

// 3. Textes "BANDIVE" et "GBS MARK III" + LED verte
let titleStyle = NSMutableParagraphStyle(); titleStyle.alignment = .center
let titleAttr: [NSAttributedString.Key: Any] = [
    .font: NSFont.boldSystemFont(ofSize: 80),
    .foregroundColor: NSColor.white,
    .paragraphStyle: titleStyle
]
"BANDIVE".draw(in: CGRect(x: 100, y: 765, width: 824, height: 95), withAttributes: titleAttr)

let subAttr: [NSAttributedString.Key: Any] = [
    .font: NSFont.systemFont(ofSize: 38, weight: .semibold),
    .foregroundColor: NSColor(calibratedWhite: 0.82, alpha: 1.0),
    .paragraphStyle: titleStyle
]
"GBS MARK III".draw(in: CGRect(x: 100, y: 710, width: 824, height: 55), withAttributes: subAttr)

ctx.setFillColor(NSColor(calibratedRed: 0.15, green: 0.82, blue: 0.42, alpha: 1.0).cgColor)
ctx.fillEllipse(in: CGRect(x: 800, y: 800, width: 38, height: 38))

// 4. Potentiomètre vintage cannelé central + graduations
let cx: CGFloat = 512, cy: CGFloat = 415, r: CGFloat = 205
ctx.setFillColor(NSColor(calibratedRed: 0.07, green: 0.08, blue: 0.10, alpha: 0.94).cgColor)
ctx.fillEllipse(in: CGRect(x: cx - r - 52, y: cy - r - 52, width: (r + 52) * 2, height: (r + 52) * 2))

ctx.setStrokeColor(NSColor.white.cgColor)
ctx.setLineWidth(7)
for i in 0...10 {
    let ang = CGFloat(-135 + i * 27) * .pi / 180.0
    ctx.move(to: CGPoint(x: cx + sin(ang) * (r + 16), y: cy + cos(ang) * (r + 16)))
    ctx.addLine(to: CGPoint(x: cx + sin(ang) * (r + 42), y: cy + cos(ang) * (r + 42)))
    ctx.strokePath()
}

ctx.setFillColor(NSColor(calibratedRed: 0.10, green: 0.11, blue: 0.13, alpha: 1.0).cgColor)
ctx.fillEllipse(in: CGRect(x: cx - r, y: cy - r, width: r * 2, height: r * 2))
ctx.setStrokeColor(NSColor(calibratedWhite: 0.45, alpha: 1.0).cgColor)
ctx.setLineWidth(6)
ctx.strokeEllipse(in: CGRect(x: cx - r, y: cy - r, width: r * 2, height: r * 2))

for k in 0..<24 {
    let a = CGFloat(k) * (.pi * 2.0 / 24.0)
    ctx.setStrokeColor(NSColor(calibratedWhite: 0.28, alpha: 1.0).cgColor)
    ctx.setLineWidth(7)
    ctx.move(to: CGPoint(x: cx + cos(a) * (r * 0.65), y: cy + sin(a) * (r * 0.65)))
    ctx.addLine(to: CGPoint(x: cx + cos(a) * (r * 0.97), y: cy + sin(a) * (r * 0.97)))
    ctx.strokePath()
}

let capR = r * 0.64
ctx.setFillColor(NSColor(calibratedRed: 0.24, green: 0.26, blue: 0.31, alpha: 1.0).cgColor)
ctx.fillEllipse(in: CGRect(x: cx - capR, y: cy - capR, width: capR * 2, height: capR * 2))
ctx.setStrokeColor(NSColor(calibratedWhite: 0.75, alpha: 1.0).cgColor)
ctx.setLineWidth(5)
ctx.strokeEllipse(in: CGRect(x: cx - capR, y: cy - capR, width: capR * 2, height: capR * 2))

// Aiguille blanche
ctx.saveGState()
ctx.translateBy(x: cx, y: cy)
ctx.rotate(by: -35.0 * .pi / 180.0)
ctx.setFillColor(NSColor.white.cgColor)
ctx.fill(CGRect(x: -11, y: 15, width: 22, height: r - 28))
ctx.restoreGState()

NSGraphicsContext.restoreGraphicsState()
let pngData = rep.representation(using: .png, properties: [:])!
let outURL = URL(fileURLWithPath: NSHomeDirectory() + "/Desktop/GBS MarkIII/icon.png")
try! pngData.write(to: outURL)
print("icon.png généré :", outURL.path, pngData.count, "octets")
