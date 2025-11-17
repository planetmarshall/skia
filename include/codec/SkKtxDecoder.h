#ifndef SkKtxDecoder_DEFINED
#define SkKtxDecoder_DEFINED

#include "include/codec/SkCodec.h"
#include "include/core/SkRefCnt.h"
#include "include/private/base/SkAPI.h"

class SkData;
class SkStream;

#include <memory>

namespace SkKtxDecoder {

/** Returns true if this data claims to be a PNG image. */
SK_API bool IsKtx(const void*, size_t);

/**
 *  Attempts to decode the given bytes as a Khronos KTX2 image.
 *
 *  If the bytes are not a Ktx2, returns nullptr.
 *
 *  DecodeContext, if non-null, is expected to be a thing*
 */
SK_API std::unique_ptr<SkCodec> Decode(std::unique_ptr<SkStream>,
                                       SkCodec::Result*,
                                       SkCodecs::DecodeContext = nullptr);
SK_API std::unique_ptr<SkCodec> Decode(sk_sp<SkData>,
                                       SkCodec::Result*,
                                       SkCodecs::DecodeContext = nullptr);

inline constexpr SkCodecs::Decoder Decoder() {
    return { "ktx", IsKtx, Decode };
}

}  // namespace SkKtxDecoder

#endif  // SkKtxDecoder_DEFINED
