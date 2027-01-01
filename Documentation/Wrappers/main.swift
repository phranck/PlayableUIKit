import Foundation

let size = CGSize(width: 41, height: 540)
if let spine = Canvas(size: size, scale: 2) {
    print("\(spine.pixels.count) bytes")
}
