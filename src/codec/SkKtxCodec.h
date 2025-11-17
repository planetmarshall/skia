#ifndef SkKtx_codec_DEFINED
#define SkKtx_codec_DEFINED

#include <cstddef>
#include <memory>
#include "include/codec/SkCodec.h"
#include "include/codec/SkEncodedImageFormat.h"
#include "include/core/SkColorType.h"
#include "include/core/SkImageInfo.h"

struct ktxTexture2;

class SkKtxCodec: public SkCodec {
    public:
    static std::unique_ptr<SkCodec> MakeFromStream(std::unique_ptr<SkStream>, Result*);
    static bool IsKtx(const void*, size_t);
    ~SkKtxCodec() override;


    protected:
        Result onGetPixels(const SkImageInfo&, void*, size_t, const Options&, int*) override;
        SkEncodedImageFormat onGetEncodedFormat() const override {
            return SkEncodedImageFormat::kKTX;
        }

        bool conversionSupported(const SkImageInfo& info, bool, bool) override {
            // could we possibly indicate conversion to the required HW compression type here?
            return info.colorType() == kRGBA_ASTC4x4_SkColorType;
        }

        /**
        * Hardware compressed data so we can't do anything with it before it's sent to the GPU
        */
        bool usesColorXform() const override { return false; }

    private:
        SkKtxCodec(SkEncodedInfo&& info, std::unique_ptr<SkStream> &&, ktxTexture2 *);
        ktxTexture2 * fTexture;
};

#endif
