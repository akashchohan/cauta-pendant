// Draws figures: numbers from a file, COUNT for each picture, raw points out (RGBA, 8 bits, sRGB, the light already laid on black).
import Metal
import Foundation
let a = CommandLine.arguments, side = Int(a[3])!, passes = UInt32(a[4])!, count = Int(a[6])!
let device = MTLCreateSystemDefaultDevice()!, queue = device.makeCommandQueue()!
let here = URL(fileURLWithPath: a[5])
let library = try! device.makeLibrary(source: String(contentsOf: here, encoding: .utf8), options: nil)
let draw = try! device.makeComputePipelineState(function: library.makeFunction(name: "draw")!)
let data = try! Data(contentsOf: URL(fileURLWithPath: a[1])), n = data.count / 4 / count
let about = MTLTextureDescriptor.texture2DDescriptor(pixelFormat: .rgba32Float, width: side, height: side, mipmapped: false); about.usage = [.shaderRead, .shaderWrite]; about.storageMode = .shared
let picture = device.makeTexture(descriptor: about)!
let raw = try! Data(contentsOf: URL(fileURLWithPath: a[7])), shows = MTLTextureDescriptor.texture2DDescriptor(pixelFormat: .rgba8Unorm_srgb, width: 466, height: 466, mipmapped: false), screens: [MTLTexture] = (0..<n).map { k in let t = device.makeTexture(descriptor: shows)!; raw.subdata(in: k * 466 * 466 * 4 ..< (k + 1) * 466 * 466 * 4).withUnsafeBytes { t.replace(region: MTLRegionMake2D(0, 0, 466, 466), mipmapLevel: 0, withBytes: $0.baseAddress!, bytesPerRow: 466 * 4) }; return t }
FileManager.default.createFile(atPath: a[2], contents: nil); let out = FileHandle(forWritingAtPath: a[2])!
for k in 0..<n {
  var numbers = data.subdata(in: k * count * 4 ..< (k + 1) * count * 4)
  let buffer = numbers.withUnsafeMutableBytes { device.makeBuffer(bytes: $0.baseAddress!, length: count * 4)! }
  for i in 0..<passes {
    var pass = SIMD2<UInt32>(i, passes); let order = queue.makeCommandBuffer()!, e = order.makeComputeCommandEncoder()!
    e.setComputePipelineState(draw); e.setTexture(picture, index: 0); e.setTexture(screens[k], index: 1); e.setBuffer(buffer, offset: 0, index: 0); e.setBytes(&pass, length: 8, index: 1)
    e.dispatchThreads(MTLSize(width: side, height: side, depth: 1), threadsPerThreadgroup: MTLSize(width: 16, height: 16, depth: 1)); e.endEncoding(); order.commit(); order.waitUntilCompleted()
    if let bad = order.error { print(bad); exit(1) }
  }
  var f = [Float](repeating: 0, count: side * side * 4), b = [UInt8](repeating: 0, count: side * side * 4)
  picture.getBytes(&f, bytesPerRow: side * 16, from: MTLRegionMake2D(0, 0, side, side), mipmapLevel: 0)
  for i in 0..<f.count { let v = i % 4 == 3 ? f[i] : f[i] <= 0.0031308 ? f[i] * 12.92 : 1.055 * powf(f[i], 1 / 2.4) - 0.055; b[i] = UInt8(max(0, min(255, v * 255 + 0.5))) }
  out.write(Data(b))
}
