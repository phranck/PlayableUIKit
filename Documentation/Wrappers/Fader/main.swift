import Foundation

guard let volume = Fader(),
      let before = volume.paint(),
      volume.step(up: true, at: 0.1),
      let after = volume.paint() else { exit(1) }

let result = "\(Int((100 * volume.level).rounded()))%\n"
FileHandle.standardError.write(Data(result.utf8))
FileHandle.standardOutput.write(before)
FileHandle.standardOutput.write(after)
