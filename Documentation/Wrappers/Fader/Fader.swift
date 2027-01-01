import Foundation

@MainActor
public final class Fader {
    private let handle: OpaquePointer

    public init?() {
        guard let view = demo_open() else { return nil }
        handle = view
    }

    isolated deinit {
        demo_close(handle)
    }

    public var level: Float { demo_level(handle) }

    public func step(up: Bool, at seconds: TimeInterval) -> Bool {
        demo_step(handle, up, seconds)
    }

    public func paint() -> Data? {
        var frame = Data(count: demo_bytes())
        let painted = frame.withUnsafeMutableBytes { bytes in
            demo_paint(handle, bytes.bindMemory(to: UInt8.self).baseAddress, bytes.count)
        }
        return painted ? frame : nil
    }
}
