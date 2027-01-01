import Foundation

public struct Canvas {
    public let pixelWidth: Int
    public let pixelHeight: Int
    public let bytesPerRow: Int
    public private(set) var pixels: Data

    public init?(size: CGSize, scale: CGFloat) {
        let width = Int(ui_pixels_of(Float(size.width), Float(scale)))
        let height = Int(ui_pixels_of(Float(size.height), Float(scale)))
        guard width > 0, height > 0 else { return nil }

        pixelWidth = width
        pixelHeight = height
        bytesPerRow = width * Int(UI_PIXEL_BYTES)
        pixels = Data(count: bytesPerRow * height)
    }
}
