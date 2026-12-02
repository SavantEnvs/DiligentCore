// IBytecodeCache::Load (GraphicsTools BytecodeCache deserializer), then a lookup and a Store
// round trip over whatever was loaded.
#include <cstdint>
#include "BytecodeCache.h"
#include "DataBlobImpl.hpp"
#include "RefCntAutoPtr.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    RefCntAutoPtr<IBytecodeCache> pCache;
    BytecodeCacheCreateInfo       CI;
    CI.DeviceType = RENDER_DEVICE_TYPE_VULKAN;
    CreateBytecodeCache(CI, &pCache);
    if (!pCache) return 0;
    auto pBlob = DataBlobImpl::Create(size, data);
    if (pCache->Load(pBlob))
    {
        ShaderCreateInfo ShaderCI;
        ShaderCI.Source         = "void main(){}";
        ShaderCI.SourceLanguage = SHADER_SOURCE_LANGUAGE_HLSL;
        ShaderCI.EntryPoint     = "main";
        ShaderCI.Desc.ShaderType = SHADER_TYPE_PIXEL;
        RefCntAutoPtr<IDataBlob> pByteCode;
        pCache->GetBytecode(ShaderCI, &pByteCode);
        RefCntAutoPtr<IDataBlob> pOut;
        pCache->Store(&pOut);
    }
    return 0;
}
