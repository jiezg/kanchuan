#ifndef CIMBAR_API_QT_H
#define CIMBAR_API_QT_H

// cimbar C API 包装层（对应 aardio_code/lib/cimbar.aardio）
// 静态链接，直接调用 cimbar_dll 中的 extern "C" 函数
#include "cimbar_dll.h"

// 编码模式常量（与 aardio 端一致）
namespace cimbar {

constexpr int MODE_4C = 4;
constexpr int MODE_BU = 66;
constexpr int MODE_BM = 67;
constexpr int MODE_B = 68;

// 像素格式常量
constexpr int FORMAT_RGB = 3;
constexpr int FORMAT_RGBA = 4;
constexpr int FORMAT_NV12 = 12;
constexpr int FORMAT_YUV420P = 420;

// 大文件分块上限：wirehair 解码器 stream_slot = encode_id & 0x7（8 槽位）
// manifest + 数据 chunk 共 totalChunks+1 个 encode_id，超过 7 会 slot 碰撞
constexpr int MAX_CHUNKS = 7;

// 编码模式名 → 值
inline int modeFromName(const char* name) {
    if (name[0] == '4') return MODE_4C;
    if (name[0] == 'B' && name[1] == 'u') return MODE_BU;
    if (name[0] == 'B' && name[1] == 'm') return MODE_BM;
    return MODE_B;
}

} // namespace cimbar

#endif // CIMBAR_API_QT_H
