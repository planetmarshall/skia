#include "src/codec/SkKtxCodec.h"

#include "include/core/SkData.h"
#include "include/core/SkStream.h"
#include "include/codec/SkCodec.h"
#include "include/codec/SkKtxDecoder.h"
#include "include/private/SkEncodedInfo.h"
#include "include/private/base/SkAssert.h"
#include "modules/skcms/src/skcms_public.h"

#include <ktx.h>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>

namespace {
    bool CheckKtxResult(ktx_error_code_e result) {
        SkASSERT(result == KTX_SUCCESS);
        return result == KTX_SUCCESS;
    }
}


bool SkKtxCodec::IsKtx(const void* buf, size_t bytes_read) {
    constexpr auto identifier =
        std::array<uint8_t, 12>{0xAB,0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A};
    return
        bytes_read >= identifier.size() &&
        !memcmp(buf, identifier.data(), identifier.size());
}

std::unique_ptr<SkCodec> SkKtxCodec::MakeFromStream(
    std::unique_ptr<SkStream> stream, Result* result) {
        SkASSERT(result);

        if (!stream) {
            *result = SkCodec::kInvalidInput;
        }
        // TODO handle various kind of streams
        sk_sp<SkData> data = nullptr;
        if (stream->getMemoryBase()) {
            data = SkData::MakeWithoutCopy(stream->getMemoryBase(), stream->getLength());
        }
        else {
            //
        }
        ktxTexture2* texture;
        /*
        Ideally we want to delay actually loading any data until we have a GPU
        buffer to load into - can we do this in Skia?
        */
        if (!CheckKtxResult(ktxTexture2_CreateFromMemory(
            static_cast<const ktx_uint8_t*>(data->data()),
            data->size(),
            KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
            &texture))) {
                return nullptr;
            };


        auto info = SkEncodedInfo::Make(
            texture->baseWidth,
            texture->baseHeight,
            SkEncodedInfo::kHW_Compressed,
            SkEncodedInfo::kUnpremul_Alpha,
            8,
            nullptr // sRGB?
            );

        return std::unique_ptr<SkCodec>(
            new SkKtxCodec(std::move(info), std::move(stream), texture )
        );

}

SkKtxCodec::SkKtxCodec(
    SkEncodedInfo&& info,
    std::unique_ptr<SkStream> &&stream,
    ktxTexture2 *texture ) :
    SkCodec(std::move(info), skcms_PixelFormat_RGBA_8888, std::move(stream)),
        fTexture(texture)
        {

        }

        SkKtxCodec::~SkKtxCodec() {
            ktxTexture2_Destroy(fTexture);
        }

SkCodec::Result SkKtxCodec::onGetPixels(const SkImageInfo& dstInfo, void* dst, size_t rowBytes,
                                         const Options& options, int* rowsDecodedPtr) {
                         // Here we do transcoding to the internal hardware format

    auto texture = ktxTexture(fTexture);
    if (ktxTexture_NeedsTranscoding(texture)) {
        const auto format = KTX_TTF_BC7_RGBA;
        // 'Basis' here refers to the intermediate format. It may not necessarily
        // be Basis Universal, it could be UASTC
        if (!CheckKtxResult(ktxTexture2_TranscodeBasis(
            fTexture,
            format,
            0))) {
                return SkCodec::kInvalidConversion;
            }

        const auto bytes = ktxTexture_GetDataSizeUncompressed(texture);
        if (dstInfo.computeByteSize(rowBytes) < bytes) {
            // destination buffer is incorrect size?
            return SkCodec::kInternalError;
        }

        // TODO we need a contiguous buffer, not a scanline buffer
        // just use a temp staging area for now
        const auto srcRowBytes = dstInfo.width();
        auto j = 0;
        for (j = 0; j < dstInfo.height(); ++j) {
            auto dstRow = static_cast<uint8_t *>(dst) + rowBytes * j;
            auto srcRow = fTexture->pData + srcRowBytes * j;
            memcpy(dstRow, srcRow, srcRowBytes);
        }
        *rowsDecodedPtr = j;
    }
    else {
        SkASSERT(false);
    }

    return SkCodec::kSuccess;
}

namespace SkKtxDecoder {
bool IsKtx(const void* data, size_t len) {
    return SkKtxCodec::IsKtx(data, len);
}

std::unique_ptr<SkCodec> Decode(std::unique_ptr<SkStream> stream,
                                SkCodec::Result* outResult,
                                SkCodecs::DecodeContext) {
    SkCodec::Result resultStorage;
    if (!outResult) {
        outResult = &resultStorage;
    }
    return SkKtxCodec::MakeFromStream(std::move(stream), outResult);
}

std::unique_ptr<SkCodec> Decode(sk_sp<SkData> data,
                                SkCodec::Result* outResult,
                                SkCodecs::DecodeContext) {
    if (!data) {
        if (outResult) {
            *outResult = SkCodec::kInvalidInput;
        }
        return nullptr;
    }
    return Decode(SkMemoryStream::Make(std::move(data)), outResult, nullptr);
}
}  // namespace SkWebpDecoder
