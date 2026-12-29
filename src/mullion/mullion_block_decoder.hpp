#pragma once

// the block compressed formats, decoded for the GPUs that have none (MTL_DXGI_FORMAT_EMULATED_BC): Apple's before the
// A17 Pro. Direct3D 11.3 Functional Specification, 19.5. it is built as a kernel (cs_decode_blocks), and for the host
// where the CPU writes a texture (DecodeBlocks)

#include "mullion_command_constants.hpp"

#ifdef __METAL__
#define THREAD thread
#else
#define THREAD
#include <cstdint>
#endif

namespace mullion {

enum class BlockCodec : uint32_t {
  BC1,
  BC2,
  BC3,
  BC4Unorm,
  BC4Snorm,
  BC5Unorm,
  BC5Snorm,
  BC6HUfloat,
  BC6HSfloat,
  BC7,
};
constexpr CONSTANT uint32_t kBlockCodecs = 10;

struct BlockCopyLayout {
  sm50_sparse_qword src_row, src_image, dst_row, dst_image;
  uint32_t width, height;
};

constexpr uint32_t
BlockWords(BlockCodec codec) {
  return codec == BlockCodec::BC1 || codec == BlockCodec::BC4Unorm || codec == BlockCodec::BC4Snorm ? 2 : 4;
}

// R8 for BC4, RG8 for BC5, RGBA16Float for BC6H and RGBA8 for the rest
constexpr uint32_t
BlockTexelBytes(BlockCodec codec) {
  return codec == BlockCodec::BC4Unorm || codec == BlockCodec::BC4Snorm       ? 1
         : codec == BlockCodec::BC5Unorm || codec == BlockCodec::BC5Snorm     ? 2
         : codec == BlockCodec::BC6HUfloat || codec == BlockCodec::BC6HSfloat ? 8
                                                                              : 4;
}

struct Block {
  uint32_t words[4];
};

struct BlockTexels {
  uint32_t low[16];
  uint32_t high[16]; // blue and alpha of RGBA16Float
};

// BC6H and BC7: the subset of each texel, two bits each, first of the partitions into two subsets
constexpr CONSTANT uint32_t kBlockSubsets[] = {
  0x50505050, 0x40404040, 0x54545454, 0x54505040, 0x50404000, 0x55545450, 0x55545040, 0x54504000, 0x50400000,
  0x55555450, 0x55544000, 0x54400000, 0x55555440, 0x55550000, 0x55555500, 0x55000000, 0x55150100, 0x4054, 0x15010000,
  0x405054, 0x4050, 0x15050100, 0x5010000, 0x40505054, 0x404050, 0x5010100, 0x14141414, 0x5141450, 0x1155440,
  0x555500, 0x15014054, 0x5414150, 0x44444444, 0x55005500, 0x11441144, 0x5055050, 0x5500550, 0x11114444, 0x41144114,
  0x44111144, 0x15055054, 0x1055040, 0x5041050, 0x5455150, 0x14414114, 0x50050550, 0x41411414, 0x141400, 0x41504,
  0x105410, 0x10541000, 0x4150400, 0x50410514, 0x41051450, 0x5415014, 0x14054150, 0x41050514, 0x41505014, 0x40011554,
  0x54150140, 0x50505500, 0x555050, 0x15151010, 0x54540404, 0xaa685050, 0x6a5a5040, 0x5a5a4200, 0x5450a0a8,
  0xa5a50000, 0xa0a05050, 0x5555a0a0, 0x5a5a5050, 0xaa550000, 0xaa555500, 0xaaaa5500, 0x90909090, 0x94949494,
  0xa4a4a4a4, 0xa9a59450, 0x2a0a4250, 0xa5945040, 0xa425054, 0xa5a5a500, 0x55a0a0a0, 0xa8a85454, 0x6a6a4040,
  0xa4a45000, 0x1a1a0500, 0x50a4a4, 0xaaa59090, 0x14696914, 0x69691400, 0xa08585a0, 0xaa821414, 0x50a4a450,
  0x6a5a0200, 0xa9a58000, 0x5090a0a8, 0xa8a09050, 0x24242424, 0xaa5500, 0x24924924, 0x24499224, 0x50a50a50,
  0x500aa550, 0xaaaa4444, 0x66660000, 0xa5a0a5a0, 0x50a050a0, 0x69286928, 0x44aaaa44, 0x66666600, 0xaa444444,
  0x54a854a8, 0x95809580, 0x96969600, 0xa85454a8, 0x80959580, 0xaa141414, 0x96960000, 0xaaaa1414, 0xa05050a0,
  0xa0a5a5a0, 0x96000000, 0x40804080, 0xa9a8a9a8, 0xaaaaaa44, 0x2a4a5254,
};

// the texels whose indices are a bit shorter, of the second subset and, in the high half, of the third
constexpr CONSTANT uint8_t kBlockAnchors[] = {
  0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0x2, 0x8, 0x2, 0x2, 0x8, 0x8,
  0xf, 0x2, 0x8, 0x2, 0x2, 0x8, 0x8, 0x2, 0x2, 0xf, 0xf, 0x6, 0x8, 0x2, 0x8, 0xf, 0xf, 0x2, 0x8, 0x2, 0x2, 0x2, 0xf,
  0xf, 0x6, 0x6, 0x2, 0x6, 0x8, 0xf, 0xf, 0x2, 0x2, 0xf, 0xf, 0xf, 0xf, 0xf, 0x2, 0x2, 0xf, 0xf3, 0x83, 0x8f, 0x3f,
  0xf8, 0xf3, 0x3f, 0x8f, 0xf8, 0xf8, 0xf6, 0xf6, 0xf6, 0xf5, 0xf3, 0x83, 0xf3, 0x83, 0xf8, 0x3f, 0xf3, 0x83, 0xf6,
  0x8a, 0x35, 0xf8, 0x68, 0xa6, 0xf8, 0xf5, 0xaf, 0x8f, 0xf8, 0x3f, 0xf3, 0xa5, 0xa6, 0x8a, 0x98, 0xaf, 0x6f, 0xf3,
  0x8f, 0xf5, 0x3f, 0x6f, 0x6f, 0x8f, 0xf3, 0x3f, 0xf5, 0xf5, 0xf5, 0xf8, 0xf5, 0xfa, 0xf5, 0xfa, 0xf8, 0xfd, 0x3f,
  0xfc, 0xf3, 0x83,
};

// BC6H: the endpoints' bits in the order a block has them. the value (three to an endpoint), the lowest bit there
// (<< 4), their count (<< 8), and whether the highest comes first (<< 12)
constexpr CONSTANT uint16_t kBC6HFields[] = {
  0x147, 0x148, 0x14b, 0xa00, 0xa01, 0xa02, 0x503, 0x14a, 0x407, 0x504, 0x10b, 0x40a, 0x505, 0x11b, 0x408, 0x506,
  0x12b, 0x509, 0x13b, 0x157, 0x14a, 0x15a, 0x700, 0x10b, 0x11b, 0x148, 0x701, 0x158, 0x12b, 0x147, 0x702, 0x13b,
  0x15b, 0x14b, 0x603, 0x407, 0x604, 0x40a, 0x605, 0x408, 0x606, 0x609, 0xa00, 0xa01, 0xa02, 0x503, 0x1a0, 0x407,
  0x404, 0x1a1, 0x10b, 0x40a, 0x405, 0x1a2, 0x11b, 0x408, 0x506, 0x12b, 0x509, 0x13b, 0xa00, 0xa01, 0xa02, 0x403,
  0x1a0, 0x14a, 0x407, 0x504, 0x1a1, 0x40a, 0x405, 0x1a2, 0x11b, 0x408, 0x406, 0x10b, 0x12b, 0x409, 0x147, 0x13b,
  0xa00, 0xa01, 0xa02, 0x403, 0x1a0, 0x148, 0x407, 0x404, 0x1a1, 0x10b, 0x40a, 0x505, 0x1a2, 0x408, 0x406, 0x11b,
  0x12b, 0x409, 0x14b, 0x13b, 0x900, 0x148, 0x901, 0x147, 0x902, 0x14b, 0x503, 0x14a, 0x407, 0x504, 0x10b, 0x40a,
  0x505, 0x11b, 0x408, 0x506, 0x12b, 0x509, 0x13b, 0x800, 0x14a, 0x148, 0x801, 0x12b, 0x147, 0x802, 0x13b, 0x14b,
  0x603, 0x407, 0x504, 0x10b, 0x40a, 0x505, 0x11b, 0x408, 0x606, 0x609, 0x800, 0x10b, 0x148, 0x801, 0x157, 0x147,
  0x802, 0x15a, 0x14b, 0x503, 0x14a, 0x407, 0x604, 0x40a, 0x505, 0x11b, 0x408, 0x506, 0x12b, 0x509, 0x13b, 0x800,
  0x11b, 0x148, 0x801, 0x158, 0x147, 0x802, 0x15b, 0x14b, 0x503, 0x14a, 0x407, 0x504, 0x10b, 0x40a, 0x605, 0x408,
  0x506, 0x12b, 0x509, 0x13b, 0x600, 0x14a, 0x10b, 0x11b, 0x148, 0x601, 0x157, 0x158, 0x12b, 0x147, 0x602, 0x15a,
  0x13b, 0x15b, 0x14b, 0x603, 0x407, 0x604, 0x40a, 0x605, 0x408, 0x606, 0x609, 0xa00, 0xa01, 0xa02, 0xa03, 0xa04,
  0xa05, 0xa00, 0xa01, 0xa02, 0x903, 0x1a0, 0x904, 0x1a1, 0x905, 0x1a2, 0xa00, 0xa01, 0xa02, 0x803, 0x12a0, 0x804,
  0x12a1, 0x805, 0x12a2, 0xa00, 0xa01, 0xa02, 0x403, 0x16a0, 0x404, 0x16a1, 0x405, 0x16a2,
};

// where each mode's fields begin
constexpr CONSTANT uint16_t kBC6HFirstField[] = {
  0, 19, 42, 60, 80, 100, 119, 138, 159, 180, 203, 209, 218, 227, 236,
};

// BC6H: the bits of each mode's first endpoint (0 is 16) and, above them, those of the other endpoints' red, green and
// blue
constexpr CONSTANT uint16_t kBC6HPrecision[] = {
  0x555a, 0x6667, 0x445b, 0x454b, 0x544b, 0x5559, 0x5568, 0x5658, 0x6558, 0x6666, 0xaaaa, 0x999b, 0x888c, 0x4440,
};

// 8 bytes: of a table of 10 byte structs the Metal compiler reads all but the first from the wrong place
struct BC7Mode {
  uint8_t subsets, partition_bits, rotation_bits, color_bits, alpha_bits, lowest_bits, index_bits, index2_bits;
};
constexpr CONSTANT BC7Mode kBC7Modes[] = {
    {3, 4, 0, 4, 0, 6, 3, 0}, {2, 6, 0, 6, 0, 2, 3, 0}, {3, 6, 0, 5, 0, 0, 2, 0}, {2, 6, 0, 7, 0, 4, 2, 0},
    {1, 0, 2, 5, 6, 0, 2, 3}, {1, 0, 2, 7, 8, 0, 2, 2}, {1, 0, 0, 7, 7, 2, 4, 0}, {2, 6, 0, 5, 5, 4, 2, 0},
};

// up to 16 bits
inline uint32_t
BlockBits(THREAD const Block &block, uint32_t at, uint32_t count) {
  const uint32_t word = at / 32, shift = at % 32;
  uint32_t bits = block.words[word] >> shift;
  if (shift + count > 32)
    bits |= block.words[word + 1] << (32 - shift);
  return bits & ((1u << count) - 1);
}

inline uint32_t
BlockColor(uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
  return r | g << 8 | b << 16 | a << 24;
}

// the colors of BC1, and of BC2 and BC3, which have no color with alpha of 0 (`opaque`)
inline void
DecodeColors(uint32_t ends, uint32_t indices, bool opaque, THREAD BlockTexels &texels) {
  uint32_t end[2][3];
  for (uint32_t i = 0; i < 2; i++) {
    const uint32_t c = ends >> (16 * i), r = c >> 11 & 31, g = c >> 5 & 63, b = c & 31;
    end[i][0] = r << 3 | r >> 2;
    end[i][1] = g << 2 | g >> 4;
    end[i][2] = b << 3 | b >> 2;
  }
  const bool thirds = opaque || (ends & 0xffff) > ends >> 16;
  uint32_t mix[2][3];
  for (uint32_t i = 0; i < 3; i++) {
    const uint32_t a = end[0][i], b = end[1][i];
    mix[0][i] = thirds ? (2 * a + b + 1) / 3 : (a + b + 1) / 2;
    mix[1][i] = thirds ? (a + 2 * b + 1) / 3 : 0;
  }
  const uint32_t palette[4] = {
      BlockColor(end[0][0], end[0][1], end[0][2], 255), BlockColor(end[1][0], end[1][1], end[1][2], 255),
      BlockColor(mix[0][0], mix[0][1], mix[0][2], 255), BlockColor(mix[1][0], mix[1][1], mix[1][2], thirds ? 255 : 0)
  };
  for (uint32_t i = 0; i < 16; i++)
    texels.low[i] = palette[indices >> (2 * i) & 3];
}

// one channel of BC4 and BC5, or the alpha of BC3, added to the texels at bit `shift`. it begins at bit `at`
inline void
DecodeChannel(THREAD const Block &block, uint32_t at, bool is_signed, uint32_t shift, THREAD BlockTexels &texels) {
  // counted from the lowest value, which signed is -127: -128 stands for it as well
  uint32_t a = BlockBits(block, at, 8), b = BlockBits(block, at + 8, 8);
  const bool sevenths = is_signed ? (a ^ 128) > (b ^ 128) : a > b;
  if (is_signed) {
    a = a == 128 ? 0 : (a + 127) & 255;
    b = b == 128 ? 0 : (b + 127) & 255;
  }
  uint32_t palette[8];
  palette[0] = a;
  palette[1] = b;
  if (sevenths) {
    for (uint32_t i = 1; i < 7; i++)
      palette[i + 1] = ((7 - i) * a + i * b + 3) / 7;
  } else {
    for (uint32_t i = 1; i < 5; i++)
      palette[i + 1] = ((5 - i) * a + i * b + 2) / 5;
    palette[6] = 0;
    palette[7] = is_signed ? 254 : 255;
  }
  for (uint32_t i = 0; i < 16; i++) {
    const uint32_t value = palette[BlockBits(block, at + 16 + 3 * i, 3)];
    texels.low[i] |= (is_signed ? (value - 127) & 255 : value) << shift;
  }
}

// how far, of 64, an index of 2, 3 or 4 bits is from its first endpoint to its second
inline uint32_t
BlockWeight(uint32_t index, uint32_t bits) {
  const uint32_t most = (1u << bits) - 1;
  return (index * 64 + most / 2) / most;
}

inline int32_t
SignExtend(uint32_t value, uint32_t bits) {
  return int32_t(value << (32 - bits)) >> (32 - bits);
}

inline int32_t
UnquantizeBC6H(int32_t value, uint32_t bits, bool is_signed) {
  if (!is_signed)
    return bits >= 15 || !value ? value : value == (1 << bits) - 1 ? 0xffff : ((value << 16) + 0x8000) >> bits;
  if (bits >= 16 || !value)
    return value;
  const int32_t size = value < 0 ? -value : value;
  const int32_t wide = size >= (1 << (bits - 1)) - 1 ? 0x7fff : ((size << 15) + 0x4000) >> (bits - 1);
  return value < 0 ? -wide : wide;
}

inline uint32_t
HalfBC6H(int32_t value, bool is_signed) {
  if (!is_signed)
    return uint32_t(value * 31) >> 6;
  const uint32_t size = uint32_t((value < 0 ? -value : value) * 31) >> 5;
  return value < 0 && size ? 0x8000 | size : size;
}

inline void
DecodeBC6H(THREAD const Block &block, bool is_signed, THREAD BlockTexels &texels) {
  const uint32_t low = block.words[0] & 3, code = block.words[0] >> 2 & 7;
  const uint32_t mode = low < 2 ? low : low == 2 ? 2 + code : 10 + code;
  if (mode > 13) { // reserved: black
    for (uint32_t i = 0; i < 16; i++) {
      texels.low[i] = 0;
      texels.high[i] = 0x3c000000;
    }
    return;
  }
  int32_t ends[12] = {};
  uint32_t at = low < 2 ? 2 : 5;
  for (uint32_t f = kBC6HFirstField[mode]; f < kBC6HFirstField[mode + 1]; f++) {
    const uint32_t field = kBC6HFields[f], count = field >> 8 & 15;
    uint32_t bits = BlockBits(block, at, count);
    at += count;
    if (field >> 12) {
      uint32_t turned = 0;
      for (uint32_t i = 0; i < count; i++)
        turned |= (bits >> i & 1) << (count - 1 - i);
      bits = turned;
    }
    ends[field & 15] |= int32_t(bits << (field >> 4 & 15));
  }
  const bool split = mode < 10;
  const uint32_t partition = split ? BlockBits(block, at, 5) : 0;
  at += split ? 5 : 0;

  const uint32_t bits = kBC6HPrecision[mode] & 15 ? kBC6HPrecision[mode] & 15 : 16;
  const bool delta = mode != 9 && mode != 10;
  for (uint32_t i = 0; i < (split ? 12u : 6u); i++) {
    const uint32_t own = i < 3 || !delta ? bits : kBC6HPrecision[mode] >> (4 * (i % 3 + 1)) & 15;
    if (is_signed || (i >= 3 && delta))
      ends[i] = SignExtend(uint32_t(ends[i]), own);
    if (i >= 3 && delta) {
      const uint32_t sum = uint32_t(ends[i] + ends[i % 3]) & ((1u << bits) - 1);
      ends[i] = is_signed ? SignExtend(sum, bits) : int32_t(sum);
    }
  }
  for (uint32_t i = 0; i < 12; i++)
    ends[i] = UnquantizeBC6H(ends[i], bits, is_signed);

  const uint32_t index_bits = split ? 3 : 4;
  for (uint32_t i = 0; i < 16; i++) {
    const uint32_t subset = split ? kBlockSubsets[partition] >> (2 * i) & 3 : 0;
    const bool anchor = !i || (split && i == kBlockAnchors[partition]);
    const uint32_t count = index_bits - anchor;
    const int32_t weight = int32_t(BlockWeight(BlockBits(block, at, count), index_bits));
    at += count;
    uint32_t color[3];
    for (uint32_t c = 0; c < 3; c++)
      color[c] = HalfBC6H(
          (ends[6 * subset + c] * (64 - weight) + ends[6 * subset + 3 + c] * weight + 32) >> 6, is_signed
      );
    texels.low[i] = color[0] | color[1] << 16;
    texels.high[i] = color[2] | 0x3c000000;
  }
}

inline void
DecodeBC7(THREAD const Block &block, THREAD BlockTexels &texels) {
  uint32_t mode = 0;
  while (mode < 8 && !(block.words[0] >> mode & 1))
    mode++;
  if (mode == 8) { // reserved: transparent black
    for (uint32_t i = 0; i < 16; i++)
      texels.low[i] = 0;
    return;
  }
  const BC7Mode m = kBC7Modes[mode];
  uint32_t at = mode + 1;
  const uint32_t partition = BlockBits(block, at, m.partition_bits);
  at += m.partition_bits;
  const uint32_t rotation = BlockBits(block, at, m.rotation_bits);
  at += m.rotation_bits;
  const bool swapped = mode == 4 && BlockBits(block, at, 1);
  at += mode == 4;

  const uint32_t ends = 2u * m.subsets;
  uint32_t end[6][4];
  for (uint32_t c = 0; c < 4; c++) {
    const uint32_t bits = c < 3 ? m.color_bits : m.alpha_bits;
    for (uint32_t e = 0; e < ends; e++) {
      end[e][c] = BlockBits(block, at, bits);
      at += bits;
    }
  }
  // a lowest bit that an endpoint's channels, or both endpoints of a subset, have in common
  const uint32_t lowest = m.lowest_bits != 0;
  for (uint32_t e = 0; e < ends; e++) {
    const uint32_t bit = lowest ? BlockBits(block, at + (m.lowest_bits < ends ? e / 2 : e), 1) : 0;
    for (uint32_t c = 0; c < 4; c++) {
      uint32_t bits = c < 3 ? m.color_bits : m.alpha_bits;
      if (!bits) {
        end[e][c] = 255;
        continue;
      }
      bits += lowest;
      const uint32_t value = lowest ? end[e][c] << 1 | bit : end[e][c];
      end[e][c] = value << (8 - bits) | value >> (2 * bits - 8);
    }
  }
  at += m.lowest_bits;

  const uint32_t set = partition + (m.subsets == 3 ? 64 : 0);
  const uint32_t of = m.subsets > 1 ? kBlockSubsets[set] : 0;
  const uint32_t second = m.subsets > 1 ? kBlockAnchors[set] & 15 : 0,
                 third = m.subsets > 2 ? kBlockAnchors[set] >> 4 : 0;
  // the second indices follow all the first ones. a mode with them has one subset, so only texel 0's is shorter
  uint32_t other = at + 16 * m.index_bits - 1;
  for (uint32_t i = 0; i < 16; i++) {
    const uint32_t e = 2 * (of >> (2 * i) & 3);
    const uint32_t count = m.index_bits - uint32_t(!i || i == second || i == third);
    uint32_t color = BlockWeight(BlockBits(block, at, count), m.index_bits), alpha = color;
    at += count;
    if (m.index2_bits) {
      const uint32_t count2 = m.index2_bits - uint32_t(!i);
      alpha = BlockWeight(BlockBits(block, other, count2), m.index2_bits);
      other += count2;
    }
    if (swapped) {
      const uint32_t first = color;
      color = alpha;
      alpha = first;
    }
    uint32_t texel[4];
    for (uint32_t c = 0; c < 4; c++) {
      const uint32_t weight = c < 3 ? color : alpha;
      texel[c] = (end[e][c] * (64 - weight) + end[e + 1][c] * weight + 32) >> 6;
    }
    if (rotation) {
      const uint32_t moved = texel[rotation - 1];
      texel[rotation - 1] = texel[3];
      texel[3] = moved;
    }
    texels.low[i] = BlockColor(texel[0], texel[1], texel[2], texel[3]);
  }
}

inline void
DecodeBlock(BlockCodec codec, THREAD const Block &block, THREAD BlockTexels &texels) {
  switch (codec) {
  case BlockCodec::BC1:
    DecodeColors(block.words[0], block.words[1], false, texels);
    break;
  case BlockCodec::BC2:
    DecodeColors(block.words[2], block.words[3], true, texels);
    for (uint32_t i = 0; i < 16; i++)
      texels.low[i] = (texels.low[i] & 0xffffff) | BlockBits(block, 4 * i, 4) * 17 << 24;
    break;
  case BlockCodec::BC3:
    DecodeColors(block.words[2], block.words[3], true, texels);
    for (uint32_t i = 0; i < 16; i++)
      texels.low[i] &= 0xffffff;
    DecodeChannel(block, 0, false, 24, texels);
    break;
  case BlockCodec::BC4Unorm:
  case BlockCodec::BC4Snorm:
  case BlockCodec::BC5Unorm:
  case BlockCodec::BC5Snorm: {
    const bool is_signed = codec == BlockCodec::BC4Snorm || codec == BlockCodec::BC5Snorm;
    for (uint32_t i = 0; i < 16; i++)
      texels.low[i] = 0;
    DecodeChannel(block, 0, is_signed, 0, texels);
    if (codec == BlockCodec::BC5Unorm || codec == BlockCodec::BC5Snorm)
      DecodeChannel(block, 64, is_signed, 8, texels);
    break;
  }
  case BlockCodec::BC6HUfloat:
  case BlockCodec::BC6HSfloat:
    DecodeBC6H(block, codec == BlockCodec::BC6HSfloat, texels);
    break;
  case BlockCodec::BC7:
    DecodeBC7(block, texels);
    break;
  }
}

} // namespace mullion
