#include "../src/moho/BatchTexture.h"
#include "batchtex_fixture.h"
using namespace batchtest;
using namespace Moho;

static void RoundTrip(U w, U h, U pitch, U dest, U pad, const Bytes& blocks) {
    const U rows = (h + 3) / 4;
    auto data = std::make_shared<SBatchTextureData>();
    Check(data->Assign(w, h, blocks.data(), pitch));
    Check(!data->Assign(0, h, blocks.data(), pitch));
    Check(!data->Assign(w, 0, blocks.data(), pitch));
    Check(!CD3DRawBatchTexture::Create(0, h, blocks.data()));
    Check(!CD3DRawBatchTexture::Create(w, 0, blocks.data()));
    auto raw = CD3DRawBatchTexture::Create(w, h, data->bytes.data());
    Check(raw && raw->data->bytes == data->bytes);
    gpg::DListNode head;
    {
        CD3DRawBatchTexture tex(data, pad);
        tex.MoveToTailOf(&head);
        std::printf("%u %u %u %u ", tex.width, tex.height, tex.border, unsigned(data.use_count()));
        Bytes copied(dest * rows, 0xdb);
        tex.CopyTo(copied.data(), dest);
        Dump(copied.data(), copied.size());
        Bytes alpha;
        for (U y = 0; y < tex.height; ++y)
            for (U x = 0; x < tex.width; ++x) {
                const auto a = tex.AlphaAt(x, y);
                Check(a == raw->AlphaAt(x + pad, y + pad));
                alpha.push_back(a);
            }
        Dump(alpha.data(), alpha.size());
    }
    Check(data.use_count() == 1 && head.Empty());
}

static void Load(const char* path, bool device, const Bytes& file) {
    BatchTextureLoader loader;
    if (!device) loader.decode = {};
    loader.read = [&](const char* name) -> gpg::MemBuffer<const char> {
        std::printf("read(%s) ", name);
        return gpg::CopyMemBuffer(file.data(), unsigned(file.size()));
    };
    const auto data = SBatchTextureData::Load(path, loader);
    std::printf("data=%d ", int(bool(data)));
    if (data) {
        std::printf("%u %u ", data->width, data->height);
        Dump(data->bytes.data(), data->bytes.size());
    }
}

#include "batchtex_script.inc"
int main(int argc, char** argv) {
    SBatchTextureData data;
    Check(!SBatchTextureData::Load("missing.dds", {}));
    Check(!data.Assign(UINT32_MAX, UINT32_MAX, &data, 16));
    Check(!data.Assign(4, 4, nullptr, 16));
    return Run(argc > 1 ? std::atoi(argv[1]) : 224);
}
